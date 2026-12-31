#pragma once
#include <stddef.h>
#include <stdint.h>

enum input { NONE, APPROVE, DENY, CLOSED };
int stage(const void *data, size_t size);
int inspect(uint64_t *title);
int publish(uint64_t title);
void discard(void);
uint64_t milliseconds(void);
enum input poll_input(void);
void show(uint64_t title, uint32_t size, const unsigned char digest[32]);
void serve(int client);
int listen_local(void);
