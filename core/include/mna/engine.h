#ifndef MNA_ENGINE_H
#define MNA_ENGINE_H

#include "mna/types.h"
#include "mna/spsc.h"
#include "mna/model.h"
#include "mna/seq.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    MNA_CMD_NONE = 0,
    MNA_CMD_SET_TEST_TONE,
    MNA_CMD_SET_TEST_FREQ,
    MNA_CMD_SEQ_START,
    MNA_CMD_SEQ_STOP,
    MNA_CMD_SYNC_PROJECT,
    MNA_CMD_MIDI_BYTE,
    MNA_CMD_MIDI_PANIC
} mna_cmd_type_t;

typedef struct {
    mna_cmd_type_t type;
    float          fval;
    uint32_t       uval;
} mna_cmd_t;

#define MNA_CMD_QUEUE_CAP     128u
#define MNA_MIDI_TX_QUEUE_CAP 128u
#define MNA_SCOPE_LEN         128u

typedef struct {
    uint8_t  running_status;
    uint8_t  data[2];
    uint8_t  data_len;
    uint8_t  expected_len;
    bool     in_sysex;
    uint8_t  active_note[2];
    uint32_t rx_bytes;
    uint32_t rx_msgs;
    uint32_t sysex_aborts;
} mna_midi_rx_t;

typedef struct {
    uint32_t         sample_rate;
    float            test_phase;
    float            test_freq_hz;
    float            test_gain;
    bool             test_tone_enabled;

    mna_project_t    project;
    mna_seq_t        seq;
    mna_acid_voice_t acid[2];
    mna_drums_kit_t  drums;
    mna_mixer_t      mixer;

    /* Lock-free oscilloscope capture buffer (written by audio, read by UI) */
    float            scope_buf[MNA_SCOPE_LEN];
    uint32_t         scope_pos;

    mna_spsc_t       cmd_queue;
    mna_cmd_t        cmd_storage[MNA_CMD_QUEUE_CAP];
    uint32_t         cmd_drops;

    /* Lock-free MIDI TX queue (audio -> main loop HAL MIDI send, zero echo) */
    mna_spsc_t       midi_tx_queue;
    uint8_t          midi_tx_storage[MNA_MIDI_TX_QUEUE_CAP];
    uint32_t         midi_tx_drops;
    uint32_t         midi_tx_bytes;

    mna_midi_rx_t    midi_rx;
    uint32_t         midi_clk_phase;
} mna_engine_t;

void mna_engine_init(mna_engine_t *eng, uint32_t sample_rate);
void mna_engine_sync_params(mna_engine_t *eng);
bool mna_engine_post_cmd(mna_engine_t *eng, const mna_cmd_t *cmd);
bool mna_engine_post_midi_byte(mna_engine_t *eng, uint8_t byte);
bool mna_engine_post_midi_panic(mna_engine_t *eng);
void mna_engine_handle_midi_byte(mna_engine_t *eng, uint8_t byte);
void mna_engine_midi_panic(mna_engine_t *eng);
size_t mna_engine_pop_midi_tx(mna_engine_t *eng, uint8_t *dst, size_t max_len);
void mna_engine_process(mna_engine_t *eng, float *out_lr, uint32_t frames);

#ifdef __cplusplus
}
#endif

#endif /* MNA_ENGINE_H */
