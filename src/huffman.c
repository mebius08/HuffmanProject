#include "huffman.h"


void build_tree(const uint64_t frequencies[SYMBOLS], Tree* out)
{
    out->count = SYMBOLS;
    for (size_t i = 0; i < SYMBOLS; ++i)
    {
        out->nodes[i] = (Node){frequencies[i], -1, -1, -1};
    }

    for (;;)
    {
        int16_t first = -1, second = -1;
        for (size_t i = 0; i < out->count; ++i)
        {
            if (out->nodes[i].weight == 0 || out->nodes[i].parent >= 0)
            {
                continue;
            }

            if (first < 0 || out->nodes[i].weight < out->nodes[first].weight)
            {
                second = first;
                first = (int16_t)i;
            }
            else if (second < 0 || out->nodes[i].weight < out->nodes[second].weight)
            {
                second = (int16_t)i;
            }
        }

        out->root = first;
        if (second < 0)
        {
            return;
        }

        out->nodes[out->count] = (Node)
        {
            out->nodes[first].weight + out->nodes[second].weight, first, second, -1
        };
        out->nodes[first].parent = out->nodes[second].parent = (int16_t)out->count;
        ++out->count;
    }
}
