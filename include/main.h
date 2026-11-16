#ifndef MAIN_H
#define MAIN_H

#include <stdint.h>
#include <stdio.h>


/** @brief Command-line paths and mode: 1 for compression, 2 for decompression. */
typedef struct
{
    const char* input;
    const char* output;
    int mode, help;
} Options;

/** @brief Parses arguments into out. @return 0 or an argument error. */
int parse_args(int argc, char** argv, Options* out);

/** @brief Copies input to path after validation has completed. @return 0 or an I/O error. */
int save_output(FILE* input, const char* path);

/** @brief Processes paths through a temporary file and fills stats. @return 0 or an error. */
int process_file(const Options* options, uint64_t stats[3]);

/** @brief Runs the archiver. @return 0 on success, nonzero on error. */
int main(int argc, char** argv);

#endif
