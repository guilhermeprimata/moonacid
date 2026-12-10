# Boas Práticas — MOONACID Firmware

Estas **12 regras** governam todo o desenvolvimento do **MOONACID**. Nenhuma fase pode avançar violando qualquer uma delas.

---

## 1. O Callback de Áudio é Sagrado
Dentro da função de callback de áudio (`mna_audio_cb_t`) e de qualquer função chamada por ela:
- **Proibido:** `malloc`/`calloc`/`free`, mutex/locks, `printf`/logs, acesso a flash/disco, syscalls bloqueantes.
- **Comunicação com UI/MIDI:** apenas via **fila SPSC lock-free** ou snapshots atômicos.

```c
/* ERRADO */
void audio_cb(float *out, uint32_t frames, void *user) {
    pthread_mutex_lock(&g_lock);           /* pode travar e causar underrun */
    float *tmp = malloc(frames * 4);       /* tempo indeterminado */
    printf("render %u\n", frames);         /* I/O bloqueante */
    ...
}

/* CERTO */
void audio_cb(float *out, uint32_t frames, void *user) {
    mna_cmd_t cmd;
    while (mna_spsc_pop(&g_ui_to_audio, &cmd)) {
        mna_engine_apply_cmd(&g_engine, &cmd); /* O(1), sem bloqueio */
    }
    mna_engine_render(&g_engine, out, frames);
}
```

---

## 2. Memória 100% Estática
- Todos os buffers, padrões, vozes, linhas de delay e stacks de UI têm tamanho fixo definido em tempo de compilação.
- Registrar o uso de RAM e flash em todo build do alvo FM-1 (`size` / relatório do linker).

```c
/* ERRADO */
mna_pattern_t *pat = calloc(16, sizeof(mna_pattern_t));

/* CERTO */
static mna_project_t g_project_storage; /* tamanho verificado com _Static_assert */
_Static_assert(sizeof(mna_project_t) <= 64 * 1024, "Project exceeds RAM budget");
```

---

## 3. Sequenciador com Precisão de Amostra (Sample-Accurate)
- O sequenciador avança **dentro** do callback de áudio usando acumulador de fase em amostras/sub-amostras.
- Nunca usar timers de UI ou `sleep` para marcar o BPM.

```c
/* ERRADO: UI avanca o step em timer de 10 ms -> jitter audivel */
void on_ui_timer_10ms(void) {
    if (now_ms - last_ms >= step_ms) trigger_next_step();
}

/* CERTO: bloco dividido nos offsets exatos onde ocorrem steps */
uint32_t pos = 0;
while (pos < frames) {
    uint32_t until_evt = mna_seq_frames_until_next_event(&engine->seq, frames - pos);
    mna_render_voices(engine, out + pos * 2, until_evt);
    pos += until_evt;
    if (mna_seq_advance(&engine->seq, until_evt)) {
        mna_seq_dispatch_events(&engine->seq, engine);
    }
}
```

---

## 4. Suavização de Parâmetros (Sem Zipper Noise)
- Controles de encoders, rodas e p-locks de cutoff/volume/drive devem passar por um filtro one-pole ou rampa por amostra/bloco.

```c
/* ERRADO: mudanca brusca de cutoff cria estalos */
filter.cutoff_hz = cmd.value_hz;

/* CERTO: alvo atualizado + suavizacao por amostra */
filter.cutoff_target_hz = cmd.value_hz;
/* dentro do loop por amostra: */
filter.cutoff_curr_hz += (filter.cutoff_target_hz - filter.cutoff_curr_hz) * 0.002f;
```

---

## 5. Anti-Aliasing e Controle de Não-Linearidades
- Osciladores de serra e quadrada usam **PolyBLEP** (ou PolyBLAMP onde aplicável).
- Saturações e distorções fortes (overdrive das vozes `ACID A/B`, bitcrusher controlado) usam **oversampling 2×** com filtro half-band quando a análise espectral detectar aliasing audível.

```c
/* ERRADO: dente de serra ingenua cria aliasing aspero em notas agudas */
float saw = 2.0f * phase - 1.0f;

/* CERTO: soma correcao PolyBLEP nas descontinuidades */
float saw = (2.0f * phase - 1.0f) - mna_poly_blep(phase, phase_inc);
```

---

## 6. Aritmética Consistente e Flush de Denormais
- Usar `float` (`float32`) como padrão se a F0 confirmar FPU de hardware no `pi32v2` (evitar `double` no caminho de áudio, que pode acionar emulação por software lenta).
- Se não houver FPU, abstrair operações pesadas em `mna_dsp_math.h` para ponto fixo.
- Sempre eliminar denormais (números subnormais próximos de zero que derrubam a performance de filtros IIR).

```c
/* ERRADO: constante double promove expressao inteira para float64 */
y = x * 0.5 + prev * 0.5;

/* CERTO: sufixo f + anti-denormal */
static inline float mna_flush_denormal(float x) {
    return (x > -1e-18f && x < 1e-18f) ? 0.0f : x;
}
y = mna_flush_denormal(x * 0.5f + prev * 0.5f);
```

---

## 7. DSP 100% Testável no PC (WAV + Golden Tests)
- Todo módulo de `dsp/`, `voices/`, `mixer/` e `seq/` deve compilar na plataforma `test` no PC.
- Cada voz e efeito tem render offline para WAV (`tools/render_wav`) e testes automáticos que comparam RMS, pico, ausência de NaN/Inf e regressão contra referências ("golden tests").
- A CI (GitHub Actions) roda testes a cada commit sem depender de hardware físico.

```c
/* CERTO: teste unitario garante estabilidade e faixa segura */
for (uint32_t i = 0; i < 44100; ++i) {
    float s = mna_acid_tick(&voice);
    assert(isfinite(s));
    assert(s >= -2.0f && s <= 2.0f);
}
```

---

## 8. Benchmark Contínuo Contra o Orçamento de CPU
- Medir ciclos/tempo por voz e no cenário de **pior caso** (6 vozes simultâneas + grupos + sidechain + delay + reverb + DJ filter + bitcrusher + master comp/limiter).
- O comando `tools/bench --worst-case` deve falhar se a carga estimada ou medida no `fm1-emu` ultrapassar **70 %** do orçamento de bloco.

---

## 9. Formato de Persistência Versionado e Seguro
- Nunca gravar structs C cruas diretamente na flash sem cabeçalho.
- Usar **magic number + versão do formato + tamanho + CRC32**.
- Escrita atômica em **dois slots (A/B)**: só invalida o antigo depois de gravar e validar o novo, protegendo contra queda de energia e reduzindo desgaste da flash.

```c
typedef struct {
    uint32_t magic;          /* 'MNAC' = 0x43414E4D */
    uint16_t format_version; /* 1 */
    uint16_t flags;
    uint32_t seq_gen;        /* contador monotonico A/B */
    uint32_t payload_bytes;
    uint32_t crc32;          /* CRC apenas do payload */
} mna_save_header_t;
```

---

## 10. Commits Pequenos e Progresso Rastreável
- Executar estritamente uma fase por vez (`F0` → `F11`).
- Atualizar `docs/PROGRESS.md` ao concluir cada fase e nunca avançar com testes falhando.
- Mensagens de commit padronizadas: `F2: implement PolyBLEP osc and ZDF diode ladder`.

---

## 11. Higiene de Licenças e Política de Referência
- O repositório é **GPL-3.0**. O `third_party/felucca-bsp` fica como submodule em commit fixo sob **MPL-2.0**, **sem modificações locais**.
- Projetos como **X0X**, **Open303** e **Felucca** são usados exclusivamente para **estudo e comparação de comportamento/escuta** — nunca copiar código-fonte deles.
- Manter `NOTICE` atualizado com todas as atribuições exigidas e usar apenas termos descritivos sem infringir marcas ("ACID A/B", "808-style", "909-style").

---

## 12. Segurança do Usuário e do Hardware
- **Limiter no Master sempre ativo** para proteger ouvidos, caixas e fones contra picos de ressonância.
- **Nunca executar flash automático** contra um FM-1 conectado a partir de scripts de desenvolvimento ou agentes sem autorização explícita do usuário.
- Documentar claramente o procedimento de recuperação com o **M-UPGRADE** oficial da M-VAVE e checagens de compatibilidade de chip de flash antes de qualquer gravação na Fase 12.
