#include "mna/ui.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static mna_engine_t eng;
static mna_ui_t ui;
static uint16_t fb[240u*240u];
static uint16_t key_id(unsigned number) {
    for(unsigned k=0;k<27;k++)if(mna_perf_key_number((uint16_t)k)==number)return (uint16_t)k;
    assert(0); return 0;
}
static void key(unsigned number) {mna_ui_on_key(&ui,&eng,key_id(number),true);}
static void drain(void) {float out[256];mna_engine_process(&eng,out,128);}
static double energy(unsigned row,unsigned value) {
    mna_performance_t perf;
    mna_perf_init(&perf,6,44117);
    mna_perf_apply(&perf,mna_perf_pack(0,5,1),44117);
    mna_perf_apply(&perf,mna_perf_pack(0,(uint8_t)row,(uint8_t)value),44117);
    double sum=0;
    for(unsigned i=0;i<10000;i++) {
        float in=(i&1)?0.4f:-0.4f;
        float out=mna_perf_process(&perf,0,in);
        assert(isfinite(out)); if(i>6000)sum+=(double)out*out;
    }
    return sum;
}
int main(void) {
    mna_engine_init(&eng,44117);eng.test_tone_enabled=false;
    mna_ui_init(&ui,fb);
    assert(ui.performance.value[0][0]==100 && ui.performance.value[0][2]==100);
    for(unsigned k=1;k<=27;k++)assert(mna_perf_key_number(key_id(k))==k);
    mna_ui_set_page(&ui,MNA_PAGE_PERFORMANCE);
    /* Every knob controls its own column. */
    for(unsigned slot=0;slot<4;slot++) {
        uint8_t before=ui.performance.value[slot][0];
        mna_ui_on_encoder(&ui,&eng,(uint16_t)slot,-10);
        assert(ui.performance.value[slot][0]==before-20);
    }
    drain();
    assert(eng.mixer.performance.controls.value[0][0]==80);
    static const unsigned rows[5]={1,7,8,9,10};
    for(unsigned r=0;r<5;r++) {
        key(rows[r]);assert(ui.performance_row==r);
        mna_ui_on_encoder(&ui,&eng,0,r==2?-20:10);
    }
    assert(ui.performance.value[0][1]==20 && ui.performance.value[0][2]==60);
    assert(ui.performance.value[0][3]==20 && ui.performance.value[0][4]==20);
    /* Assign multiple tracks, leave another slot empty, keep transport unchanged. */
    key(16); assert(ui.performance_assign);
    key(14); assert(ui.performance_slot==3);
    unsigned mask=ui.performance.mask[3];
    key(1); assert(ui.performance.mask[3]==(mask^1u));
    key(2); assert(ui.performance.mask[3]==(mask^3u));
    assert(!eng.seq.playing);
    mna_ui_on_encoder(&ui,&eng,1,1);assert(ui.performance_slot==1);
    key(16);assert(!ui.performance_assign);
    for(unsigned i=0;i<4;i++) {
        key(18+i);assert(ui.performance.solo&(1u<<i));
        assert(mna_ui_performance_led(&ui,key_id(18+i))==4);
        key(3+i);assert(ui.performance.mute&(1u<<i));
        assert(mna_ui_performance_led(&ui,key_id(3+i))==4);
    }
    drain();
    /* A full command queue must not display changes that were dropped. */
    mna_cmd_t cmd={.type=MNA_CMD_NONE,.fval=0,.uval=0};
    for(unsigned i=0;i<100;i++)mna_engine_post_cmd(&eng,&cmd);
    unsigned before=ui.performance.value[0][4];
    mna_ui_on_encoder(&ui,&eng,0,1);assert(ui.performance.value[0][4]==before);
    drain();
    mna_ui_tick(&ui,60000);assert(ui.page==MNA_PAGE_PERFORMANCE);
    mna_ui_on_button(&ui,&eng,1,true);assert(ui.page==MNA_PAGE_ABOUT);
    mna_ui_on_button(&ui,&eng,2,true);assert(ui.page==MNA_PAGE_PERFORMANCE);
    /* DSP isolation, overlap, mute priority, multi-solo union and empty slots. */
    mna_performance_t p;mna_perf_init(&p,6,44117);
    mna_perf_apply(&p,mna_perf_pack(0,5,1),44117);
    mna_perf_apply(&p,mna_perf_pack(1,5,3),44117);
    mna_perf_apply(&p,mna_perf_pack(2,5,4),44117);
    mna_perf_apply(&p,mna_perf_pack(3,5,0),44117);
    mna_perf_apply(&p,mna_perf_pack(0,0,50),44117);
    mna_perf_apply(&p,mna_perf_pack(1,0,50),44117);
    assert(fabsf(p.target[0]-.25f)<.0001f && fabsf(p.target[1]-.5f)<.0001f);
    mna_perf_apply(&p,mna_perf_pack(0,7,5),44117);
    assert(p.target[0]>.0f && p.target[2]>0 && p.target[1]==0);
    mna_perf_apply(&p,mna_perf_pack(0,6,1),44117);assert(p.target[0]==0);
    mna_perf_apply(&p,mna_perf_pack(0,7,8),44117);assert(p.target[1]>.0f);
    assert(energy(0,0)<0.000001 && energy(0,100)>100);
    assert(energy(2,10)<energy(2,100)*.01);
    assert(fabs(energy(3,80)-energy(3,0))>.1);
    mna_perf_apply(&p,mna_perf_pack(0,1,70),44117);assert(p.reverb[0]>.69f);
    mna_perf_apply(&p,mna_perf_pack(0,4,80),44117);assert(p.delay[0]>.79f);
    assert(mna_perf_send(.5f,.8f)==1.0f);
    
    mna_ui_set_page(&ui,MNA_PAGE_RAND);ui.key_note_mode=true;
    uint8_t b=eng.project.active_bank,patt=eng.project.active_pattern;
    mna_pattern_t saved=eng.project.banks[b][patt];
    key(8);assert(ui.rand_cursor==7u);key(9);assert(ui.rand_mix_pct[7]==0);
    key(10);assert(ui.rand_mix_pct[7]==50);key(11);assert(ui.rand_mix_pct[7]==100);
    assert(memcmp(&saved,&eng.project.banks[b][patt],sizeof(saved))==0);
    uint32_t rand_seed=ui.acidgen_cfg.seed;key(16);assert(ui.acidgen_cfg.seed!=rand_seed);
    drain();
    mna_ui_set_page(&ui,MNA_PAGE_GEN);key(2);assert(ui.selected_track==5u);
    uint32_t seed=ui.acidgen_cfg.seed;key(15);assert(ui.acidgen_cfg.seed!=seed);
    seed=ui.acidgen_cfg.seed;key(16);assert(ui.acidgen_cfg.seed!=seed);
    
    mna_ui_init(&ui,fb);
    mna_ui_set_page(&ui,MNA_PAGE_PERFORMANCE);
    mna_ui_render(&ui,&eng);
    FILE *f=fopen("performance.rgb565","wb");assert(f);
    assert(fwrite(fb,sizeof(fb),1,f)==1);fclose(f);
    key(16);mna_ui_render(&ui,&eng);
    f=fopen("performance-assign.rgb565","wb");assert(f);
    assert(fwrite(fb,sizeof(fb),1,f)==1);fclose(f);
    puts("performance controls, mapping, queue and DSP passed");
    return 0;
}
