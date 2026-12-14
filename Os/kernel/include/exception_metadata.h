#ifndef MA_BABAR_DUWA_EXCEPTION_METADATA_H
#define MA_BABAR_DUWA_EXCEPTION_METADATA_H

#include <stdbool.h>
#include <stdint.h>

enum {
    CPU_EXCEPTION_COUNT = 32
};

extern const char *const cpu_exception_names[CPU_EXCEPTION_COUNT];

bool cpu_exception_has_error_code(uint64_t vector);
bool cpu_exception_metadata_validate(void);

#endif
