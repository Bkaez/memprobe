/* ===========================================================================
 *  line.c -- cache line size by stride sweep.   YOU IMPLEMENT cmd_line.
 *
 *  IDEA: allocate a buffer bigger than the last-level cache. Chase it with
 *  node spacing (stride) of 4, 8, 16 ... 1024 bytes. While the stride is
 *  SMALLER than a cache line, several nodes share one line and one miss, so
 *  the cost per access is low. Once the stride reaches the line size, every
 *  access needs its own line. The curve flattens there.
 *
 *  WHAT YOU EXPECT TO SEE: a rise that levels off at 64 bytes on x86-64 and
 *  on most Arm server parts, and at 128 bytes on Apple Silicon. Do not
 *  assume -- measure it, then compare with what `memprobe verify` reports.
 *
 *  WRITE one CSV row per stride:   stride_bytes,ns_per_access,reps
 * ======================================================================== */
/* ===========================================================================
 * line.c -- cache line size by stride sweep.
 * Implements cmd_line.
 * ======================================================================== */

#include "memprobe.h"
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

/* Use a 256 MiB buffer so the test can exceed many last-level caches. */
#define BUFFER_SIZE (256ULL * 1024ULL * 1024ULL)

/* Number of timing attempts for each stride. */
#define REPEATS 5

/*
 * Measure a chain whose nodes contain 32-bit relative offsets.
 *
 * This allows a 4-byte node stride: each node stores a 4-byte index
 * instead of an 8-byte pointer.
 */
static double measure_offset_chain(
    unsigned char *buf,
    size_t n_nodes,
    size_t stride,
    uint32_t *order
) {
    /* Initialize the node indexes in their original order. */
    for (size_t i = 0; i < n_nodes; i++) {
        order[i] = (uint32_t)i;
    }

    /* Shuffle the indexes using Sattolo's algorithm. */
    for (size_t i = n_nodes - 1; i > 0; i--) {
        size_t j = (size_t)rand() % i;

        uint32_t temp = order[i];
        order[i] = order[j];
        order[j] = temp;
    }

    /* Link every node to the next node in the shuffled cycle. */
    for (size_t i = 0; i < n_nodes; i++) {
        size_t next = (i + 1) % n_nodes;

        uint32_t *current =
            (uint32_t *)(buf + (size_t)order[i] * stride);

        /* Store the index of the next node, not its full address. */
        *current = order[next];
    }

    /* Start at the first node in the shuffled cycle. */
    unsigned char *start = buf + (size_t)order[0] * stride;

    /* Warm up by visiting every node once. */
    unsigned char *p = start;

    for (size_t i = 0; i < n_nodes; i++) {
        uint32_t next_index = *(uint32_t *)p;
        p = buf + (size_t)next_index * stride;
    }

    /* Prevent the compiler from removing the warm-up traversal. */
    __asm__ volatile("" : : "r"(p) : "memory");

    /* Keep track of the fastest timing result. */
    double best = 0.0;

    /* Perform five timing attempts. */
    for (int repeat = 0; repeat < REPEATS; repeat++) {
        /* Restart at the beginning of the chain. */
        p = start;

        /* Record the starting time. */
        double begin = now_seconds();

        /* Follow the dependent chain for one complete traversal. */
        for (size_t i = 0; i < n_nodes; i++) {
            uint32_t next_index = *(uint32_t *)p;
            p = buf + (size_t)next_index * stride;
        }

        /* Prevent the compiler from deleting the timed traversal. */
        __asm__ volatile("" : : "r"(p) : "memory");

        /* Record the finishing time. */
        double end = now_seconds();

        /* Calculate nanoseconds per access. */
        double elapsed_ns = (end - begin) * 1000000000.0;
        double ns_per_access = elapsed_ns / (double)n_nodes;

        /* Keep the smallest measurement. */
        if (repeat == 0 || ns_per_access < best) {
            best = ns_per_access;
        }
    }

    return best;
}

/* Run the stride sweep and write its results to CSV. */
int cmd_line(const char *csv_path) {
    /* Create the CSV file and write its header. */
    FILE *csv = open_csv(
        csv_path,
        "stride_bytes,ns_per_access,reps"
    );

    /* Stop if the CSV file could not be opened. */
    if (csv_path && !csv) {
        return 1;
    }

    /* Allocate one large, aligned buffer. */
    unsigned char *buf = alloc_aligned(64, (size_t)BUFFER_SIZE);

    if (!buf) {
        fprintf(stderr, "cmd_line: buffer allocation failed\n");
        if (csv) fclose(csv);
        return 1;
    }

    /* Seed the random-number generator. */
    srand((unsigned int)time(NULL));

    /* Pin the process to one CPU core for more consistent timings. */
    pin_to_first_core();

    /* Test strides of 4, 8, 16, 32, ..., 1024 bytes. */
    for (size_t stride = 4; stride <= 1024; stride *= 2) {
        /* Calculate how many nodes fit in the buffer. */
        size_t n_nodes = (size_t)BUFFER_SIZE / stride;

        /* The relative node indexes must fit in 32 bits. */
        if (n_nodes > UINT32_MAX) {
            fprintf(stderr, "cmd_line: too many nodes\n");
            free_aligned(buf);
            if (csv) fclose(csv);
            return 1;
        }

        /* Allocate temporary storage for the shuffled node indexes. */
        uint32_t *order = malloc(n_nodes * sizeof(uint32_t));

        if (!order) {
            fprintf(stderr, "cmd_line: index allocation failed\n");
            free_aligned(buf);
            if (csv) fclose(csv);
            return 1;
        }

        /* Build the random chain and measure its access latency. */
        double ns_per_access = measure_offset_chain(
            buf, n_nodes, stride, order
        );

        /* Write one CSV row for this stride. */
        if (csv) {
            fprintf(
                csv,
                "%zu,%.6f,%d\n",
                stride,
                ns_per_access,
                REPEATS
            );
        }

        /* Display the result in the terminal too. */
        printf(
            "Stride: %zu bytes, latency: %.6f ns/access\n",
            stride,
            ns_per_access
        );

        /* Release the temporary index array before the next stride. */
        free(order);
    }

    /* Release the large memory buffer. */
    free_aligned(buf);

    /* Close the CSV file. */
    if (csv) fclose(csv);

    return 0;
}