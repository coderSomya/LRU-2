## Implementation of thread-safe, 2-random LRU cache

### Benchmarks
```
Threads           : 8
Total ops         : 4000000
Duration (s)      : 33.5627
Throughput (ops/s): 119180
Hit rate          : 50.0113%
```

### Latency (nanoseconds)
```
p50 : 333
p95 : 498667
p99 : 883125
max : 37662500
```

### Get Started
```
make
./lru2
```