#ifndef MNA_TYPES_H
#define MNA_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MNA_VERSION_MAJOR 1u
#define MNA_VERSION_MINOR 0u
#define MNA_VERSION_PATCH 0u
#define MNA_VERSION_STRING "1.0.0"

#define MNA_DEFAULT_SAMPLE_RATE 44118u
#define MNA_DEFAULT_BLOCK_SIZE  64u

/* Fixed 8-channel mixer order */
typedef enum {
    MNA_CH_DRUMS_GROUP = 0,    /* 1: Sums channels 2..6 */
    MNA_CH_KICK        = 1,    /* 2: Synthesized 808/909-style kick */
    MNA_CH_ELSEKICK_GROUP = 2, /* 3: Sums channels 4..6 */
    MNA_CH_RIDE        = 3,    /* 4: Synthesized 808/909-style ride */
    MNA_CH_CLAP        = 4,    /* 5: Synthesized 808/909-style clap */
    MNA_CH_HIHATS      = 5,    /* 6: Synthesized 808/909-style closed/open hats */
    MNA_CH_ACID_A      = 6,    /* 7: Acid bass voice A */
    MNA_CH_ACID_B      = 7,    /* 8: Acid bass voice B */
    MNA_CH_COUNT       = 8
} mna_channel_id_t;

typedef enum {
    MNA_STYLE_808 = 0,
    MNA_STYLE_909 = 1
} mna_drum_style_t;

#ifdef __cplusplus
}
#endif

#endif /* MNA_TYPES_H */
