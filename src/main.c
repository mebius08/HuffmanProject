#include <inttypes.h>
#include <string.h>

#include "archive.h"

#include "main.h"


int parse_args(int argc, char** argv, Options* out)
{
    *out = (Options){0};
    for (size_t i = 1; i < (size_t)argc; ++i)
    {
        const char* arg = argv[i];
        if (!strcmp(arg, "-h") || !strcmp(arg, "--help"))
        {
            out->help = 1;
        }
        else if (!strcmp(arg, "-a") || !strcmp(arg, "--archive") ||
                 !strcmp(arg, "-d") || !strcmp(arg, "--dearchive"))
        {
            if (out->mode)
            {
                return 1;
            }

            out->mode = !strcmp(arg, "-a") || !strcmp(arg, "--archive") ? 1 : 2;
        }
        else if (!strcmp(arg, "-f") || !strcmp(arg, "--file") ||
                 !strcmp(arg, "-o") || !strcmp(arg, "--output"))
        {
            const char** path = !strcmp(arg, "-f") || !strcmp(arg, "--file") ? &out->input : &out->output;
            if (*path != NULL || ++i == (size_t)argc || argv[i][0] == '\0')
            {
                return 1;
            }

            *path = argv[i];
        }
        else
        {
            return 1;
        }
    }

    return !out->help && (!out->mode || out->input == NULL || out->output == NULL);
}

int save_output(FILE* input, const char* path)
{
    FILE* output = fopen(path, "wb");
    if (output == NULL)
    {
        return 1;
    }

    uint8_t buffer[4096];
    size_t size;
    int error = 0;
    while ((size = fread(buffer, 1, sizeof(buffer), input)) > 0)
    {
        if (fwrite(buffer, 1, size, output) != size)
        {
            error = 1;
            break;
        }
    }

    error |= ferror(input);
    if (fclose(output) != 0)
    {
        error = 1;
    }

    return error;
}

int process_file(const Options* options, uint64_t stats[3])
{
    FILE* input = fopen(options->input, "rb");
    if (input == NULL)
    {
        return 1;
    }

    FILE* temporary = tmpfile();
    if (temporary == NULL)
    {
        fclose(input);
        return 1;
    }

    int error = options->mode == 1 ? archive_file(input, temporary, stats) : dearchive_file(input, temporary, stats);
    if (fclose(input) != 0)
    {
        error = 1;
    }

    if (!error && (fflush(temporary) != 0 || fseek(temporary, 0, SEEK_SET) != 0))
    {
        error = 1;
    }

    if (!error)
    {
        error = save_output(temporary, options->output);
    }

    if (fclose(temporary) != 0)
    {
        error = 1;
    }

    return error;
}

int main(int argc, char** argv)
{
    Options options;
    if (parse_args(argc, argv, &options))
    {
        fputs("Invalid arguments. Use huffman -h.\n", stderr);
        return 1;
    }

    if (options.help)
    {
        int error = puts("Usage: huffman -a|-d -f INPUT -o OUTPUT\n"
                         "-a, --archive    -d, --dearchive\n"
                         "-f, --file       -o, --output       -h, --help") == EOF || fflush(stdout) != 0;
        if (error)
        {
            fputs("Cannot write to stdout.\n", stderr);
        }

        return error;
    }

    uint64_t stats[3];
    if (process_file(&options, stats))
    {
        fputs("Cannot process file: invalid data or I/O error.\n", stderr);
        return 1;
    }

    if (printf("%" PRIu64 "\n%" PRIu64 "\n%" PRIu64 "\n", stats[0], stats[1], stats[2]) < 0 || fflush(stdout) != 0)
    {
        fputs("Cannot write to stdout.\n", stderr);
        return 1;
    }

    return 0;
}
