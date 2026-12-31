#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static const char *script;
static uint64_t now;
static unsigned calls;

int stage(const void *data, size_t size) {
    return !data || !size || !strcmp(script, "storage");
}

int inspect(uint64_t *title) {
    *title = 0x000400000f7a0100;
    return !strcmp(script, "invalid");
}

int publish(uint64_t title) {
    calls++;
    return !title || !strcmp(script, "install");
}

void discard(void) {}
uint64_t milliseconds(void) { return now; }

void show(uint64_t title, uint32_t size, const unsigned char digest[32]) {
    if (!title || !size || !digest) abort();
}

enum input poll_input(void) {
    now += 1000;
    if (!strcmp(script, "approved")) return APPROVE;
    if (!strcmp(script, "denied")) return DENY;
    if (!strcmp(script, "install")) return APPROVE;
    if (!strcmp(script, "waiting")) {
        char byte;
        if (read(STDIN_FILENO, &byte, 1) != 1) return CLOSED;
        return CLOSED;
    }
    return NONE;
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    script = argv[1];
    int server = listen_local();
    if (server < 0) return 1;
    puts("ready");
    fflush(stdout);
    int client = accept(server, NULL, NULL);
    close(server);
    if (client < 0) return 1;
    serve(client);
    close(client);
    unsigned expected = !strcmp(script, "approved") || !strcmp(script, "install");
    return calls != expected;
}
