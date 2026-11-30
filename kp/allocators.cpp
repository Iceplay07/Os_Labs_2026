#include "allocators.hpp"

#include <new>

int levelFor(size_t size) {
    size_t units = (size - 1) / MIN_BLOCK;
    int level = 1;
    while (units > 0) {
        units /= 2;
        ++level;
    }
    return level;
}

Allocator* createMemoryAllocator(void* memory, size_t size, size_t pageSize, Algorithm algorithm) {
    if (!memory || size < MIN_BLOCK) {
        return nullptr;
    }

    Allocator* allocator = nullptr;
    try {
        allocator = new Allocator{};
        allocator->algorithm = algorithm;
        allocator->memory = (unsigned char*)(memory);
        allocator->size = size;

        if (algorithm == MCKUSICK_KARELS && initMcKusick(allocator, pageSize)) {
            return allocator;
        }
        if (algorithm == BUDDY && initBuddy(allocator)) {
            return allocator;
        }
    } catch (std::bad_alloc&) {
        destroyMemoryAllocator(allocator);
        return nullptr;
    }

    destroyMemoryAllocator(allocator);
    return nullptr;
}

void destroyMemoryAllocator(Allocator* allocator) {
    if (allocator) {
        delete[] allocator->pages;
        delete[] allocator->tree;
        delete allocator;
    }
}

void* alloc(Allocator* allocator, size_t size) {
    if (size == 0 || size > allocator->size) {
        return nullptr;
    }
    if (allocator->algorithm == BUDDY) {
        return allocBuddy(allocator, size);
    }
    return allocMcKusick(allocator, size);
}

void free(Allocator* allocator, void* block) {
    if (!block) {
        return;
    }
    unsigned char* address = (unsigned char*)(block);
    if (allocator->algorithm == BUDDY) {
        freeBuddy(allocator, address);
    } else {
        freeMcKusick(allocator, address);
    }
}

size_t metadataBytes(Allocator* allocator) {
    return sizeof(Allocator) + allocator->pageCount * sizeof(Page) + allocator->treeSize;
}
