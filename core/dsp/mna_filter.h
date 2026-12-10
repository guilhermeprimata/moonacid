#ifndef MNA_FILTER_H
#define MNA_FILTER_H

#ifdef __cplusplus
extern "C" {
#endif

/* ZDF / TPT State Variable Filter */
typedef struct {
    float ic1eq;
    float ic2eq;
    float g;
    float k;
    float a1, a2, a3;
} mna_svf_t;

void  mna_svf_init(mna_svf_t *f);
void  mna_svf_set(mna_svf_t *f, float cutoff_hz, float q, float sample_rate);
void  mna_svf_tick(mna_svf_t *f, float in, float *out_lp, float *out_bp, float *out_hp);

/* One-pole TPT filter */
typedef struct {
    float z1;
    float g;
} mna_onepole_t;

void  mna_onepole_init(mna_onepole_t *f);
void  mna_onepole_set(mna_onepole_t *f, float cutoff_hz, float sample_rate);
float mna_onepole_lp(mna_onepole_t *f, float in);
float mna_onepole_hp(mna_onepole_t *f, float in);

/* 4-pole ZDF Diode-Ladder Filter (18 dB / 24 dB selectable) */
typedef struct {
    float s[4];
    float g;
    float k;
    float drive;
    int   mode_18db; /* 0 = 24 dB/oct, 1 = 18 dB/oct asymmetric */
} mna_diode_ladder_t;

void  mna_diode_init(mna_diode_ladder_t *f);
void  mna_diode_set(mna_diode_ladder_t *f, float cutoff_hz, float reso_0_1, float sample_rate);
float mna_diode_tick(mna_diode_ladder_t *f, float in);

#ifdef __cplusplus
}
#endif

#endif /* MNA_FILTER_H */
