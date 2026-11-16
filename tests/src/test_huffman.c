#include <assert.h>

#include "huffman.h"

#include "test_huffman.h"


void test_tree(void)
{
    uint64_t frequencies[SYMBOLS] = {0};
    Tree tree;
    build_tree(frequencies, &tree);
    assert(tree.root == -1);
    frequencies[42] = 7;
    build_tree(frequencies, &tree);
    assert(tree.root == 42 && tree.nodes[42].parent == -1);
    for (size_t i = 0; i < SYMBOLS; ++i)
    {
        frequencies[i] = 1;
    }

    build_tree(frequencies, &tree);
    assert(tree.count == MAX_NODES && tree.nodes[tree.root].weight == SYMBOLS);
    for (size_t i = 0; i < SYMBOLS; ++i)
    {
        size_t depth = 0;
        int node = (int)i;
        while (tree.nodes[node].parent >= 0)
        {
            int parent = tree.nodes[node].parent;
            assert(tree.nodes[parent].left == node || tree.nodes[parent].right == node);
            node = parent;
            ++depth;
        }

        assert(node == tree.root && depth == 8);
    }

    uint64_t weighted[SYMBOLS] = {5, 9, 12, 13, 16, 45};
    build_tree(weighted, &tree);
    uint64_t cost = 0;
    for (size_t i = 0; i < 6; ++i)
    {
        int node = (int)i;
        while (tree.nodes[node].parent >= 0)
        {
            cost += weighted[i];
            node = tree.nodes[node].parent;
        }
    }

    assert(cost == 224 && tree.nodes[tree.root].weight == 100);
}

int main(void)
{
    test_tree();
    return 0;
}
