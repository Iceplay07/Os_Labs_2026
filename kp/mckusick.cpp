#include "allocators.hpp"

#include <string.h>

bool initMcKusick(Allocator* allocator, size_t pageSize) {
    if (pageSize < MIN_BLOCK || (pageSize & (pageSize - 1)) != 0) {
        return false;
    }
    if (allocator->size % pageSize != 0) {
        return false;
    }

    allocator->pageSize = pageSize;
    allocator->pageCount = allocator->size / pageSize;
    allocator->pages = new Page[allocator->pageCount]{};
    return true;
}

size_t takePages(Allocator* allocator, size_t count) {
    size_t run = 0;
    for (size_t i = 0; i < allocator->pageCount; ++i) {
        if (allocator->pages[i].used) {
            run = 0;
        } else {
            ++run;
            if (run == count) {
                size_t first = i + 1 - count;
                for (size_t page = first; page <= i; ++page) {
                    allocator->pages[page].used = true;
                }
                return first;
            }
        }
    }
    return allocator->pageCount;
}

void putSmall(Allocator* allocator, int level, unsigned char* block) {
    int bucket = level - 1;
    unsigned char* head = allocator->buckets[bucket];
    memcpy(block, &head, sizeof(head));
    allocator->buckets[bucket] = block;
}

void* allocMcKusick(Allocator* allocator, size_t size) {
    size_t pageSize = allocator->pageSize;
    size_t pages = 1 + (size - 1) / pageSize;
    if (pages > 2) {
        size_t first = takePages(allocator, pages);
        if (first == allocator->pageCount) {
            return nullptr;
        }
        allocator->pages[first].pageCount = pages;
        return allocator->memory + first * pageSize;
    }

    int level = levelFor(size);
    int bucket = level - 1;
    if (!allocator->buckets[bucket]) {
        size_t first = takePages(allocator, pages);
        if (first == allocator->pageCount) {
            return nullptr;
        }
        allocator->pages[first].bucket = level;
        size_t blockSize = MIN_BLOCK << (level - 1);
        size_t offset = first * pageSize;
        size_t end = offset + pages * pageSize;
        while (offset < end) {
            putSmall(allocator, level, allocator->memory + offset);
            offset += blockSize;
        }
    }

    unsigned char* block = allocator->buckets[bucket];
    unsigned char* next;
    memcpy(&next, block, sizeof(next));
    allocator->buckets[bucket] = next;
    return block;
}

void freeMcKusick(Allocator* allocator, unsigned char* block) {
    size_t offset = block - allocator->memory;
    size_t first = offset / allocator->pageSize;
    Page page = allocator->pages[first];
    if (page.bucket != 0) {
        putSmall(allocator, page.bucket, block);
    } else {
        for (size_t i = first; i < first + page.pageCount; ++i) {
            allocator->pages[i] = Page{};
        }
    }
}
