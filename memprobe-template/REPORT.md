# memprobe: Measuring Memory Hierarchies Across Three Processor Architectures

**Blessed Kutyauripo** · CS 321 · Fall 2026 · [repository link]

> Delete these instructions as you write. Every number you state must come
> from a file committed under `data/`. Aim for 1500–2500 words.

## 1. What I measured and how

This project measures memory access time on three Github hosted runner architectures (x86_64-linux, arm64-linux and arm64-apple). It uses a working set test to look at access time as the working set size increases and a stride test to look at node spacing. The results come from the data/<architecture>/run-<n>/ files that have been committed.

The stride test checks gaps of 4 through 1,024 bytes in powers of two. line.csv shows the access time for a randomised chain in a 256mib buffer. Each node holds a 32-bit relative index so we can have the 4 byte stride without overlapping full pointers. We'd expect the access time to vary as the stride approaches and then exceeds the cache line size. The results are compared to the OS report in machine.txt.

The working set test sees memory usage increase by around 25% at each step (from 1,024 to 218,836,671 bytes). Nodes are 128 bytes apart. If the line is fairly flat then the access time is remaining pretty much the same. A sudden rise (a knee) may indicate that the data no longer fits as well in the faster cache and so more of the requests are going to the slower memory. The cycles column is based on a processor speed of 3.0ghz. That speed wasn't actually measured so I've gone with nanoseconds in this report.

The chain is random rather than being read in order. A pattern of reading memory in sequence can be picked up by hardware features known as prefetchers which will go and fetch the data for the next memory reference before it's actually requested. That can lead to the measured access time being artificially low and the access time of individual memory references being masked. In a pointer chase scenario each next address is determined by the value just read so it's harder for the processor to be able to work on multiple unrelated memory references at the same time. Sattolo's algorithm is used to ensure that every node is part of a single loop. This is important as having a number of small loops each returning to just a portion of the buffer could make the test appear to show that more memory fits in cache than actually does. Sattolo's original paper is on the generation of a random cyclic permutation and Gries and Xue give a proof of the single cycle property [3, 4].

Prior to timing each point the program simply goes through the chain once to warm it up. It then times the chain five times and takes the fastest of those. This minimises the effect of any interruptions and scheduler delays, but of course gives you the fastest of the five rather than the normal access time or the full spread of the results. Each architecture has five runs (run-14 to run-18) which are timestamped from 30th November 2026 to 4th December 2026 over four different dates. These are repeat runs, not five different physical machines.
## 2. Results

The comparison below uses the middle value at each working-set size across the five runs. The shaded area is the minimum-to-maximum range of the readings above zero at that size. The 107 Apple zero readings are omitted from the plotted access time curve and the summary calculations because zero nanoseconds is not a realistic memory-access time. Those records remain in the repository and were treated as a problem with the measurements.

![Comparison](../site/plots/comparison.png)
| Architecture | Cache line size | Largest jump | Fastest | Slowest |
|---|---:|---:|---:|---:|
| x86_64-linux | 64 B | 11.5 MiB | 1.27 ns | 131.32 ns |
| arm64-linux | 64 B | 28.0 MiB | 1.22 ns | 137.79 ns |
| arm64-apple | 128 B | 7.3 MiB | 1.15 ns | 154.55 ns |

*The analysis script's “knee” is the working-set point immediately before the largest jump checked against the previous point between two neighboring median points. It is a largest change indicator, not necessarily the first cache boundary or the actual size of a cache.

### x86-64 Linux

![x86-64 Linux working-set test](../site/plots/x86_64-linux-levels.png)

The x86-64 curve has several clear ranges of access times. At working sets below approximately 100 KiB, the median values range from about 1.27 to 3.73 ns. Between 1 and 8 MiB, the median is fairly steady, with values from 13.51 to 16.38 ns. A major rise occurs between 12,030,675 and 15,038,343 bytes: the median increases from 42.52 to 82.65 ns, a ratio of approximately 1.94. The curve then approaches a high-access-time region. At the largest tested working set, the median is 131.32 ns, while the five individual run values span 121.19 to 152.70 ns.

Machine records identify two hardware setups: three AMD EPYC 7763 runs (32 KiB L1 data, 512 KiB L2) and two AMD EPYC 9V45 runs (48 KiB L1 data, 1 MiB L2). All report 64-byte lines and 32 MiB visible L3. The combined graph therefore combines hardware setups.

### ARM64 Linux

![ARM64 Linux working-set test](../site/plots/arm64-linux-levels.png)

The ARM64 Linux curve has a much more gradual middle section prior to the big jump. The median is between 1.22 and 4.04ns below 100kib. From 1 to 8mib the median ranges from 5.31 to 34.48ns so you can see that it's not a perfectly flat plateau. The biggest jump we looked at against the previous point is between 29,371,762 and 36,714,702 bytes: the median goes from 51.24 to 107.81ns (a ratio of about 2.10). At the largest working set the median is 137.79ns and the individual runs range from 131.70 to 153.14ns.

All five of the machine records identify an Arm Neoverse N2 and all report 64kib L1 data cache, 1mib L2, 128mib L3 and 64 byte cache lines. Arm's documentation describes separate L1 instruction and data caches, a unified L2 and 64 byte cache lines. It also notes that a computer system may have a system level cache in addition to the core [5]. The OS record is of some use as background but doesn't tell us that the measured knee is precisely at the physical L3.

### ARM64 Apple

![ARM64 Apple working-set test](../site/plots/arm64-apple-levels.png)

The Apple numbers are the most suspect. Of the 280 working set observations over five runs, 107 are precisely zero. The first median above zero is at 110,965 bytes. Of the medians above zero that are valid, the curve goes from 17.80ns at 7,699,632 bytes to 44.18ns at 9,624,540 bytes. That's the largest adjacent increase we've looked at, roughly 2.48. There's a very sharp rise after that: the median is 105.14ns at 12,030,675 bytes. At the largest working set the median is 154.55ns (individual runs ranging from 129.54 to 158.52ns).

All the Apple records state 128 byte lines. Cache hardware is different though: three of the runs report 128kib of L1 data and 12mib of L2; two report 64kib of L1 data and 4mib of L2. The records don't list an L3 size. The records don't show an L3 size. That doesn't prove the physical processor in question has no L3 cache.

The stride test doesn't actually reveal the line size on any architecture. The pooled median access time is pretty much flat across all the strides we've tested: 127.86 to 133.01ns on x86-64 Linux, 133.45 to 138.71ns on ARM64 Linux and 136.34 to 148.42ns on ARM64 Apple. I therefore report 64, 64 and 128 bytes as the values reported by the OS in machine.txt rather than the values we've discovered via the stride experiment. The flatness of the curves suggests that this particular 256mib randomised traversal is dominated by large working set access behaviour and doesn't really expose a stride knee.
## 3. Comparison

The biggest jump is at 7.3mib for Apple, 11.5mib for x86-64 Linux and 28.0mib for ARM64 Linux. ARM64 Linux goes up in a more gradual fashion before its big jump, Apple goes up quite sharply and then gets into another region of high access time. These could be due to different cache architectures but don't appear to be identifying each knee as a specific cache boundary. The arm docs describe separate Neoverse N2 L1 caches and a unified L2, with the possibility of further platform cache structures [5].

For the smallest working sets the lowest median above zero we see is 1.22ns on ARM64 Linux versus 1.27ns on x86-64 Linux and 1.15ns on Apple. The Apple number has to be taken with the zero reading caveat and can't be taken as evidence that Apple has the fastest L1 cache. At the largest working set we tested x86-64 Linux has the lowest median (131.32ns), ARM64 Linux is next at 137.79ns and Apple is last at 154.55ns. These are the hosted run comparisons, not a controlled ranking of the processor families.

The OS reports three cache levels for the two Linux environments. For Apple the records show L1 and L2 only, with no L3 size given. That's the only thing we can say definitively about the depth of the hierarchy from the data at hand. The experiment doesn't really make it clear how many actual cache levels there are from the curves. The vendor spec is also the reason why you have to be very careful about VM visible metadata: the AMD product page for the EPYC 7763 lists 256 MB of L3, whereas the machine.txt from the runner reports 32mib of visible L3 [6]. The difference isn't apparent from this repository at all and could be due to the detail the VM is exposing or simply a subset of the physical processor. It would be wrong to take the runner's record as a complete description of the actual processor chip.

Another issue when comparing the machines arises from the same 128 byte gap between nodes in levels.c. That matches the 128 byte line size reported on Apple but is double the 64 byte line size reported by both of the Linux systems. So the Linux experiment effectively hits every other cache line whereas the Apple experiment has one node per reported line. The x-axis is the allocated working set size rather than the same number of cache lines on each machine. That makes the cache size comparisons a bit less meaningful and is a design flaw of the current implementation.
## 4. Average memory access time

Null explains that average memory access time depends on how long a cache hit takes, how often a cache misses, and how much extra time a miss takes [1]. Because this project does not collect hardware performance-counter hit rates, I use an explicit example assumption rather than claiming to have measured one. For a simplified two-region model:

\[
AMAT = T_{fast} + (1-h)(T_{slow}-T_{fast})
\]

Here, `T_fast` is the median of the per-working-set medians at working sets up to 1 MiB; `T_slow` is the median of the per-working-set medians at working sets of at least 112,044,376 bytes; and `h` is an assumed hit rate. This model treats the small-working-set region as the fast path and the large-working-set region as the slow path. It is not a full L1/L2/L3 average-access-time model, because the experiment does not separately measure each cache's hit time and chance of missing at the next cache level after a miss at the previous level.

Using a 95% assumed hit rate gives the following estimates:

| Architecture | Fast proxy | Slow proxy | Estimated AMAT at 95% hit rate |
|---|---:|---:|---:|
| x86_64-linux | 3.22 ns | 129.02 ns | 9.51 ns |
| arm64-linux | 2.24 ns | 136.70 ns | 8.96 ns |
| arm64-apple | 5.73 ns | 148.20 ns | 12.85 ns |

The result changes a lot when the assumed hit rate changes. At 90%, the estimates become 15.80 ns, 15.68 ns, and 19.98 ns, respectively. At 99%, they become 4.48 ns, 3.58 ns, and 7.15 ns. A five-percentage-point change from 95% to 90% therefore changes the estimate substantially. The hit rate is an assumption, not a result from `levels.csv`; the table should be read as an example calculation demonstrating how cache hit probability affects effective access time.

## 5. What these measurements cannot support

The most robust conclusions are directly from the data: each architecture has five runs; the working set curves have different largest jumps; large working sets have vastly higher median access times than small working sets; and the machine records show different cache configurations. All of that is in the committed files.

The knees can be useful clues rather than direct measures of L1, L2 or L3 capacity. They can vary depending on the way cache data is laid out, the level of shared cache contention, the way memory addresses are mapped into the cache, VM placement, page behaviour and background activity. At the widest point we have x86-64 at 121.19-152.70ns, ARM64 Linux at 131.70-153.14ns and Apple at 129.54-158.52ns. Those bands are such that the small cross-platform differences are statistically insignificant.

The runner records don't list the physical host, other users or jobs, the processor speed at the time, the temperature at the time or the exact memory setup. Minimum of five timing doesn't get rid of those effects or establish a typical access time. The configurations also vary within the x86-64 and Apple groups. AMD lists 256 MB of L3 for a full EPYC 7763, the runner has 32mib of L3 visible [6]. That discrepancy is why the cache information as seen by the VM shouldn't be automatically taken as the complete physical processor.

The Apple zero readings are a data issue. The CSVS have 107 zero values in them, particularly at the small working sets. A zero duration is not a valid access time (you can't have a zero duration). The data we have doesn't tell us whether that's due to the timer just not being accurate enough, whether it's simply a case of the time being too short to measure, or whether it's a timing issue on that platform. They're excluded from the corrected graph and the corrected summaries of positive access times (which is the right thing to do), but they're still in the raw data and must be reported. A more robust follow-up would be to increase the number of dependent accesses at the small working sets or to use a more precise timing method which has been validated on the runner.

The stride test doesn't give us a cache line knee at all, its flat values don't demonstrate identical line behaviour. A randomised 256mib traversal is likely to be dominated by large working set access time and hence will have very low reuse across the various nodes that share a line. The working set test itself uses 128 byte spacing throughout. A more robust follow-up would be to vary the spacing according to the line size detected, design the stride test to ensure that a number of the nodes being tested can use the same cache line and use hardware tools to count the actual cache hits and misses on a known physical host. As it stands, the cache line sizes are OS reported values and the inferred cache capacities from the knees are only approximate.

## 6. References

[1] L. Null, *Essentials of Computer Organization and Architecture*, 6th ed., Jones & Bartlett Learning, 2023, §6.4, “Cache Memory,” especially “Effective Access Time and Hit Ratio.” [Publisher/platform chapter listing](https://www.oreilly.com/library/view/essentials-of-computer/9781284259445/xhtml/9781284261202_CH06_04.xhtml).

[2] R. E. Bryant and D. R. O'Hallaron, *Computer Systems: A Programmer's Perspective*, 3rd ed., Pearson, 2015, Chapter 6, “The Memory Hierarchy.” [Pearson book information](https://www.pearson.com/en-us/subject-catalog/p/redirected-product/P200000003479/9780134092669).

[3] S. Sattolo, “An algorithm to generate a random cyclic permutation,” *Information Processing Letters*, vol. 22, no. 6, pp. 315–317, 1986. https://doi.org/10.1016/0020-0190(86)90073-6.

[4] D. Gries and J. Xue, “Generating a Random Cyclic Permutation,” Cornell University Department of Computer Science Technical Report TR86-786, September 1986. [Cornell technical report](https://www.cs.cornell.edu/info/people/gries/TechReports/86-786.pdf).

[5] Arm Limited, *Arm Neoverse N2 PMU Guide*, Issue 3.0, 2024, §§3.2.5–3.2.6. [Official Arm documentation](https://documentation-service.arm.com/static/66ace844882fec713ef48199).

[6] Advanced Micro Devices, “AMD EPYC 7763,” official product specifications. [AMD product page](https://www.amd.com/en/products/processors/server/epyc/7003-series/amd-epyc-7763.html).

