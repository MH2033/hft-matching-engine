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

Every step below uses the `release` preset with default arguments (2M messages, 1M msgs/s for latency), pinned with `taskset -c 2,4`, with background apps closed. Steps 0–2 were each run 5 times, alternating with the build before them in the same session. Steps 3 and 4 were each run 10 times, one after the other in the same session, without alternating. Each column shows the median across the runs. Latencies are submit → ack in nanoseconds.

**Machine:** AMD Ryzen 9 5900HX (8C/16T), `performance` governor, GCC 15.2, Linux 7.0.

Each step is tagged `opt-N-<name>`. Check out a tag (e.g. `git checkout opt-0-baseline`) to build and re-run that step.

| # | Change | Tag | Throughput (M msgs/s) | p50 | p90 | p99 | p99.9 | p99.99 | max |
|---|--------|--------|----------------------:|----:|----:|----:|------:|-------:|----:|
| 0 | Baseline | `opt-0-baseline` | 6.45 | 331 | 472 | 1,600 | 4,546 | 173,617 | 329,452 |
| 1 | Rehash-free order index, on-demand trade allocation | `opt-1-rehash-free-index` | 6.94 | 320 | 474 | 1,566 | 3,642 | 15,346 | 47,417 |
| 2 | Direct-mapped order index, pre-faulted | `opt-2-direct-mapped-index` | 8.53 | 294 | 459 | 1,526 | 3,532 | 16,111 | 39,166 |
| 3 | Orders stored by value, no `shared_ptr` refcounting | `opt-3-no-shared-ptr` | 8.75 | 313 | 483 | 1,359 | 3,348 | 11,226 | 30,977 |
| 4 | SPSC head and tail on separate cache lines | `opt-4-spsc-false-sharing` | 9.08 | 296 | 457 | 1,401 | 3,298 | 13,453 | 48,110 |

### 0. Baseline

This is the engine as described above: `shared_ptr` orders in a `std::list` per level, `std::map` price ladders, an `unordered_map` order index, and two 1024-slot SPSC queues.

Up to p99.9 the numbers are steady from run to run. p99.99 and max are where the outliers show up. Background load (a music player, a browser) can push p99 from about 2 µs to over 150 µs, which is why steps are only ever compared in the same session. The latency test sends at a fixed rate and measures from each message's scheduled send time. A single engine stall therefore also delays every message queued behind it, and that shows up in many samples.

On SMT siblings (`taskset -c 2,3`), p50 drops to about 230 ns and throughput rises to about 6.5M msgs/s, because the two threads share L1/L2 cache. Those runs aren't used in this table.

### 1. Rehash-free order index, on-demand trade allocation

An `operator new` counter run over the benchmark workload showed 3.5 heap allocations per add. Two of them could be removed without changing the design:

- `matchAgainst` reserved room for 10 trades on every call, but 81% of adds don't trade. Without the reserve, the vector only allocates when a trade happens.
- The order index grows to about 40k orders and rehashed 7 times along the way. Each rehash moves every node at once. The book now reserves 65,536 slots up front.

The big win is the tail. p99.99 was 14–17 µs in all five runs, against 158–256 µs in every baseline run: about 11x lower. Max dropped from about 330 µs to about 47 µs. The rehashes caused most of the old spikes. Throughput rose about 8%, and this build was ahead in every one of the five pairs of runs. p99.9 fell from 4.5 to 3.6 µs, and p50 to p99 barely moved. The reserve removal on its own was too noisy to measure separately.

### 2. Direct-mapped order index, pre-faulted

Order IDs are dense, so the `unordered_map` index became a `std::vector<std::optional<OrderPointers::iterator>>` indexed by ID. A cancel or modify is now a single array access: no hashing, no bucket-then-node pointer chase, and no node allocated for each resting order.

The table is sized for 2^20 IDs and written in full when the book is built (`resize`, not `reserve`). The first version only reserved it, which left the first write to each 4 KB page to fault in the middle of the hot path. That build was 14% faster but pushed p99.99 from about 14 µs to 60–150 µs. Writing the table up front moves those page faults to startup. An ID past the table's size still works, but the table then grows during trading.

Throughput rose 27% (6.69 → 8.53 M msgs/s in this session, ahead in all five pairs). p50 dropped from 324 to 294 ns, and p99.99 and max stayed where step 1 left them.

### 3. Orders stored by value, no `shared_ptr` refcounting

Each level was a `std::list<std::shared_ptr<Order>>`, so every resting order cost two allocations (the `make_shared` block and the list node), atomic reference counting on every copy, and an extra pointer hop to reach the order from its node. Nothing outside the book ever held on to an order, so the shared ownership bought nothing. Levels now store `Order` by value in a `std::list<Order>`: one allocation per order, the order sits inside its list node, and no atomics.

Measured against step 2 (5 runs each, alternating), throughput rose 14% (8.12 → 9.29 M msgs/s, ahead in all five pairs). p90 fell from 546 to 478 ns and p99 from 1,505 to 1,402 ns. p99.9 and up stayed within run-to-run noise of step 2. The row above comes from a later 10-run session alongside step 4, where this build reached 8.75 M msgs/s.

### 4. SPSC head and tail on separate cache lines

`perf` showed `submit` and `poll` taking 23% of the producer thread's samples, almost all of it on the loads of the queue's `head_` and `tail_`. The two atomics sat on the same cache line, so each push by the producer and each pop by the engine took the line away from the other core. Each index now gets its own 64-byte line (`alignas(64)`).

This step was measured differently from the others: 10 runs of this build, then 10 runs of step 3, in the same session and without alternating. Step 3's row was re-measured this way to match. Throughput rose 4% and p50 and p90 fell 5%, but p99.99 rose from 11.2 to 13.5 µs. Two of this build's 10 runs spiked above 100 µs at p99.99, while none of step 3's did.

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
