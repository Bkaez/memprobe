# Measurement summary

Pooled across every committed run. Latencies from shared
virtual machines: treat the spread as real uncertainty.

| architecture   |   runs |   fastest ns |   slowest ns |         ratio | first knee   | worst run-to-run spread   |
|:---------------|-------:|-------------:|-------------:|--------------:|:-------------|:--------------------------|
| arm64-apple    |      5 |         0    |        154.6 |   1.54555e+11 | 7.3 MiB      | 19.8x                     |
| arm64-linux    |      5 |         1.22 |        137.8 | 113.2         | 28.0 MiB     | 3.4x                      |
| x86_64-linux   |      5 |         1.27 |        131.3 | 103.3         | 11.5 MiB     | 9.4x                      |
