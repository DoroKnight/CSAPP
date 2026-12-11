#include "cachelab.h"
#include <stdio.h>
#include <stdint.h>
#include <getopt.h>
#include <unistd.h>
#include <limits.h>
#include <stdlib.h>

// Note the verbose switch
static int verbose = 0;     // Default close (0)
// Set, Associativity and Block
static int s = 0;   // set index 
static long S = 0;   // set number: 1 << s
static long E = 0;   // associativity
static int b = 0;   // block offsets
// The cacheline
typedef struct {
    int vaild;
    uint64_t time;
    uint64_t tag;
} CacheLine;
// The cache
typedef struct {
    int set;
    int asso;
    CacheLine *lines;
} Cache;
// Set a cache
static Cache cache;
static int hit_count = 0;
static int miss_count = 0;
static int evictions_count = 0;

/**
 * Print the usage info
 */
void print_usage(char *argv[]) {
    printf("Usage: %s [-hv] -s <num> -E <num> -b <num> -t <file>\n", argv[0]);
    printf("Options:\n");
    printf("  -h         Print this help message.\n");
    printf("  -v         Optional verbose flag.\n");
    printf("  -s <num>   Number of set index bits.\n");
    printf("  -E <num>   Number of lines per set.\n");
    printf("  -b <num>   Number of block offset bits.\n");
    printf("  -t <file>  Trace file.\n");
    printf("\n");
    printf("Examples:\n");
    printf("  linux>  %s -s 4 -E 1 -b 4 -t traces/yi.trace\n", argv[0]);
    printf("  linux>  %s -v -s 8 -E 2 -b 4 -t traces/yi.trace\n", argv[0]);
    exit(0);    // Exit 0 after printing the info .
}

/**
 * Process the cache
 */
void initcache(int s, int b) {
    S = 1 << s;
    cache.set = S;
    cache.asso = E;
    cache.lines = (CacheLine *)calloc(S * E, sizeof(CacheLine));
}

/**
 * Get the set_idx
 */
uint64_t getSetIdx(uint64_t addr) {
    return ((addr >> b) & ((1ULL << s) - 1));
}
/**
 * Get the tag
 */
uint64_t getTag(uint64_t addr) {
    return addr >> (s + b);
}

/**
 * Access the memory
 */
int accessMemory(CacheLine* cacheline, uint64_t tag, uint64_t time) {
    uint64_t minTime = UINT64_MAX, minTimeIdx = 0, flag = 0, isEmpty = 0, i;
    for (i = 0; i < E; i++) {
        CacheLine *cl = cacheline + i;
        if (cl->vaild != 0 && cl->tag == tag) {
            flag = 1;
            cl->time = time;
            break;
        }
        if (cl->time < minTime) {
            minTime = cl->time;
            minTimeIdx = i;
        }
        if (cl->vaild == 0) isEmpty = 1;
    }
    if (flag != 0) {
        return 1;
    } else {
        CacheLine *cl = cacheline + minTimeIdx;
        cl->vaild = 1;
        cl->time = time;
        cl->tag = tag;
        if (isEmpty == 1) return 2;     // Fill the empty block
        else return 3;     // Need to evicte some blocks.
    }
}

/**
 * Process the cache
 */
void proc_cache(char op, uint64_t addr, uint64_t time) {
    if (op == 'I') return;
    uint64_t set_idx, tag;
    CacheLine *cacheline = cache.lines;
    set_idx = getSetIdx(addr);
    tag = getTag(addr);
    int result = accessMemory((cacheline + (set_idx * E)), tag, time);
    switch (op) {
        case 'L':
        case 'S':
            if (result == 1){                
                hit_count++;
                if (verbose) printf(" hit");
            }
            else {
                if (result == 2) {
                    miss_count++;
                    if (verbose) printf(" miss");
                }
                if (result == 3) {
                    miss_count++;
                    evictions_count++;
                    if (verbose) printf(" miss eviction");
                }
            }
            break;
        case 'M':
            if (result == 1){                
                hit_count += 2;
                if (verbose) printf(" hit hit");
            }
            else {
                hit_count++;
                miss_count++;
                if (result == 3) {
                    evictions_count++;
                    if (verbose) printf(" miss eviction hit");
                }
                if (verbose) printf(" miss hit");
            }
            break;
    }
}

int main(int argc, char* argv[]) {
    /* Firstly, parse the arguments */
    int opt = 0;
    char *trace_file = NULL;
    while ((opt = getopt(argc, argv, "hvs:E:b:t:")) != -1) {
        switch (opt) {
            case 'h':
                print_usage(argv);
            case 'v':
                verbose = 1;
                break;
            case 's':
                s = atoi(optarg);
                break;
            case 'E':
                E = atoi(optarg);
                break;
            case 'b':
                b = atoi(optarg);
                break;
            case 't':
                trace_file = optarg;
                break;
        }
    }

    /* Open the trace_file and process the hits */
    // Initialize the cache
    initcache(s, b);
    FILE *fp = fopen(trace_file, "r");
    if (fp == NULL) {
        perror("fopen");
        exit(1);
    }
    char buf[1000], op;
    uint64_t addr;
    int size = 0;
    uint64_t time = 0;
    while (fgets(buf, sizeof(buf), fp) != NULL) {
        if (sscanf(buf, " %c %lx,%d", &op, &addr, &size) == 3) {
            if (verbose) {
                printf("%c %lx,%d", op, addr, size);
            }
            proc_cache(op, addr, ++time);
            if (verbose) {
                printf("\n");
            }
        }
    }

    /* Close the file and summary the hits or misses */
    fclose(fp);
    printSummary(hit_count, miss_count, evictions_count);
    free(cache.lines);
    return 0;
}
