#include "core.h"
#include <arpa/inet.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#ifdef __3DS__
#include <mbedtls/sha256.h>
#else
#include <openssl/evp.h>
#endif

int listen_local(void) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(35353);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int yes = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    if (bind(fd, (struct sockaddr *)&addr, sizeof addr) || listen(fd, 1)) {
        close(fd);
        return -1;
    }
    return fd;
}

static int receive(int client, unsigned char *out, size_t length) {
    while (length) {
        ssize_t n = recv(client, out, length, 0);
        if (n <= 0) return -1;
        out += n;
        length -= n;
    }
    return 0;
}

static int reply(int client, const char *message) {
    size_t n = strlen(message);
    return send(client, message, n, 0) == (ssize_t)n;
}

static const char *transfer(int client, uint32_t size, const unsigned char *expected) {
    static unsigned char buffer[16384];
    unsigned char actual[32];
#ifdef __3DS__
    mbedtls_sha256_context hash;
    mbedtls_sha256_init(&hash);
    if (mbedtls_sha256_starts_ret(&hash, 0)) return "invalid\n";
#else
    EVP_MD_CTX *hash = EVP_MD_CTX_new();
    if (!hash || !EVP_DigestInit_ex(hash, EVP_sha256(), NULL)) {
        EVP_MD_CTX_free(hash);
        return "invalid\n";
    }
#endif
    const char *error = NULL;
    while (size) {
        size_t chunk = size > sizeof buffer ? sizeof buffer : size;
        if (receive(client, buffer, chunk)) {
            error = "unknown\n";
            break;
        }
        if (stage(buffer, chunk)) {
            error = "storage\n";
            break;
        }
#ifdef __3DS__
        if (mbedtls_sha256_update_ret(&hash, buffer, chunk)) {
#else
        if (!EVP_DigestUpdate(hash, buffer, chunk)) {
#endif
            error = "invalid\n";
            break;
        }
        size -= chunk;
    }
#ifdef __3DS__
    if (!error && mbedtls_sha256_finish_ret(&hash, actual)) error = "invalid\n";
    mbedtls_sha256_free(&hash);
#else
    if (!error && !EVP_DigestFinal_ex(hash, actual, NULL)) error = "invalid\n";
    EVP_MD_CTX_free(hash);
#endif
    if (!error && memcmp(actual, expected, 32)) error = "digest\n";
    return error;
}

static const char *request(int client) {
    unsigned char header[36];
    if (receive(client, header, sizeof header)) return "unknown\n";
    uint32_t size;
    memcpy(&size, header, sizeof size);
    size = ntohl(size);
    if (!size || size > 16u << 20) return "invalid\n";
    const char *error = transfer(client, size, header + 4);
    if (error) return error;
    uint64_t title;
    if (inspect(&title)) return "invalid\n";
    show(title, size, header + 4);
    if (!reply(client, "waiting\n")) return "unknown\n";
    uint64_t start = milliseconds();
    for (;;) {
        enum input input = poll_input();
        if (milliseconds() - start >= 20000) return "expired\n";
        if (input == DENY) return "denied\n";
        if (input == CLOSED) return "unknown\n";
        if (input == APPROVE) return publish(title) ? "install\n" : "installed\n";
    }
}

void serve(int client) {
    const char *result = request(client);
    discard();
    reply(client, result);
}
