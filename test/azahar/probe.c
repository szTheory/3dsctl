#include <3ds.h>
#include <stdio.h>

static void mark(const char *path, Result result) {
    FILE *out = fopen(path, "w");
    if (out) {
        fprintf(out, "%08lx\n", (unsigned long)result);
        fclose(out);
    }
}

static Result install(void) {
    FILE *cia = fopen("sdmc:/fixture.cia", "rb");
    if (!cia) return -1;
    Result result = amInit();
    if (R_SUCCEEDED(result)) {
        Handle handle;
        result = AM_StartCiaInstall(MEDIATYPE_SD, &handle);
        if (R_SUCCEEDED(result)) {
            static unsigned char buffer[16384];
            u64 offset = 0;
            size_t size;
            while ((size = fread(buffer, 1, sizeof buffer, cia))) {
                u32 written;
                result = FSFILE_Write(handle, &written, offset, buffer, size, 0);
                if (R_FAILED(result)) break;
                if (written != size) {
                    result = -1;
                    break;
                }
                offset += written;
            }
            if (ferror(cia) || !offset) result = -1;
            if (R_FAILED(result)) AM_CancelCIAInstall(handle);
            else result = AM_FinishCiaInstall(handle);
        }
        amExit();
    }
    fclose(cia);
    return result;
}

int main(void) {
    gfxInitDefault();
    consoleInit(GFX_TOP, NULL);
    puts("3dsctl probe\nA: install self-built fixture");
    mark("sdmc:/ready", 0);
    bool attempted = false;
    while (aptMainLoop()) {
        hidScanInput();
        if (!attempted && (hidKeysDown() & KEY_A)) {
            attempted = true;
            mark("sdmc:/pressed", 0);
            mark("sdmc:/import", install());
        }
        gspWaitForVBlank();
    }
    gfxExit();
    return 0;
}
