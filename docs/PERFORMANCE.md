# Performance ao vivo no FM-1

A página LIVE apresenta quatro colunas simultâneas na tela de 240 × 240. Use o seletor de páginas ou PAGE NEXT/PREV para chegar até ela. K1 a K4 controlam, respectivamente, Chain1 a Chain4. Os números abaixo seguem o esboço, com brancas 1 a 16 e pretas 17 a 27. O código converte esses números para os IDs cromáticos do hardware.

| Tecla física | Ação na página LIVE |
|---|---|
| 1 | Selecionar Volume para K1–K4 |
| 7 | Selecionar Reverb para K1–K4 |
| 8 | Selecionar LPF para K1–K4 |
| 9 | Selecionar Saturação para K1–K4 |
| 10 | Selecionar Delay para K1–K4 |
| 18, 19, 20, 21 | Alternar solo das Chains 1, 2, 3, 4 |
| 3, 4, 5, 6 | Alternar mute das Chains 1, 2, 3, 4 |
| 16 | Entrar ou sair da seleção de faixas |

Na seleção de faixas, pressione 11–14 ou mova K1–K4 para escolher o slot. Pressione uma das teclas de faixa para incluir ou remover essa faixa. Os números iluminados no cabeçalho da coluna mostram as escolhas. Pressione 16 para voltar aos controles. Os comandos de solo e mute ficam suspensos enquanto as teclas são usadas para selecionar faixas.

Cada slot aceita nenhuma, uma ou várias faixas. A mesma faixa pode participar de vários slots. Nesse caso, os volumes se multiplicam, prevalece o LPF mais fechado, e prevalecem os maiores valores de saturação e envios. Mute tem prioridade sobre solo. Vários solos formam a união das faixas selecionadas. Solo de um slot vazio não silencia o restante. Os efeitos continuam suas caudas após mute.

Volume e LPF começam em 100. LPF em 100 significa bypass. Reverb, saturação e delay começam em zero. Reverb e delay controlam os envios das faixas para os efeitos compartilhados do projeto, mantendo as configurações globais desses efeitos. Não são quatro novos reverbs ou quatro novos delays independentes. O nível dos retornos globais também influencia o resultado.

As escolhas e os valores LIVE permanecem ao mudar de página. Nesta implementação são controles de sessão e voltam ao padrão ao reiniciar o firmware. Não há alteração no formato dos projetos salvos. O protetor de tela fica suspenso na página LIVE. Os LEDs indicam teclas disponíveis e destacam as seleções e os estados ativos.

## Faixas

1 Kick, 2 Ride, 3 Clap, 4 Hi-hats, 5 Acid A, 6 Acid B.

## Randomização no Moonacid

Na página RAND, 1–8 selecionam os oito canais do mixer, incluindo os grupos. K1 também escolhe o canal e K2 muda a intensidade. As teclas 9, 10 e 11 ajustam a intensidade do canal selecionado para 0%, 50% e 100%. A tecla 16 aplica a randomização com uma nova semente. A operação existente também pode modificar passos e parâmetros, conforme a intensidade configurada.

Na página GEN, 1 escolhe Acid A e 2 escolhe Acid B. A tecla 15 executa Mutate e 16 executa Generate. K1–K4 continuam controlando densidade, acento, slide e escala. Os controles dessas páginas funcionam mesmo que o modo de notas estivesse ligado. As instruções antes apresentadas como G, H e K foram substituídas pelas teclas físicas.

## Áudio e validação

As mudanças incluem a correção de MASTER preparada anteriormente. A saída começa em silêncio, acompanha a leitura do potenciômetro e tem um teto digital de 25% da escala. O sentido físico do potenciômetro e o nível acústico devem ser verificados no aparelho. O limitador considera imediatamente os picos estéreo. O Moonlofi também reutiliza cálculos de DSP quando os parâmetros permanecem iguais.

Os testes automatizados cobrem a numeração física, os quatro encoders, os cinco parâmetros, a seleção múltipla, a sobreposição de slots, solo, mute, fila cheia, navegação, LPF, saturação e renderização. Eles se juntam aos testes existentes. Os testes do PC não substituem a verificação do binário pi32v2 no emulador e do hardware físico.
