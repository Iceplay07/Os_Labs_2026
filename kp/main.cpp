#include "allocators.hpp"

#include <algorithm>
#include <iterator>
#include <string>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>


bool verify(Allocator* allocator) {
    char* first =  (char*)alloc(allocator, 50);
    char* second = (char*)(alloc(allocator, 50));
    if (!first || !second) {
        return false;
    }

    memset(first, 'a', 50);
    memset(second, 'b', 50);
    for (int i = 0; i < 50; ++i) {
        if (first[i] != 'a' || second[i] != 'b') {
            return false;
        }
    }
    free(allocator, first);
    free(allocator, second);

    size_t request = 5 * allocator->pageSize;
    if (allocator->algorithm == BUDDY) {
        request = allocator->size;
    }
    void* block = alloc(allocator, request);
    free(allocator, block);
    return block != nullptr;

}

double elapsedNs(timespec start, timespec end) {
    return (end.tv_sec - start.tv_sec) * 1e9 + end.tv_nsec - start.tv_nsec;
}

bool measure(Allocator* allocator, size_t sizes[], int count) {
    void* blocks[32768];
    double allocTimes[9];
    double freeTimes[9];
    int passes = sizeof(allocTimes) / sizeof(allocTimes[0]);

    for (int pass = 0; pass <= passes; ++pass) {
        timespec start, middle, end;
        int clockErrors = clock_gettime(CLOCK_MONOTONIC, &start);
        for (int i = 0; i < count; ++i) {
            blocks[i] = alloc(allocator, sizes[i]);
        }
        clockErrors += clock_gettime(CLOCK_MONOTONIC, &middle);
        for (int i = 0; i < count; ++i) {
            free(allocator, blocks[i]);
        }
        clockErrors += clock_gettime(CLOCK_MONOTONIC, &end);
        if (clockErrors != 0 || std::find(blocks, blocks + count, nullptr) != blocks + count) {
            return false;
        }
        if (pass > 0) {
            allocTimes[pass - 1] = elapsedNs(start, middle) / count;
            freeTimes[pass - 1] = elapsedNs(middle, end) / count;
        }
    }

    std::sort(allocTimes, allocTimes + passes);
    std::sort(freeTimes, freeTimes + passes);
    std::string line = "alloc ns: " + std::to_string(allocTimes[passes / 2]);
    line += ", free ns: " + std::to_string(freeTimes[passes / 2]);
    line += ", metadata bytes: " + std::to_string(metadataBytes(allocator)) + "\n";
    write(STDOUT_FILENO, line.data(), line.size());
    return true;
}

bool benchmark(void* memory, size_t arenaSize, size_t pageSize, Algorithm algorithm) {
    size_t sizes[32768];
    size_t mixed[] = {17, 50, 128, 513, 1000, 3073, 8193, 5 * pageSize};
    size_t requests[] = {50, 5 * pageSize, 0};
    int counts[] = {32768, 256, 2048};

    for (int test = 0; test < 3; ++test) {
        size_t request = requests[test];
        int count = counts[test];
        for (int i = 0; i < count; ++i) {
            sizes[i] = request ? request : mixed[i % 8];
        }
        std::string line = "Requests: " + std::to_string(count);
        line += request ? ", block bytes: " + std::to_string(request) : ", mixed sizes";
        line += '\n';
        write(STDOUT_FILENO, line.data(), line.size());

        Allocator* allocator = createMemoryAllocator(memory, arenaSize, pageSize, algorithm);
        bool measured = allocator && measure(allocator, sizes, count);
        destroyMemoryAllocator(allocator);
        if (!measured) {
            return false;
        }

        if (request > 0) {
            allocator = createMemoryAllocator(memory, arenaSize, pageSize, algorithm);
            if (!allocator) {
                return false;
            }
            size_t blocks = 0;
            while (alloc(allocator, request)) {
                ++blocks;
            }
            size_t payload = blocks * request;
            double utilization = 100.0 * payload / (arenaSize + metadataBytes(allocator));
            destroyMemoryAllocator(allocator);

            line = "Capacity: " + std::to_string(blocks) + " blocks";
            line += ", payload: " + std::to_string(payload) + " bytes";
            line += ", utilization: " + std::to_string(utilization) + "%\n";
            write(STDOUT_FILENO, line.data(), line.size());
        }
    }
    return true;
}

int main(int argc, char* argv[]) {
    bool checkOnly = argc == 2 && strcmp(argv[1], "--check") == 0;
    if (argc > 1 && !checkOnly) {
        char message[] = "Usage: allocator_bench [--check]\n";
        write(STDERR_FILENO, message, sizeof(message) - 1);
        return 1;
    }

    long pageSize = sysconf(_SC_PAGESIZE);
    if (pageSize <= 0) {
        char message[] = "Cannot get page size.\n";
        write(STDERR_FILENO, message, sizeof(message) - 1);
        return 1;
    }

    size_t arenaSize = (checkOnly ? 16 : 4096) * pageSize;
    void* memory = mmap(nullptr, arenaSize, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (memory == MAP_FAILED) {
        char message[] = "mmap failed.\n";
        write(STDERR_FILENO, message, sizeof(message) - 1);
        return 1;
    }

    bool passed = true;
    Algorithm algorithms[] = {MCKUSICK_KARELS, BUDDY};
    for (Algorithm algorithm : algorithms) {
        std::string name = algorithm == BUDDY ? "Buddy\n" : "McKusick-Karels\n";
        write(STDOUT_FILENO, name.data(), name.size());

        Allocator* allocator = createMemoryAllocator(memory, 16 * pageSize, pageSize, algorithm);
        passed = allocator && verify(allocator);
        destroyMemoryAllocator(allocator);
        if (passed && !checkOnly) {
            passed = benchmark(memory, arenaSize, pageSize, algorithm);
        }
        if (!passed) {
            break;
        }
    }
    munmap(memory, arenaSize);

    if (!passed) {
        char message[] = "Allocator check or benchmark failed.\n";
        write(STDERR_FILENO, message, sizeof(message) - 1);
        return 1;
    }
    char message[] = "Allocator checks passed.\n";
    write(STDOUT_FILENO, message, sizeof(message) - 1);
    return 0;
}
