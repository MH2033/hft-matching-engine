# hft-matching-engine

A limit order book and matching engine written in C++23. The engine runs on its own thread and talks to the outside world through lock-free queues, so the hot path never takes a lock.

## Features

- **Price-time priority matching.** Better price wins; at the same price, the earlier order fills first. Trades execute at the resting (maker) order's price.
- **Order types:** limit orders with **GTC** (good-till-cancel) and **FOK** (fill-or-kill) time-in-force.
- **Add / cancel / modify.** Cancels are O(1) via an order-id index. A modify keeps any quantity already filled, and the order goes to the back of the queue at its new price.
- **Execution reports.** Each message produces zero or more `Fill` reports followed by one `Ack` with the final status (`Resting`, `PartiallyFilled`, `Filled`, `Modified`, `Cancelled`, `Rejected`).
- **L2 book snapshot** via `getLevelInfo(side, depth)`: price, total quantity and order count per level.

## How it works

- **Book layout.** Each side is a `std::map<Price, Level>` with a side-aware comparator, so bids and asks share the same code and `begin()` is always the best price. A level is a FIFO `std::list` of orders, and an `unordered_map<Id, list::iterator>` points straight at each resting order.
- **FOK check before matching.** `canFill` walks the opposite side's level totals first. If the order can't be filled in full, nothing gets touched.
- **Threading.** `Dispatcher` owns the book and a `std::jthread` running the engine loop. Clients `submit()` messages and `poll()` reports over two SPSC ring buffers.
- **SPSC ring buffer.** Fixed capacity (power of two, index masking), with acquire/release atomics on head and tail and no locks or allocations.
- **Busy-spin with `_mm_pause`.** The engine thread spins instead of sleeping, which keeps wake-up latency low. It's named `engine` so it shows up clearly in `perf`/`htop`.
- **Clean shutdown.** When the stop token fires, the loop drains any messages still queued before it exits.

## Building

Requirements: CMake ≥ 3.28, Ninja, and a C++23 compiler (GCC 14+ or Clang 18+). The engine uses x86 intrinsics and `pthread`, so you'll need Linux on x86-64. GoogleTest is fetched automatically if it isn't installed.

```sh
cmake --preset release        # -O3, -march=native, LTO
cmake --build --preset release
```

Other presets:

| Preset           | What it's for                                  |
|------------------|------------------------------------------------|
| `debug`          | ASan + UBSan, warnings as errors               |
| `release`        | Benchmarks and real runs                       |
| `relwithdebinfo` | Profiling with symbols                         |

Every target builds with a strict warning set (`-Wconversion`, `-Wsign-conversion`, `-Wshadow`, …). Run `cmake --build --preset debug --target format` to apply `.clang-format`, or `--target format-check` to check formatting in CI.

## Testing

```sh
cmake --preset debug && cmake --build --preset debug
ctest --preset debug
```

The scenario tests cover resting, crossing, price-time priority, partial fills, FOK, cancel/modify and rejects. There's also a randomized end-to-end test: it pushes 200k generated messages through the threaded dispatcher and checks the report stream against a single-threaded reference run of the same order book. It also checks invariants such as no trade-through, sequenced acks and all-or-nothing FOK.

## Benchmarking

```sh
./build/release/bench/hft_bench [num_messages] [rate_per_sec]
# defaults: 2,000,000 messages at 1,000,000 msgs/s
```

The benchmark runs a seeded workload (about 45% adds, 40% cancels, 15% modifies, with the mid-price drifting and some orders crossing) and reports:

- **Throughput:** submit as fast as possible and count acks.
- **Latency:** submit at a fixed rate and measure submit → ack. It prints p50 through p99.99 and max, and skips the first 10% as warm-up.

Pin the threads to two separate physical cores (not SMT siblings) for steadier numbers, e.g. `taskset -c 2,4 ./build/release/bench/hft_bench`. Check `/sys/devices/system/cpu/cpuN/topology/thread_siblings_list` to see which cores share a physical core.

## Optimization log

Every step below is measured the same way: `release` preset, default arguments (2M messages, 1M msgs/s for latency), pinned with `taskset -c 2,4`, 5 runs. Each column shows the median across the 5 runs. Latencies are submit → ack in nanoseconds.

**Machine:** AMD Ryzen 9 5900HX (8C/16T), `performance` governor, GCC 15.2, Linux 7.0.

| # | Change | Commit | Throughput (M msgs/s) | p50 | p90 | p99 | p99.9 | p99.99 | max |
|---|--------|--------|----------------------:|----:|----:|----:|------:|-------:|----:|
| 0 | Baseline | `170c8b4` | 5.94 | 350 | 755 | 2,076 | 12,233 | 541,631 | 689,721 |

### 0. Baseline

This is the engine as described above: `shared_ptr` orders in a `std::list` per level, `std::map` price ladders, an `unordered_map` order index, and two 1024-slot SPSC queues.

The median and p90 hold steady from run to run. From p99 onward the numbers swing widely. Two of the five runs had p99 above 200 µs, so treat the tail columns as noisy. The latency test sends at a fixed rate and measures from each message's scheduled send time. A single engine stall therefore also delays every message queued behind it, and that shows up in many samples.

On SMT siblings (`taskset -c 2,3`), p50 drops to about 230 ns and throughput rises to about 6.5M msgs/s, because the two threads share L1/L2 cache. Those runs aren't used in this table.

## Layout

```
include/   order book, level, order, messages, SPSC ring buffer, dispatcher
src/       order book and dispatcher implementation
bench/     workload generator + engine benchmark
tests/     GoogleTest suites
cmake/     compiler options, sanitizers, clang-format targets
```

## License

GPL-3.0. See [LICENSE](LICENSE).
