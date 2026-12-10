#include "mna/engine.h"
#include <math.h>

#ifndef MNA_TWO_PI
#define MNA_TWO_PI 6.28318530717958647692f
#endif

void mna_engine_init(mna_engine_t *eng, uint32_t sample_rate)
{
    if (!eng) {
        return;
    }
    eng->sample_rate = (sample_rate > 0u) ? sample_rate : MNA_DEFAULT_SAMPLE_RATE;
    eng->test_phase = 0.0f;
    eng->test_freq_hz = 220.0f;
    eng->test_gain = 0.25f;
    eng->test_tone_enabled = true;
    mna_spsc_init(&eng->cmd_queue, eng->cmd_storage,
                  (uint32_t)sizeof(mna_cmd_t), MNA_CMD_QUEUE_CAP);
}

bool mna_engine_post_cmd(mna_engine_t *eng, const mna_cmd_t *cmd)
{
    if (!eng || !cmd) {
        return false;
    }
    return mna_spsc_push(&eng->cmd_queue, cmd);
}

static void mna_engine_apply_cmd(mna_engine_t *eng, const mna_cmd_t *cmd)
{
    switch (cmd->type) {
    case MNA_CMD_SET_TEST_TONE:
        eng->test_tone_enabled = (cmd->uval != 0u);
        break;
    case MNA_CMD_SET_TEST_FREQ:
        if (cmd->fval >= 20.0f && cmd->fval <= 18000.0f) {
            eng->test_freq_hz = cmd->fval;
        }
        break;
    default:
        break;
    }
}

void mna_engine_process(mna_engine_t *eng, float *out_lr, uint32_t frames)
{
    if (!eng || !out_lr || frames == 0u) {
        return;
    }

    mna_cmd_t cmd;
    while (mna_spsc_pop(&eng->cmd_queue, &cmd)) {
        mna_engine_apply_cmd(eng, &cmd);
    }

    if (!eng->test_tone_enabled) {
        for (uint32_t i = 0; i < frames * 2u; ++i) {
            out_lr[i] = 0.0f;
        }
        return;
    }

    const float phase_inc = (MNA_TWO_PI * eng->test_freq_hz) / (float)eng->sample_rate;
    float ph = eng->test_phase;
    for (uint32_t i = 0; i < frames; ++i) {
        float s = sinf(ph) * eng->test_gain;
        out_lr[2u * i]      = s;
        out_lr[2u * i + 1u] = s;
        ph += phase_inc;
        if (ph >= MNA_TWO_PI) {
            ph -= MNA_TWO_PI;
        }
    }
    eng->test_phase = ph;
}
