#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <stddef.h>
#include <stdint.h>


#define SYMBOLS 256
#define MAX_NODES 511

/** @brief A tree node; negative links mark missing children or parent. */
typedef struct
{
    uint64_t weight;
    int16_t left, right, parent;
} Node;

/** @brief Huffman tree with byte values stored at indices 0 through 255. */
typedef struct
{
    Node nodes[MAX_NODES];
    size_t count;
    int16_t root;
} Tree;

/** @brief Builds out from frequencies whose sum fits uint64_t; an empty tree has root -1. */
void build_tree(const uint64_t frequencies[SYMBOLS], Tree* out);

#endif
