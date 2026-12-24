/* MOONACID v2.0 SysEx CLI Tool */
#include "mna/engine.h"
#include "mna/storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc >= 3 && strcmp(argv[1], "--export-default") == 0) {
        mna_project_t proj;
        mna_project_init_default(&proj);
        uint8_t *buf = (uint8_t *)malloc(MNA_SYSEX_MAX_BYTES);
        if (!buf) return 1;
        size_t len = mna_sysex_encode_project(&proj, buf, MNA_SYSEX_MAX_BYTES);
        FILE *f = fopen(argv[2], "wb");
        if (!f) { free(buf); return 1; }
        fwrite(buf, 1, len, f);
        fclose(f);
        free(buf);
        printf("Exported %zu SysEx bytes to %s\n", len, argv[2]);
        return 0;
    }

    if (argc >= 3 && strcmp(argv[1], "--verify") == 0) {
        FILE *f = fopen(argv[2], "rb");
        if (!f) return 1;
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (sz <= 0) { fclose(f); return 1; }
        uint8_t *buf = (uint8_t *)malloc((size_t)sz);
        if (!buf) { fclose(f); return 1; }
        size_t nread = fread(buf, 1, (size_t)sz, f);
        fclose(f);
        if (nread != (size_t)sz) { free(buf); return 1; }
        mna_project_t proj;
        bool ok = mna_sysex_decode_project(buf, (size_t)sz, &proj);
        free(buf);
        printf("Verify %s: %s (BPM=%u)\n", argv[2], ok ? "OK" : "FAILED", ok ? (unsigned)proj.bpm : 0u);
        return ok ? 0 : 1;
    }

    printf("Usage: sysex_tool --export-default <out.syx> | --verify <in.syx>\n");
    return 1;
}
