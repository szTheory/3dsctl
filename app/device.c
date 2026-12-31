#include "core.h"
#include <3ds.h>
#include <malloc.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

static Handle file;
static u64 offset;
static AM_TitleInfo candidate;
static const char path[] = "/3dsctl.part";

int stage(const void *data, size_t size) {
    if (!file) {
        Result rc = FSUSER_OpenFileDirectly(&file, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""),
            fsMakePath(PATH_ASCII, path), FS_OPEN_CREATE | FS_OPEN_READ | FS_OPEN_WRITE, 0);
        if (R_FAILED(rc) || R_FAILED(FSFILE_SetSize(file, 0))) return -1;
    }
    u32 count;
    if (R_FAILED(FSFILE_Write(file, &count, offset, data, size, FS_WRITE_FLUSH)) || count != size)
        return -1;
    offset += count;
    return 0;
}

int inspect(uint64_t *title) {
    AM_TitleInfo existing;
    if (R_FAILED(AM_GetCiaFileInfo(MEDIATYPE_SD, &candidate, file))) return -1;
    *title = candidate.titleID;
    if ((*title >> 32) != 0x00040000) return -1;
    return R_SUCCEEDED(AM_GetTitleInfo(MEDIATYPE_SD, 1, &candidate.titleID, &existing)) ? -1 : 0;
}

int publish(uint64_t title) {
    Handle dest;
    if (R_FAILED(AM_StartCiaInstall(MEDIATYPE_SD, &dest))) return -1;
    static unsigned char buffer[16384];
    for (u64 pos = 0; pos < offset;) {
        u32 count, written;
        if (R_FAILED(FSFILE_Read(file, &count, pos, buffer, sizeof buffer)) || !count ||
            R_FAILED(FSFILE_Write(dest, &written, pos, buffer, count, 0)) || written != count) {
            AM_CancelCIAInstall(dest);
            return -1;
        }
        pos += count;
    }
    if (R_FAILED(AM_FinishCiaInstall(dest))) return -1;
    AM_TitleInfo installed;
    return R_FAILED(AM_GetTitleInfo(MEDIATYPE_SD, 1, &candidate.titleID, &installed)) ||
        installed.titleID != title || installed.version != candidate.version;
}

void discard(void) {
    if (file) {
        FSFILE_Close(file);
        remove("sdmc:/3dsctl.part");
    }
}

uint64_t milliseconds(void) { return osGetTime(); }

void show(uint64_t title, uint32_t size, const unsigned char digest[32]) {
    printf("Install CIA on SD?\nTitle %016llx\nVersion %u, %lu bytes\nSHA-256\n",
        (unsigned long long)title, candidate.version, (unsigned long)size);
    for (int i = 0; i < 32; i++) printf("%02x", digest[i]);
    puts("\nA: install   B: deny   20 seconds");
    hidScanInput();
}

enum input poll_input(void) {
    gspWaitForVBlank();
    if (!aptMainLoop()) return CLOSED;
    hidScanInput();
    if (hidKeysDown() & KEY_B) return DENY;
    if (hidKeysDown() & KEY_A) return APPROVE;
    return NONE;
}

int main(void) {
    gfxInitDefault();
    consoleInit(GFX_TOP, NULL);
    u32 *memory = memalign(0x1000, 0x100000);
    if (!memory || R_FAILED(socInit(memory, 0x100000)) || R_FAILED(amInit())) return 1;
    int server = listen_local();
    if (server < 0) return 1;
    puts("3dsctl emulator only\nWaiting for one CIA");
    int client = accept(server, NULL, NULL);
    close(server);
    if (client >= 0) {
        serve(client);
        close(client);
    }
    amExit();
    socExit();
    free(memory);
    gfxExit();
    return 0;
}
