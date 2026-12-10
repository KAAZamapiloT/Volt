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

## Test 2 — Objective 1: Multi-Row Address Stability (Pending Optimization)

### Measurable Objective
> **Create 100,000 objects across multiple rows without changing the address of any previously created living object.**

### Pass Criteria (in `SlotMapBench.hpp`)
- **Created count:** `100,000 / 100,000` (no `{INVALID, INVALID}` failure)
- **Multi-row span:** `distinct_rows_observed > 1` (contiguous address runs confirm objects span multiple row allocations)
- **Zero relocations:** `0` living objects ever change address (`&map.get(h)` invariant across growth checkpoints and final verification)
- **Benchmark contender:** `volt::SlotMap<SlotBenchObject>` vs `std::deque<SlotBenchObject>` baseline (`SlotMap (100K Stable Create)`)

### Results
*(Run `volt_benchmarks --db --no-json` after updating `SlotMap.hpp` and record numbers here.)*
