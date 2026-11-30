/* ===========================================================================
 *  levels.c -- cache capacities and latencies.  YOU IMPLEMENT cmd_levels.
 *
 *  IDEA: fix the node spacing at one cache line. Sweep the WORKING SET from
 *  about 1 KiB up to 256 MiB, multiplying by 1.25 each step (doubling is too
 *  coarse to locate a 32 KiB L1). Plot ns per access against working set.
 *
 *  WHAT YOU EXPECT TO SEE: flat PLATEAUS where the working set still fits in
 *  a level, separated by KNEES where it stops fitting. Plateau height is
 *  that level's latency; knee position is roughly that level's capacity.
 *
 *  A REAL HIERARCHY SPANS A LARGE RANGE -- roughly 1 ns in L1 up to 80-100 ns
 *  in DRAM. If your fastest and slowest differ by less than about 3x, the
 *  prefetcher is still winning and your chain is probably not random.
 *
 *  WRITE:  working_set_bytes,ns_per_access,cycles_per_access,reps
 *  (cycles = ns * assumed_GHz; state the frequency you assumed in REPORT.md)
 * ======================================================================== */
/* ===========================================================================
 * levels.c -- cache capacities and latencies.
 * Implements cmd_levels.
 * ======================================================================== */

#include "memprobe.h"
#include <stdlib.h>
#include <time.h>

/* Maximum working-set size: 256 MiB. */
#define MAX_WORKING_SET (256ULL * 1024ULL * 1024ULL)

/* Begin with a working set of 1 KiB. */
#define INITIAL_WORKING_SET 1024ULL

/* Use 128-byte spacing between nodes. */
#define STRIDE 128

/* The timing function performs five timing attempts. */
#define REPEATS 5

/* Assume a 3.0 GHz CPU when converting nanoseconds to cycles. */
#define ASSUMED_GHZ 3.0

int cmd_levels(const char *csv_path) {

    /* Create the CSV file and write its header. */
    FILE *csv = open_csv(
        csv_path,
        "working_set_bytes,ns_per_access,cycles_per_access,reps"
    );

    /* Stop if the requested CSV file could not be opened. */
    if (csv_path && !csv) {
        return 1;
    }

    /* Seed the random-number generator. */
    srand((unsigned int)time(NULL));

    /* Pin the process to the first CPU core. */
    pin_to_first_core();

    /* Begin with a working set of 1 KiB. */
    size_t working_set = INITIAL_WORKING_SET;

    /* Increase the working set until we reach 256 MiB. */
    while (working_set <= MAX_WORKING_SET) {

        /* Calculate how many nodes fit in this working set. */
        size_t n_nodes = working_set / STRIDE;

        /* Allocate aligned memory for the current working set. */
        void *buf = alloc_aligned(STRIDE, working_set);

        /* Check whether the allocation succeeded. */
        if (!buf) {
            fprintf(stderr, "cmd_levels: memory allocation failed\n");
            if (csv) fclose(csv);
            return 1;
        }

        /* Build a randomized pointer cycle in the allocated buffer. */
        void *start = build_chain(buf, n_nodes, STRIDE);

        /* Check whether the pointer cycle was successfully built. */
        if (!start) {
            fprintf(stderr, "cmd_levels: chain construction failed\n");
            free_aligned(buf);
            if (csv) fclose(csv);
            return 1;
        }

        /* Measure the latency of following the pointer chain. */
        double ns_per_access = chase_ns_per_access(start, n_nodes);

        /* Convert nanoseconds per access into cycles per access. */
        double cycles_per_access = ns_per_access * ASSUMED_GHZ;

        /* Write the measurements to the CSV file. */
        if (csv) {
            fprintf(
                csv,
                "%zu,%.6f,%.6f,%d\n",
                working_set,
                ns_per_access,
                cycles_per_access,
                REPEATS
            );
        }

        /* Display the measurements in the terminal. */
        printf(
            "Working set: %zu bytes, latency: %.6f ns/access, "
            "%.6f cycles/access\n",
            working_set,
            ns_per_access,
            cycles_per_access
        );

        /* Release the memory before moving to the next size. */
        free_aligned(buf);

        /* Calculate the next working-set size using a 1.25 multiplier. */
        size_t next_working_set = (size_t)(working_set * 1.25);

        /* Make sure the working set increases. */
        if (next_working_set <= working_set) {
            next_working_set = working_set + STRIDE;
        }

        /* Move to the next working-set size. */
        working_set = next_working_set;
    }

    /* Close the CSV file. */
    if (csv) fclose(csv);

    return 0;
}