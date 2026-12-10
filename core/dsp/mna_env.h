#ifndef MNA_ENV_H
#define MNA_ENV_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    MNA_ENV_IDLE = 0,
    MNA_ENV_ATTACK,
    MNA_ENV_DECAY
} mna_env_stage_t;

typedef struct {
    mna_env_stage_t stage;
    float           value;
    float           attack_coeff;
    float           decay_coeff;
    float           level;
} mna_env_t;

void  mna_env_init(mna_env_t *e);
void  mna_env_set_times(mna_env_t *e, float attack_ms, float decay_ms, float sample_rate);
void  mna_env_trigger(mna_env_t *e, float level);
void  mna_env_retrigger(mna_env_t *e, float level);
float mna_env_tick(mna_env_t *e);

#ifdef __cplusplus
}
#endif

#endif /* MNA_ENV_H */
