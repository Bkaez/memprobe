/* ===========================================================================
 *  chase.c  --  THE CORE OF THE PROJECT. THIS FILE IS YOURS TO WRITE.
 *
 *  Two functions. Everything else in the repository already works.
 * ======================================================================== */
#include "memprobe.h"
#include <stdlib.h> 

/* -----------------------------------------------------------------------
 *  TODO 1 -- build_chain
 *
 *  Turn `buf` into ONE cycle of pointers that visits all n_nodes exactly
 *  once, in RANDOM order. Node i lives at (char*)buf + i*stride.
 *  Each node stores the address of the next node.
 *
 *  WHY RANDOM: a sequential chain is a constant stride, which is exactly
 *  what a hardware prefetcher recognises. It will fetch ahead, hide the
 *  misses, and your latency curve will come out flat and useless.
 *
 *  WHY ONE CYCLE: several short cycles would revisit the same few lines
 *  forever. They stay in L1 no matter how big the buffer is, so every
 *  level looks like L1.
 *
 *  HOW: Sattolo's algorithm. Look it up, understand it, cite it in your
 *  README. It differs from Fisher-Yates by one character, and that one
 *  character is what guarantees a single cycle instead of a permutation.
 *
 *  RETURNS: a pointer to any node in the cycle (the starting point).
 * -------------------------------------------------------------------- */

void *build_chain(void *buf, size_t n_nodes, size_t stride) {
    // Make sure the buffer has at least two nodes.
    if (n_nodes < 2) {
        return NULL;
    }

    // Create an array to store the node indexes.
    size_t *order = malloc(n_nodes * sizeof(size_t));

    // Check whether memory allocation was successful.
    if (order == NULL) {
        return NULL;
    }

    // Store the indexes in their original order.
    for (size_t i = 0; i < n_nodes; i++) {
        order[i] = i;
    }

    // Use Sattolo's algorithm to shuffle the indexes.
    for (size_t i = n_nodes - 1; i > 0; i--) {
        // Select a random index smaller than i.
        size_t j = (size_t)rand() % i;

        // Save the current index temporarily.
        size_t temp = order[i];

        // Move the randomly selected index into position i.
        order[i] = order[j];

        // Complete the swap.
        order[j] = temp;
    }

    // Connect each node to the next node in the shuffled order.
    for (size_t i = 0; i < n_nodes; i++) {
        // Find the address of the current node.
        void **current = (void **)((char *)buf + order[i] * stride);

        // Find the address of the next node, wrapping around at the end.
        void *next = (char *)buf + order[(i + 1) % n_nodes] * stride;

        // Store the next node's address inside the current node.
        *current = next;
    }

    // Save the address of the first node in the cycle.
    void *start = (char *)buf + order[0] * stride;

    // Free the temporary array because the links are now established.
    free(order);

    // Return the starting node of the completed cycle.
    return start;
}


/* -----------------------------------------------------------------------
 *  TODO 2 -- chase_ns_per_access
 *
 *  Walk the cycle n_accesses times and return nanoseconds per access.
 *
 *      while (n--) { p = *(void **)p; }
 *
 *  WHY THIS LOOP: each load depends on the previous one, so the CPU
 *  cannot overlap them. You measure true latency, not throughput.
 *
 *  THREE THINGS THAT WILL BITE YOU:
 *
 *  1. WARM UP. Touch every node once before timing, or your first pass
 *     measures page faults instead of cache misses.
 *
 *  2. STOP THE OPTIMISER. At -O2 a loop whose result is unused is dead
 *     code and will be deleted. You will then measure an empty loop and
 *     report an L1 latency of about 0.05 ns, which is impossible. Use:
 *
 *         __asm__ volatile("" : : "r"(p) : "memory");
 *
 *     after the loop, so the final pointer is considered "used".
 *     (The CI data check rejects anything under 0.2 ns for this reason.)
 *
 *  3. TAKE THE MINIMUM, NOT THE MEAN. Repeat the whole measurement at
 *     least 5 times and return the SMALLEST result. Interrupts and
 *     scheduling only ever ADD time, so the minimum is the closest you
 *     get to the true cost. An average measures the noise too.
 * -------------------------------------------------------------------- */

double chase_ns_per_access(void *start, size_t n_accesses) {

    // Check that we there's a valid starting pointer and accesses to perform.
    if (start == NULL || n_accesses == 0) {
        return 0.0;
    }

    // Create a pointer that starts at the beginning of the chain.
    void *p = start;

    // Set the number of warm-up accesses.
    size_t warmup = n_accesses;

    // Follow the pointer chain once before measuring.
    while (warmup--) {
        p = *(void **)p;
    }

    // Tell the compiler that the warm-up pointer is being used.
    __asm__ volatile("" : : "r"(p) : "memory");

    // Store the smallest measurement found so far.
    double best = 0.0;

    // Repeat the timing process five times.
    for (int repeat = 0; repeat < 5; repeat++) {

        // Reset the pointer to the beginning of the chain.
        p = start;

        // Record the starting time.
        double begin = now_seconds();

        // Set the number of pointer accesses to perform.
        size_t n = n_accesses;

        // Follow the pointer chain for the required number of accesses.
        while (n--) {
            p = *(void **)p;
        }

        // Prevent the compiler from removing the pointer-chasing loop.
        __asm__ volatile("" : : "r"(p) : "memory");

        // Record the finishing time.
        double end = now_seconds();

        // Calculate the total time in nanoseconds.
        double elapsed_ns = (end - begin) * 1000000000.0;

        // Calculate the average time for one memory access.
        double ns_per_access = elapsed_ns / n_accesses;

        // Keep the smallest measurement instead of calculating an average.
        if (repeat == 0 || ns_per_access < best) {
            best = ns_per_access;
        }
    }

    // Return the smallest measured time per memory access.
    return best;
}

