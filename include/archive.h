#ifndef ARCHIVE_H
#define ARCHIVE_H

#include <stdint.h>
#include <stdio.h>


/** @brief Compresses input from its start; stats receives input, payload and header sizes. @return 0 or error. */
int archive_file(FILE* input, FILE* output, uint64_t stats[3]);

/** @brief Validates and decodes input; stats receives payload, decoded and header sizes. @return 0 or error. */
int dearchive_file(FILE* input, FILE* output, uint64_t stats[3]);

#endif
