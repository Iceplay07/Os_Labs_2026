#include "allocators.hpp"

#include <string.h>

bool initBuddy(Allocator* allocator) {
    size_t size = allocator->size;
    if ((size & (size - 1)) != 0) {
        return false;
    }

    allocator->maxLevel = levelFor(size);
    allocator->treeSize = 2 * (size / MIN_BLOCK);
    allocator->tree = new signed char[allocator->treeSize];

    size_t first = 1;
    for (int level = allocator->maxLevel; level >= 1; --level) {
        memset(allocator->tree + first, level, first);
        first *= 2;
    }
    return true;
}

void updateBuddyParents(Allocator* allocator, size_t node, int level) {
    while (node > 1) {
        node /= 2;
        int left = allocator->tree[2 * node];
        int right = allocator->tree[2 * node + 1];
        if (left == level && right == level) {
            allocator->tree[node] = level + 1;
        } else {
            int largest = 0;
            if (left > largest) {
                largest = left;
            }
            if (right > largest) {
                largest = right;
            }
            allocator->tree[node] = largest;
        }
        ++level;
    }
}

void* allocBuddy(Allocator* allocator, size_t size) {
    int wanted = levelFor(size);
    if (allocator->tree[1] < wanted) {
        return nullptr;
    }

    size_t node = 1;
    size_t offset = 0;
    size_t blockSize = allocator->size;
    int level = allocator->maxLevel;
    while (level > wanted) {
        blockSize /= 2;
        node *= 2;
        if (allocator->tree[node] < wanted) {
            ++node;
            offset += blockSize;
        }
        --level;
    }
    allocator->tree[node] = -1;
    updateBuddyParents(allocator, node, level);
    return allocator->memory + offset;
}

void freeBuddy(Allocator* allocator, unsigned char* block) {
    size_t offset = block - allocator->memory;
    size_t node = 1;
    size_t blockSize = allocator->size;
    int level = allocator->maxLevel;
    while (allocator->tree[node] != -1) {
        blockSize /= 2;
        node *= 2;
        if (offset >= blockSize) {
            ++node;
            offset -= blockSize;
        }
        --level;
    }
    allocator->tree[node] = level;
    updateBuddyParents(allocator, node, level);
}
