#ifndef MA_BABAR_DUWA_SERIAL_H
#define MA_BABAR_DUWA_SERIAL_H

#include <stdint.h>

void serial_initialize(void);
void serial_write(const char *text);
void serial_write_dec(uint64_t value);
void serial_write_hex(uint64_t value);

#endif
