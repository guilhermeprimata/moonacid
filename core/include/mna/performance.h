#ifndef MNA_PERFORMANCE_H
#define MNA_PERFORMANCE_H
#include <stdint.h>
#include <stdbool.h>

/* Runtime performance overlay. Project and flash format remain unchanged.
 * UI commands are applied at audio block boundaries through the engine queue. */
typedef struct {
    uint8_t mask[4], value[4][5], mute, solo;
} mna_perf_controls_t;
typedef struct {
    mna_perf_controls_t controls;
    float gain[8], target[8], lp[8], alpha[8];
    float reverb[8], delay[8], drive[8];
    uint8_t filtered[8], tracks;
} mna_performance_t;

/* Diagram numbers are white keys 1..16, then black keys 17..27.
 * The BSP emits chromatic F3..G5 IDs. Never treat these as diagram numbers. */
static inline uint8_t mna_perf_key_number(uint16_t key) {
    static const uint8_t map[27]={1,17,2,18,3,19,4,5,20,6,21,7,8,22,9,23,10,24,11,12,25,13,26,14,15,27,16};
    return key<27u ? map[key] : 0u;
}
static inline void mna_perf_controls_init(mna_perf_controls_t *c, uint8_t tracks) {
    for(unsigned i=0;i<sizeof(*c);i++)((unsigned char *)c)[i]=0u;
    for(unsigned s=0;s<4;s++) {
        c->value[s][0]=100u; c->value[s][2]=100u;
        for(unsigned t=0;t<tracks;t++)
            if(t*4u/tracks==s)c->mask[s]|=(uint8_t)(1u<<t);
    }
}
/* Fields 0..4 = VOL,REV,LPF,SAT,DLY; 5 = membership, 6 = mute, 7 = solo. */
static inline uint32_t mna_perf_pack(uint8_t slot,uint8_t field,uint8_t value) {
    return ((uint32_t)slot<<16)|((uint32_t)field<<8)|value;
}
static inline bool mna_perf_control(mna_perf_controls_t *c,uint32_t packed) {
    unsigned s=packed>>16, field=(packed>>8)&255u, v=packed&255u;
    if(s>=4u || field>7u || (field<5u && v>100u))return false;
    if(field<5u)c->value[s][field]=(uint8_t)v;
    else if(field==5u)c->mask[s]=(uint8_t)v;
    else if(field==6u)c->mute=(uint8_t)v&15u;
    else c->solo=(uint8_t)v&15u;
    return true;
}
static inline void mna_perf_rebuild(mna_performance_t *p,float sr) {
    unsigned solo_tracks=0;
    for(unsigned s=0;s<4;s++)if(p->controls.solo&(1u<<s))solo_tracks|=p->controls.mask[s];
    for(unsigned t=0;t<p->tracks;t++) {
        float gain=1.0f, rev=0, delay=0, drive=0;
        unsigned cutoff=100;
        bool mute=solo_tracks && !(solo_tracks&(1u<<t));
        for(unsigned s=0;s<4;s++)if(p->controls.mask[s]&(1u<<t)) {
            const uint8_t *v=p->controls.value[s];
            gain*=(float)v[0]*0.01f;
            if(v[1]>rev)rev=(float)v[1];
            if(v[2]<cutoff)cutoff=v[2];
            if(v[3]>drive)drive=(float)v[3];
            if(v[4]>delay)delay=(float)v[4];
            if(p->controls.mute&(1u<<s))mute=true;
        }
        p->target[t]=mute?0.0f:gain;
        p->reverb[t]=rev*0.01f; p->delay[t]=delay*0.01f; p->drive[t]=drive*0.01f;
        p->filtered[t]=(uint8_t)(cutoff<100u);
        float x=(float)cutoff*0.01f;
        float fc=60.0f+18000.0f*x*x*x;
        p->alpha[t]=fc/(fc+sr*0.15915494f);
    }
}
static inline void mna_perf_init(mna_performance_t *p,uint8_t tracks,float sr) {
    for(unsigned i=0;i<sizeof(*p);i++)((unsigned char *)p)[i]=0u; p->tracks=tracks;
    mna_perf_controls_init(&p->controls,tracks);
    for(unsigned t=0;t<tracks;t++)p->gain[t]=1.0f;
    mna_perf_rebuild(p,sr);
}
static inline void mna_perf_apply(mna_performance_t *p,uint32_t value,float sr) {
    if(mna_perf_control(&p->controls,value))mna_perf_rebuild(p,sr);
}
static inline float mna_perf_process(mna_performance_t *p,unsigned t,float in) {
    if(p->filtered[t]) {
        p->lp[t]+=p->alpha[t]*(in-p->lp[t]); in=p->lp[t];
    } else p->lp[t]=in;
    float drive=p->drive[t];
    if(drive>0.0f) {
        float x=in*(1.0f+3.0f*drive);
        if(x>3.0f)x=3.0f;
        if(x< -3.0f)x= -3.0f;
        float x2=x*x;
        in=x*(27.0f+x2)/((27.0f+9.0f*x2)*(1.0f+0.5f*drive));
    }
    float d=p->target[t]-p->gain[t];
    p->gain[t]+=d*0.002f;
    if(d<0.00001f && d> -0.00001f)p->gain[t]=p->target[t];
    return in*p->gain[t];
}
static inline float mna_perf_send(float base,float add) {
    float v=base+add; return v>1.0f?1.0f:v;
}
#endif
