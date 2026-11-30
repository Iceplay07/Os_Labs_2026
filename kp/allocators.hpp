#pragma once

#include <stddef.h>
#include <limits.h>

enum { MIN_BLOCK = alignof(max_align_t), BUCKET_COUNT = sizeof(size_t) * CHAR_BIT };

enum Algorithm {
    MCKUSICK_KARELS,
    BUDDY
};

struct Page {
    bool used;
    int bucket;
    size_t pageCount;
};

struct Allocator {
    Algorithm algorithm;
    unsigned char* memory;
    size_t size;

    size_t pageSize;
    size_t pageCount;
    Page* pages;
    unsigned char* buckets[BUCKET_COUNT];

    int maxLevel;
    signed char* tree;
    size_t treeSize;
};

bool initMcKusick(Allocator* allocator, size_t pageSize);
void* allocMcKusick(Allocator* allocator, size_t size);
void freeMcKusick(Allocator* allocator, unsigned char* block);

bool initBuddy(Allocator* allocator);
void* allocBuddy(Allocator* allocator, size_t size);
void freeBuddy(Allocator* allocator, unsigned char* block);

int levelFor(size_t size);
Allocator* createMemoryAllocator(void* memory, size_t size, size_t pageSize, Algorithm algorithm);
void destroyMemoryAllocator(Allocator* allocator);
void* alloc(Allocator* allocator, size_t size);
void free(Allocator* allocator, void* block);
size_t metadataBytes(Allocator* allocator);
