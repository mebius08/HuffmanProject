#include <string.h>

#include "huffman.h"

#include "archive.h"


/** @brief Writes a big-endian integer using size bytes. @return 0 or an I/O error. */
int write_number(FILE* file, uint64_t number, size_t size)
{
    for (size_t i = size; i > 0; --i)
    {
        if (fputc((int)((number >> ((i - 1) * 8)) & 255), file) == EOF)
        {
            return 1;
        }
    }

    return 0;
}

/** @brief Reads a big-endian integer into out. @return 0 or an input error. */
int read_number(FILE* file, size_t size, uint64_t* out)
{
    *out = 0;
    for (size_t i = 0; i < size; ++i)
    {
        int byte = fgetc(file);
        if (byte == EOF)
        {
            return 1;
        }

        *out = (*out << 8) | (uint8_t)byte;
    }

    return 0;
}

/** @brief Counts input bytes into zeroed frequencies and total. @return 0 or an input/size error. */
int count_bytes(FILE* input, uint64_t frequencies[SYMBOLS], uint64_t* total)
{
    int byte;
    while ((byte = fgetc(input)) != EOF)
    {
        if (*total == UINT64_MAX)
        {
            return 1;
        }

        ++frequencies[byte];
        ++*total;
    }

    return ferror(input) || fseek(input, 0, SEEK_SET) != 0;
}

int archive_file(FILE* input, FILE* output, uint64_t stats[3])
{
    uint64_t frequencies[SYMBOLS] = {0};
    stats[0] = stats[1] = 0;
    if (count_bytes(input, frequencies, &stats[0]))
    {
        return 1;
    }

    size_t symbols = 0;
    for (size_t i = 0; i < SYMBOLS; ++i)
    {
        symbols += frequencies[i] != 0;
    }

    stats[2] = 6 + 9 * symbols;
    if (fwrite("HUF1", 1, 4, output) != 4 || write_number(output, symbols, 2))
    {
        return 1;
    }

    for (size_t i = 0; i < SYMBOLS; ++i)
    {
        if (frequencies[i] && (fputc((int)i, output) == EOF || write_number(output, frequencies[i], 8)))
        {
            return 1;
        }
    }

    Tree tree;
    build_tree(frequencies, &tree);
    uint8_t byte = 0, used = 0, path[SYMBOLS];
    uint64_t remaining = stats[0];
    int symbol;
    while ((symbol = fgetc(input)) != EOF)
    {
        if (frequencies[symbol] == 0)
        {
            return 1;
        }

        --frequencies[symbol];
        --remaining;
        size_t length = 0;
        int node = symbol;
        while (tree.nodes[node].parent >= 0)
        {
            int parent = tree.nodes[node].parent;
            path[length++] = tree.nodes[parent].right == node;
            node = parent;
        }

        if (length == 0)
        {
            path[length++] = 0;
        }

        while (length > 0)
        {
            byte = (uint8_t)((byte << 1) | path[--length]);
            if (++used == 8)
            {
                if (fputc(byte, output) == EOF)
                {
                    return 1;
                }

                ++stats[1];
                byte = used = 0;
            }
        }
    }

    if (used != 0)
    {
        if (fputc(byte << (8 - used), output) == EOF)
        {
            return 1;
        }

        ++stats[1];
    }

    return remaining != 0 || ferror(input) || ferror(output);
}

int dearchive_file(FILE* input, FILE* output, uint64_t stats[3])
{
    char magic[4];
    uint64_t frequencies[SYMBOLS] = {0}, symbols, total = 0;
    if (fread(magic, 1, 4, input) != 4 || memcmp(magic, "HUF1", 4) ||
        read_number(input, 2, &symbols) || symbols > SYMBOLS)
    {
        return 1;
    }

    int previous = -1;
    for (size_t i = 0; i < symbols; ++i)
    {
        int symbol = fgetc(input);
        uint64_t frequency;
        if (symbol <= previous || read_number(input, 8, &frequency) ||
            frequency == 0 || frequency > UINT64_MAX - total)
        {
            return 1;
        }

        frequencies[symbol] = frequency;
        total += frequency;
        previous = symbol;
    }

    Tree tree;
    build_tree(frequencies, &tree);
    stats[0] = 0;
    stats[1] = total;
    stats[2] = 6 + 9 * symbols;
    unsigned byte = 0, left = 0;
    while (total > 0)
    {
        int node = tree.root;
        do
        {
            if (left == 0)
            {
                int next = fgetc(input);
                if (next == EOF)
                {
                    return 1;
                }

                byte = (unsigned)next;
                left = 8;
                ++stats[0];
            }

            unsigned bit = (byte >> --left) & 1;
            if (node >= SYMBOLS)
            {
                node = bit ? tree.nodes[node].right : tree.nodes[node].left;
            }
            else if (bit)
            {
                return 1;
            }
        }
        while (node >= SYMBOLS);

        if (frequencies[node] == 0 || fputc(node, output) == EOF)
        {
            return 1;
        }

        --frequencies[node];
        --total;
    }

    return (byte & ((1u << left) - 1)) != 0 || fgetc(input) != EOF || ferror(input) || ferror(output);
}
