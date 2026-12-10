#include "mna/seq.h"

#define MIDI_RT_CLOCK    0xF8u
#define MIDI_RT_START    0xFAu
#define MIDI_RT_CONTINUE 0xFBu
#define MIDI_RT_STOP     0xFCu

static void send_rt(uint8_t byte, bool usb, bool trs, mna_midi_tx_fn tx, void *user)
{
    if (!tx) return;
    if (usb) tx(0, byte, user);
    if (trs) tx(1, byte, user);
}

void mna_midi_sync_on_start(mna_seq_t *seq, bool usb, bool trs, mna_midi_tx_fn tx, void *user)
{
    if (!seq) return;
    seq->midi_tick_acc = 0u;
    seq->midi_ticks_sent = 0u;
    send_rt(MIDI_RT_START, usb, trs, tx, user);
}

void mna_midi_sync_on_stop(mna_seq_t *seq, bool usb, bool trs, mna_midi_tx_fn tx, void *user)
{
    (void)seq;
    send_rt(MIDI_RT_STOP, usb, trs, tx, user);
}

void mna_midi_sync_step_ticks(mna_seq_t *seq, uint32_t frames, float bpm,
                              bool out_usb, bool out_trs, mna_midi_tx_fn tx, void *user)
{
    if (!seq || !seq->playing || (!out_usb && !out_trs) || !tx) return;
    if (bpm < 40.0f) bpm = 40.0f;

    uint32_t sp_tick = (uint32_t)((seq->sample_rate * 2.5f) / bpm);
    if (sp_tick < 16u) sp_tick = 16u;

    seq->midi_tick_acc += frames;
    while (seq->midi_tick_acc >= sp_tick) {
        seq->midi_tick_acc -= sp_tick;
        send_rt(MIDI_RT_CLOCK, out_usb, out_trs, tx, user);
        seq->midi_ticks_sent++;
    }
}

void mna_midi_sync_handle_byte(mna_seq_t *seq, mna_project_t *proj, uint8_t byte)
{
    if (!seq || !proj) return;
    switch (byte) {
    case MIDI_RT_START:
        mna_seq_start(seq, proj);
        seq->ext_tick_counter = 0u;
        break;
    case MIDI_RT_CONTINUE:
        seq->playing = true;
        break;
    case MIDI_RT_STOP:
        mna_seq_stop(seq);
        break;
    case MIDI_RT_CLOCK:
        seq->ext_tick_counter++;
        break;
    default:
        break;
    }
}
