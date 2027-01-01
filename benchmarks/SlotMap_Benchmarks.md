# Volt SlotMap Benchmarks & Experiment Log

Tracking performance, memory-budget behavior, and handle/pointer-stability objectives for [SlotMap.hpp](../include/volt/DB/SlotMap.hpp).

- **Unit Test Suite:** [slotmap_gtest.hpp](../tests/slotmap_gtest.hpp) (`12 / 12` passing in `4 ms` at baseline)
- **Benchmark Harness:** [SlotMapBench.hpp](DB/SlotMapBench.hpp) via [main.cpp](main.cpp) (`--db --no-json`)
- **Compiler / Flags:** `g++ (GCC) 15.2.0`, `-std=c++23 -O2`

---

## Test 1 — Baseline (Initial `SlotMap.hpp` Implementation)

### Implementation Snapshot
- `LIMIT_X = 1ULL << 30`, `LIMIT_Y = capacity`
- Storage: `std::vector<std::vector<ITEM>> K_V_STORE` and `std::vector<std::vector<u64>> genrations` (grown via `emplace_back` without row reservation)
- Liveness tracking: `std::unordered_set<usize> aliveIDs`
- Free-slot queue: `DynamicRingBuffer<usize> freeIDs`
- Construction used in Test 1: `volt::SlotMap<SlotBenchObject> map(1)` (all 100,000 slots reside in row `0`)

### Verification Output
```text
--- [SlotMap 100K Fixed-Budget & Stale-Reference Verification] ---
  Object budget (live)    : 100000
  High-water slots (size) : 100000 (PASS - fixed slot budget maintained)
  Final alive_count()     : 100000
  Slot + gen data storage : 6.87 MiB (72 B/slot)
  Stale handle probes     : 200000 | Stale leaks: 0 (PASS)
  Live handle mismatches  : 0 (PASS)
```

### Benchmark Results
| Category | Benchmark | Ops | p50 (ns/op) | p99 (ns/op) | Throughput | Bandwidth | Speedup |
|---|---|---:|---:|---:|---:|---:|---:|
| SlotMap (100K Churn) | `std::unordered_map` monotonic IDs (baseline) | 900,000 | 26.78 | 28.53 | 37.34 Mops/s | 2.23 GiB/s | 1.00x |
| SlotMap (100K Churn) | `volt::SlotMap<SlotBenchObject>` (fixed budget) | 900,000 | 26.19 | 26.40 | 38.19 Mops/s | 2.28 GiB/s | 1.02x |
| SlotMap (100K Lookup) | `std::unordered_map` random lookup (baseline) | 1,000,000 | 14.26 | 15.85 | 70.13 Mops/s | 4.18 GiB/s | 1.00x |
| SlotMap (100K Lookup) | `volt::SlotMap::try_get` (checked) | 1,000,000 | 14.07 | 17.28 | 71.08 Mops/s | 4.24 GiB/s | 1.01x |
| SlotMap (100K Lookup) | `volt::SlotMap::get` (direct indexed) | 1,000,000 | 4.12 | 4.24 | 242.48 Mops/s | 14.45 GiB/s | 3.46x |

### Baseline Observations
1. **Hash-set tax on `try_get` and churn:** `SlotMap::get` reaches **4.12 ns/op (3.46x)** via direct indexing, whereas `SlotMap::try_get` (**14.07 ns/op**) and churn (**26.19 ns/op**) are slowed down by `std::unordered_set<usize> aliveIDs` lookups and node allocations.
2. **No multi-row spread & unstable object addresses:** With `LIMIT_X = 1ULL << 30`, 100,000 objects all live in row `0`, and `K_V_STORE[0].emplace_back(...)` reallocates repeatedly during growth, moving previously created living objects in memory.

---

## Test 2 — Objective 1: Multi-Row Address Stability & Item-Budget Contract (PASS)

### Measurable Objective
> **Create 100,000 objects across multiple rows without changing the address of any previously created living object.**

### Implementation Snapshot
- **Date / Flags:** `2027-01-01`, `g++ (GCC) 15.2.0`, `-std=c++23 -O2 -DNDEBUG -Wall -Wextra` (`--db --no-json`)
- **Unit Test Suite:** `tests/basic.cpp` (`slotmap_gtest.hpp` + `ecs_gtest.hpp`) — **`27 / 27` passing in `17 ms`** (includes `BudgetEnforcedAndZeroCapacity`)
- **Layout:** `LIMIT_X = 1ULL << 10` (1024 slots/row), `SlotMap(max_items)` derives `LIMIT_Y = ceil(max_items / LIMIT_X)` (`98` rows for `100,000` items), inner rows reserved to `LIMIT_X` before push
- **Liveness tracking:** `std::vector<StaticBitMap<LIMIT_X>> occupancyMAP` (`128 B/row`, replacing `std::unordered_set<usize> aliveIDs`)
- **Free-slot queue:** `DynamicRingBuffer<usize> freeIDs`
- **Budget check:** `counterU >= max_capacity_` (exact item budget; `SlotMap(0)` safe)

### Pass Criteria (in `SlotMapBench.hpp`)
- **Created count:** `100,000 / 100,000` (no `{INVALID, INVALID}` failure) — **PASS**
- **Multi-row span:** `distinct_rows_observed > 1` — **PASS (`98` rows)**
- **Zero relocations:** `0` living objects ever change address (`&map.get(h)` invariant across growth checkpoints and final verification) — **PASS (`0` relocations, `0` mismatches)**
- **Benchmark contender:** `volt::SlotMap<SlotBenchObject>` vs `std::deque<SlotBenchObject>` baseline (`SlotMap (100K Stable Create)`)

### Verification Output
```text
--- [SlotMap 100K Fixed-Budget, Occupancy & Stale-Reference Verification] ---
  Object budget (live)    : 100000 (98 rows)
  High-water slots (size) : 100000 (PASS - fixed slot budget maintained)
  Final alive_count()     : 100000 | alive_indices(): 100000
  50% churn occupancy     : alive_count()=50000 | alive_indices()=50000 | mismatches=0 (PASS - StaticBitMap occupancy accurate)
  Slot + gen data storage : 6.87 MiB (72 B/slot)
  Occupancy bitmap store  : 12.25 KiB (128 B/row)
  Stale handle probes     : 200000 | Stale leaks: 0 (PASS)
  Live handle mismatches  : 0 (PASS)

--- [SlotMap Objective 1: 100K Multi-Row Address Stability] ---
  Objects created         : 100000 / 100000 (PASS)
  Distinct row chunks     : 98 (PASS - spanned multiple rows)
  Objects ever relocated  : 0 | Final mismatches: 0 | Total audit relocations: 0 (PASS - zero address changes)
  Objective 1 Verdict     : PASS
```

### Benchmark Results
| Category | Benchmark | Ops | p50 (ns/op) | p99 (ns/op) | Throughput | Bandwidth | Speedup |
|---|---|---:|---:|---:|---:|---:|---:|
| SlotMap (100K Churn) | `std::unordered_map` monotonic IDs (baseline) | 900,000 | 79.51 | 102.63 | 12.58 Mops/s | 0.75 GiB/s | 1.00x |
| SlotMap (100K Churn) | `volt::SlotMap<SlotBenchObject>` (fixed budget) | 900,000 | 22.93 | 24.09 | 43.61 Mops/s | 2.60 GiB/s | 3.47x |
| SlotMap (100K Lookup) | `std::unordered_map` random lookup (baseline) | 1,000,000 | 51.74 | 70.60 | 19.33 Mops/s | 1.15 GiB/s | 1.00x |
| SlotMap (100K Lookup) | `volt::SlotMap::try_get` (checked) | 1,000,000 | 19.05 | 39.54 | 52.49 Mops/s | 3.13 GiB/s | 2.72x |
| SlotMap (100K Lookup) | `volt::SlotMap::get` (direct indexed) | 1,000,000 | 10.57 | 16.68 | 94.60 Mops/s | 5.64 GiB/s | 4.89x |
| SlotMap (100K Stable Create) | `std::deque<SlotBenchObject>` (baseline) | 100,000 | 93.23 | 99.68 | 10.73 Mops/s | 0.64 GiB/s | 1.00x |
| SlotMap (100K Stable Create) | `volt::SlotMap<SlotBenchObject>` create 100k | 100,000 | 107.51 | 113.45 | 9.30 Mops/s | 0.55 GiB/s | 0.87x |
| SlotMap (Occupancy Scan) | `std::unordered_map` scan 50% (baseline) | 1,000,000 | 47.69 | 92.59 | 20.97 Mops/s | 1.25 GiB/s | 1.00x |
| SlotMap (Occupancy Scan) | `volt::SlotMap::alive_indices()` scan | 1,000,000 | 6.26 | 6.44 | 159.77 Mops/s | 9.52 GiB/s | 7.62x |

### Observations & What This Does Not Say
1. **Within-run speedups vs `std::unordered_map`:** Churn **3.47x**, checked `try_get` **2.72x**, direct `get` **4.89x**, and 50%-occupancy scan **7.62x**. Note that `std::unordered_map` ran significantly slower in this run (`51.74 ns` lookup) than in Test 1 (`14.26 ns`), so compare ratios **within the same run** rather than raw ns across Test 1 and Test 2.
2. **Create overhead vs `std::deque`:** `SlotMap::create` is **0.87x** (`107.51 ns` vs `93.23 ns`) because it also maintains `genrations`, `occupancyMAP`, and returns a generational `handle`.
3. **Known open items:** `SlotMap::create()` still has the `freeIDs` drain fallthrough if every remaining free slot has `genrations == INVALID`, `destroy()` does not invoke `~ITEM()`, and `StaticBitMap::indices()` still scans bit-by-bit (not `std::countr_zero`).
