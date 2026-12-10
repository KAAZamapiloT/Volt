#pragma once

#include <BenchmarkHarness.hpp>
#include <volt/DB/SlotMap.hpp>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <random>
#include <unordered_map>
#include <vector>

namespace volt::bench {

// 64-byte cache-line-sized engine object for 100k churn benchmarks
struct alignas(16) SlotBenchObject {
    float transform[4];
    float velocity[4];
    std::uint64_t id;
    std::uint64_t payload;
    std::uint32_t generation_tag;
    std::uint32_t flags;
    std::uint64_t reserved;
};
static_assert(sizeof(SlotBenchObject) == 64, "Expected 64-byte benchmark object");

constexpr std::size_t SLOTMAP_BUDGET = 100'000;
constexpr std::size_t SLOTMAP_CHUNK_SIZE = 1024; // matches SlotMap::LIMIT_X
// SlotMap(capacity) allocates `capacity` rows of LIMIT_X slots each.
constexpr std::size_t SLOTMAP_ROW_CAPACITY =
    (SLOTMAP_BUDGET + SLOTMAP_CHUNK_SIZE - 1) / SLOTMAP_CHUNK_SIZE + 2; // 100 rows = 102,400 slots

struct SlotMapPointerStabilityVerification {
    std::size_t target_objects = SLOTMAP_BUDGET;
    std::size_t created_objects = 0;
    std::size_t failed_creates = 0;
    std::size_t distinct_rows_observed = 0;
    std::size_t objects_ever_relocated = 0;
    std::size_t total_relocation_events = 0;
    std::size_t final_address_mismatches = 0;
};

inline SlotMapPointerStabilityVerification verify_slotmap_100k_pointer_stability() {
    constexpr std::size_t TARGET = SLOTMAP_BUDGET;

    volt::SlotMap<SlotBenchObject> map(SLOTMAP_ROW_CAPACITY);

    std::vector<volt::handle> handles;
    std::vector<const SlotBenchObject*> initial_addrs;
    std::vector<bool> ever_relocated;
    handles.reserve(TARGET);
    initial_addrs.reserve(TARGET);
    ever_relocated.reserve(TARGET);

    SlotMapPointerStabilityVerification report;
    report.target_objects = TARGET;

    auto audit_all_living_addresses = [&]() {
        for (std::size_t j = 0; j < handles.size(); ++j) {
            const SlotBenchObject* current_addr = std::addressof(map.get(handles[j]));
            if (current_addr != initial_addrs[j]) {
                ++report.total_relocation_events;
                if (!ever_relocated[j]) {
                    ever_relocated[j] = true;
                    ++report.objects_ever_relocated;
                }
            }
        }
    };

    std::size_t next_power_of_two = 1;

    for (std::size_t i = 0; i < TARGET; ++i) {
        SlotBenchObject obj{};
        obj.id = static_cast<std::uint64_t>(i + 1);
        obj.payload = static_cast<std::uint64_t>(i + 1) * 13ULL;
        obj.flags = 1u;

        const volt::handle h = map.create(obj);
        if (h.index == volt::INVALID || h.gen == volt::INVALID) {
            ++report.failed_creates;
            break;
        }

        const SlotBenchObject* addr = std::addressof(map.get(h));
        handles.push_back(h);
        initial_addrs.push_back(addr);
        ever_relocated.push_back(false);
        ++report.created_objects;

        // Audit immediately after potential power-of-two capacity growth boundaries
        // and periodically every 4096 insertions to catch intermediate reallocations.
        const std::size_t count = handles.size();
        if (count == next_power_of_two + 1) {
            audit_all_living_addresses();
            next_power_of_two <<= 1;
        } else if ((count & 4095u) == 0u) {
            audit_all_living_addresses();
        }
    }

    // Final exhaustive address check and contiguous row-jump detection
    if (!handles.empty()) {
        std::vector<const SlotBenchObject*> final_addrs;
        final_addrs.reserve(handles.size());

        for (std::size_t j = 0; j < handles.size(); ++j) {
            const SlotBenchObject* current_addr = std::addressof(map.get(handles[j]));
            final_addrs.push_back(current_addr);
            if (current_addr != initial_addrs[j]) {
                ++report.final_address_mismatches;
                if (!ever_relocated[j]) {
                    ever_relocated[j] = true;
                    ++report.objects_ever_relocated;
                }
            }
        }

        report.distinct_rows_observed = 1;
        for (std::size_t j = 1; j < final_addrs.size(); ++j) {
            if (final_addrs[j] != final_addrs[j - 1] + 1) {
                ++report.distinct_rows_observed;
            }
        }
    }

    return report;
}

inline void print_slotmap_pointer_stability_report(const SlotMapPointerStabilityVerification& r) {
    const bool created_all = (r.created_objects == r.target_objects) && (r.failed_creates == 0);
    const bool multi_row = (r.distinct_rows_observed > 1);
    const bool zero_relocations =
        (r.objects_ever_relocated == 0) && (r.final_address_mismatches == 0);
    const bool objective_passed = created_all && multi_row && zero_relocations;

    std::cout << "\n--- [SlotMap Objective 1: 100K Multi-Row Address Stability] ---\n"
              << "  Objects created         : " << r.created_objects << " / " << r.target_objects
              << " (" << (created_all ? "PASS" : "FAIL") << ")\n"
              << "  Distinct row chunks     : " << r.distinct_rows_observed
              << " (" << (multi_row ? "PASS - spanned multiple rows" : "FAIL - single contiguous row") << ")\n"
              << "  Objects ever relocated  : " << r.objects_ever_relocated
              << " | Final mismatches: " << r.final_address_mismatches
              << " | Total audit relocations: " << r.total_relocation_events
              << " (" << (zero_relocations ? "PASS - zero address changes" : "FAIL - addresses changed") << ")\n"
              << "  Objective 1 Verdict     : " << (objective_passed ? "PASS" : "FAIL") << "\n";
}

struct SlotMapBudgetVerification {
    std::size_t budget_limit = SLOTMAP_BUDGET;
    std::size_t row_capacity = SLOTMAP_ROW_CAPACITY;
    std::size_t peak_slots_allocated = 0;   // map.size() high-water mark
    std::size_t final_alive_count = 0;      // map.alive_count()
    std::size_t alive_indices_full = 0;     // occupancyMAP alive_indices() at 100% occupancy
    std::size_t alive_count_half = 0;       // map.alive_count() after 50% destroy
    std::size_t alive_indices_half = 0;     // occupancyMAP alive_indices() after 50% destroy
    std::size_t occupancy_mismatch = 0;     // alive_indices() entries failing expected live state
    std::size_t stale_probes = 0;
    std::size_t stale_leaks = 0;
    std::size_t live_mismatches = 0;
    std::size_t estimated_slot_bytes = 0;
    std::size_t estimated_occupancy_bytes = 0;
};

inline SlotMapBudgetVerification verify_slotmap_100k_budget_and_safety() {
    constexpr std::size_t BUDGET = SLOTMAP_BUDGET;
    constexpr std::size_t CHURN_PER_WAVE = 50'000;
    constexpr std::size_t WAVES = 4;

    volt::SlotMap<SlotBenchObject> map(SLOTMAP_ROW_CAPACITY);
    std::vector<volt::handle> live;
    std::vector<std::uint64_t> expected_ids;
    live.reserve(BUDGET);
    expected_ids.reserve(BUDGET);

    std::uint64_t next_logical_id = 1;

    // 1. Initial fill to 100,000 objects
    for (std::size_t i = 0; i < BUDGET; ++i) {
        SlotBenchObject obj{};
        obj.id = next_logical_id;
        obj.payload = next_logical_id * 17ULL;
        obj.flags = 1u;
        live.push_back(map.create(obj));
        expected_ids.push_back(next_logical_id);
        ++next_logical_id;
    }

    SlotMapBudgetVerification report;
    report.budget_limit = BUDGET;
    report.row_capacity = SLOTMAP_ROW_CAPACITY;

    // 2. Repeated 50% destroy + recreate churn waves within fixed 100k slot budget
    std::vector<volt::handle> stale_handles;
    stale_handles.reserve(CHURN_PER_WAVE);

    for (std::size_t wave = 0; wave < WAVES; ++wave) {
        stale_handles.clear();

        // Destroy alternating 50,000 objects
        for (std::size_t i = (wave & 1u); i < BUDGET; i += 2) {
            stale_handles.push_back(live[i]);
            map.destroy(live[i]);
        }

        // Recreate 50,000 new objects (must reuse freed slots, not exceed 100k slots)
        for (std::size_t i = (wave & 1u); i < BUDGET; i += 2) {
            SlotBenchObject obj{};
            obj.id = next_logical_id;
            obj.payload = next_logical_id * 17ULL;
            obj.flags = static_cast<std::uint32_t>(wave + 2);
            live[i] = map.create(obj);
            expected_ids[i] = next_logical_id;
            ++next_logical_id;
        }

        // Verify stale handles from before recreation are rejected
        for (const auto& stale : stale_handles) {
            ++report.stale_probes;
            if (map.try_get(stale).has_value()) {
                ++report.stale_leaks;
            }
        }

        // Verify all 100,000 live handles resolve to exact expected payloads
        for (std::size_t i = 0; i < BUDGET; ++i) {
            auto ref = map.try_get(live[i]);
            if (!ref.has_value() || ref->get().id != expected_ids[i]) {
                ++report.live_mismatches;
            }
        }
    }

    report.peak_slots_allocated = map.size();
    report.final_alive_count = map.alive_count();
    for (volt::usize idx : map.alive_indices()) {
        ++report.alive_indices_full;
        if (idx >= BUDGET) {
            ++report.occupancy_mismatch;
        }
    }

    // 3. Verify occupancyMAP at 50% occupancy (destroy all even indices)
    for (std::size_t i = 0; i < BUDGET; i += 2) {
        map.destroy(live[i]);
    }
    report.alive_count_half = map.alive_count();
    for (volt::usize idx : map.alive_indices()) {
        ++report.alive_indices_half;
        if ((idx & 1u) == 0u || idx >= BUDGET) {
            ++report.occupancy_mismatch;
        }
    }

    report.estimated_slot_bytes =
        report.peak_slots_allocated * (sizeof(SlotBenchObject) + sizeof(volt::u64));
    report.estimated_occupancy_bytes =
        SLOTMAP_ROW_CAPACITY * sizeof(volt::StaticBitMap<SLOTMAP_CHUNK_SIZE>);
    return report;
}

inline void print_slotmap_budget_report(const SlotMapBudgetVerification& r) {
    const bool budget_fixed =
        (r.peak_slots_allocated == r.budget_limit) &&
        (r.final_alive_count == r.budget_limit);
    const bool occupancy_ok =
        (r.alive_indices_full == r.budget_limit) &&
        (r.alive_count_half == r.budget_limit / 2) &&
        (r.alive_indices_half == r.budget_limit / 2) &&
        (r.occupancy_mismatch == 0);
    const bool stale_safe = (r.stale_leaks == 0);
    const bool live_ok = (r.live_mismatches == 0);

    std::cout << "\n--- [SlotMap 100K Fixed-Budget, Occupancy & Stale-Reference Verification] ---\n"
              << "  Object budget (live)    : " << r.budget_limit << " (" << r.row_capacity << " rows)\n"
              << "  High-water slots (size) : " << r.peak_slots_allocated
              << " (" << (budget_fixed ? "PASS - fixed slot budget maintained" : "FAIL - slot budget grew") << ")\n"
              << "  Final alive_count()     : " << r.final_alive_count
              << " | alive_indices(): " << r.alive_indices_full << "\n"
              << "  50% churn occupancy     : alive_count()=" << r.alive_count_half
              << " | alive_indices()=" << r.alive_indices_half
              << " | mismatches=" << r.occupancy_mismatch
              << " (" << (occupancy_ok ? "PASS - StaticBitMap occupancy accurate" : "FAIL") << ")\n"
              << "  Slot + gen data storage : "
              << std::fixed << std::setprecision(2)
              << (static_cast<double>(r.estimated_slot_bytes) / (1024.0 * 1024.0))
              << " MiB (" << (sizeof(SlotBenchObject) + sizeof(volt::u64)) << " B/slot)\n"
              << "  Occupancy bitmap store  : "
              << std::fixed << std::setprecision(2)
              << (static_cast<double>(r.estimated_occupancy_bytes) / 1024.0)
              << " KiB (" << sizeof(volt::StaticBitMap<SLOTMAP_CHUNK_SIZE>) << " B/row)\n"
              << "  Stale handle probes     : " << r.stale_probes
              << " | Stale leaks: " << r.stale_leaks
              << " (" << (stale_safe ? "PASS" : "FAIL") << ")\n"
              << "  Live handle mismatches  : " << r.live_mismatches
              << " (" << (live_ok ? "PASS" : "FAIL") << ")\n";
}

inline void run_slotmap_benchmarks() {
    constexpr std::size_t BUDGET = SLOTMAP_BUDGET;
    constexpr std::size_t ROW_CAPACITY = SLOTMAP_ROW_CAPACITY;
    constexpr std::size_t CHURN_PER_WAVE = 50'000;
    constexpr std::size_t WAVES = 4;

    // 100k creates + 4 * (50k destroys + 50k creates + 50k stale probes + 50k live reads)
    constexpr std::size_t CHURN_TOTAL_OPS =
        BUDGET + WAVES * (CHURN_PER_WAVE * 4);

    try {

    // ------------------------------------------------------------------------
    // Scenario 1: 100,000 Objects Dynamic Churn + Stale-Reference Checks
    // ------------------------------------------------------------------------

    // 1a. Baseline: std::unordered_map<uint64_t, SlotBenchObject> with monotonic IDs
    BenchmarkSuite::instance().measure(
        "SlotMap (100K Churn)",
        "std::unordered_map monotonic IDs (baseline)",
        "100k inserts + 4 waves of 50k erase/insert/stale-lookup/live-lookup; heap node allocs",
        CHURN_TOTAL_OPS,
        sizeof(SlotBenchObject),
        [&]() -> std::uint64_t {
            std::unordered_map<std::uint64_t, SlotBenchObject> map;
            map.reserve(BUDGET);

            std::vector<std::uint64_t> live(BUDGET);
            std::vector<std::uint64_t> stale;
            stale.reserve(CHURN_PER_WAVE);

            std::uint64_t next_id = 1;
            std::uint64_t checksum = 0;

            for (std::size_t i = 0; i < BUDGET; ++i) {
                const std::uint64_t id = next_id++;
                SlotBenchObject obj{};
                obj.id = id;
                obj.payload = id * 3ULL;
                map.emplace(id, obj);
                live[i] = id;
            }

            for (std::size_t wave = 0; wave < WAVES; ++wave) {
                stale.clear();

                for (std::size_t i = (wave & 1u); i < BUDGET; i += 2) {
                    stale.push_back(live[i]);
                    map.erase(live[i]);
                }

                for (std::size_t i = (wave & 1u); i < BUDGET; i += 2) {
                    const std::uint64_t id = next_id++;
                    SlotBenchObject obj{};
                    obj.id = id;
                    obj.payload = id * 3ULL;
                    map.emplace(id, obj);
                    live[i] = id;
                }

                for (const std::uint64_t old_id : stale) {
                    auto it = map.find(old_id);
                    if (it != map.end()) {
                        checksum += it->second.payload;
                    }
                }

                for (std::size_t i = (wave & 1u); i < BUDGET; i += 2) {
                    auto it = map.find(live[i]);
                    if (it != map.end()) {
                        it->second.transform[0] += 1.0f;
                        checksum += it->second.payload;
                    }
                }
            }

            return checksum;
        },
        2,
        5
    );

    // 1b. Contender: volt::SlotMap<SlotBenchObject> (reusing freed slots + generation checks)
    BenchmarkSuite::instance().measure(
        "SlotMap (100K Churn)",
        "volt::SlotMap<SlotBenchObject> (fixed budget)",
        "100k creates + 4 waves of 50k destroy/reuse/stale-probe/live-lookup; size() capped at 100k",
        CHURN_TOTAL_OPS,
        sizeof(SlotBenchObject),
        [&]() -> std::uint64_t {
            volt::SlotMap<SlotBenchObject> map(ROW_CAPACITY);

            std::vector<volt::handle> live(BUDGET);
            std::vector<volt::handle> stale;
            stale.reserve(CHURN_PER_WAVE);

            std::uint64_t next_id = 1;
            std::uint64_t checksum = 0;

            for (std::size_t i = 0; i < BUDGET; ++i) {
                const std::uint64_t id = next_id++;
                SlotBenchObject obj{};
                obj.id = id;
                obj.payload = id * 3ULL;
                live[i] = map.create(obj);
            }

            for (std::size_t wave = 0; wave < WAVES; ++wave) {
                stale.clear();

                for (std::size_t i = (wave & 1u); i < BUDGET; i += 2) {
                    stale.push_back(live[i]);
                    map.destroy(live[i]);
                }

                for (std::size_t i = (wave & 1u); i < BUDGET; i += 2) {
                    const std::uint64_t id = next_id++;
                    SlotBenchObject obj{};
                    obj.id = id;
                    obj.payload = id * 3ULL;
                    live[i] = map.create(obj);
                }

                for (const auto& old_h : stale) {
                    auto hit = map.try_get(old_h);
                    if (hit.has_value()) {
                        checksum += hit->get().payload;
                    }
                }

                for (std::size_t i = (wave & 1u); i < BUDGET; i += 2) {
                    auto hit = map.try_get(live[i]);
                    if (hit.has_value()) {
                        hit->get().transform[0] += 1.0f;
                        checksum += hit->get().payload;
                    }
                }
            }

            return checksum;
        },
        2,
        5
    );

    // ------------------------------------------------------------------------
    // Scenario 2: Random Handle Lookup Throughput over 100,000 Objects Post-Churn
    // ------------------------------------------------------------------------
    constexpr std::size_t LOOKUP_OPS = 1'000'000;

    std::vector<std::size_t> probe_order(LOOKUP_OPS);
    {
        std::mt19937_64 rng(0x100'000ULL);
        std::uniform_int_distribution<std::size_t> dist(0, BUDGET - 1);
        for (std::size_t& idx : probe_order) {
            idx = dist(rng);
        }
    }

    // 2a. Baseline: std::unordered_map lookup after 50% churn
    {
        std::unordered_map<std::uint64_t, SlotBenchObject> map;
        map.reserve(BUDGET);
        std::vector<std::uint64_t> ids(BUDGET);
        std::uint64_t next_id = 1;

        for (std::size_t i = 0; i < BUDGET; ++i) {
            ids[i] = next_id++;
            SlotBenchObject obj{};
            obj.id = ids[i];
            obj.payload = ids[i] * 7ULL;
            map.emplace(ids[i], obj);
        }
        for (std::size_t i = 0; i < BUDGET; i += 2) {
            map.erase(ids[i]);
            ids[i] = next_id++;
            SlotBenchObject obj{};
            obj.id = ids[i];
            obj.payload = ids[i] * 7ULL;
            map.emplace(ids[i], obj);
        }

        BenchmarkSuite::instance().measure(
            "SlotMap (100K Lookup)",
            "std::unordered_map random lookup (baseline)",
            "1M random lookups over 100k live objects after 50% churn",
            LOOKUP_OPS,
            sizeof(SlotBenchObject),
            [&]() -> std::uint64_t {
                std::uint64_t checksum = 0;
                for (std::size_t idx : probe_order) {
                    auto it = map.find(ids[idx]);
                    if (it != map.end()) {
                        checksum += it->second.payload;
                    }
                }
                return checksum;
            },
            2,
            7
        );
    }

    // 2b. Contender A: volt::SlotMap::try_get (safe generational lookup)
    // 2c. Contender B: volt::SlotMap::get (unchecked direct 2D lookup)
    {
        volt::SlotMap<SlotBenchObject> map(ROW_CAPACITY);
        std::vector<volt::handle> handles(BUDGET);
        std::uint64_t next_id = 1;

        for (std::size_t i = 0; i < BUDGET; ++i) {
            const std::uint64_t id = next_id++;
            SlotBenchObject obj{};
            obj.id = id;
            obj.payload = id * 7ULL;
            handles[i] = map.create(obj);
        }
        for (std::size_t i = 0; i < BUDGET; i += 2) {
            map.destroy(handles[i]);
            const std::uint64_t id = next_id++;
            SlotBenchObject obj{};
            obj.id = id;
            obj.payload = id * 7ULL;
            handles[i] = map.create(obj);
        }

        BenchmarkSuite::instance().measure(
            "SlotMap (100K Lookup)",
            "volt::SlotMap::try_get (checked)",
            "1M random generational try_get lookups over 100k live objects post-churn",
            LOOKUP_OPS,
            sizeof(SlotBenchObject),
            [&]() -> std::uint64_t {
                std::uint64_t checksum = 0;
                for (std::size_t idx : probe_order) {
                    auto ref = map.try_get(handles[idx]);
                    if (ref.has_value()) {
                        checksum += ref->get().payload;
                    }
                }
                return checksum;
            },
            2,
            7
        );

        BenchmarkSuite::instance().measure(
            "SlotMap (100K Lookup)",
            "volt::SlotMap::get (direct indexed)",
            "1M random direct 2D array lookups over 100k live objects post-churn",
            LOOKUP_OPS,
            sizeof(SlotBenchObject),
            [&]() -> std::uint64_t {
                std::uint64_t checksum = 0;
                for (std::size_t idx : probe_order) {
                    checksum += map.get(handles[idx]).payload;
                }
                return checksum;
            },
            2,
            7
        );
    }

    // ------------------------------------------------------------------------
    // Scenario 3: Objective 1 - 100,000 Pointer-Stable Multi-Row Creations
    // ------------------------------------------------------------------------
    {
        // 3a. Baseline: std::deque<SlotBenchObject> (multi-chunk pointer stability)
        BenchmarkSuite::instance().measure(
            "SlotMap (100K Stable Create)",
            "std::deque<SlotBenchObject> (baseline)",
            "Push 100k objects across deque chunks; check initial vs final element addresses",
            BUDGET,
            sizeof(SlotBenchObject),
            [&]() -> std::uint64_t {
                std::deque<SlotBenchObject> dq;
                std::vector<const SlotBenchObject*> addrs;
                addrs.reserve(BUDGET);

                for (std::size_t i = 0; i < BUDGET; ++i) {
                    SlotBenchObject obj{};
                    obj.id = static_cast<std::uint64_t>(i + 1);
                    obj.payload = static_cast<std::uint64_t>(i + 1) * 13ULL;
                    dq.push_back(obj);
                    addrs.push_back(std::addressof(dq.back()));
                }

                std::uint64_t checksum = 0;
                for (std::size_t i = 0; i < BUDGET; ++i) {
                    checksum += addrs[i]->payload;
                }
                return checksum;
            },
            2,
            5
        );

        // 3b. Contender: volt::SlotMap<SlotBenchObject> creating 100k objects
        BenchmarkSuite::instance().measure(
            "SlotMap (100K Stable Create)",
            "volt::SlotMap<SlotBenchObject> create 100k",
            "Create 100k objects across rows; record handles & touch payloads",
            BUDGET,
            sizeof(SlotBenchObject),
            [&]() -> std::uint64_t {
                volt::SlotMap<SlotBenchObject> map(ROW_CAPACITY);
                std::vector<volt::handle> handles;
                handles.reserve(BUDGET);

                for (std::size_t i = 0; i < BUDGET; ++i) {
                    SlotBenchObject obj{};
                    obj.id = static_cast<std::uint64_t>(i + 1);
                    obj.payload = static_cast<std::uint64_t>(i + 1) * 13ULL;
                    handles.push_back(map.create(obj));
                }

                std::uint64_t checksum = 0;
                for (std::size_t i = 0; i < BUDGET; ++i) {
                    if (handles[i].index != volt::INVALID) {
                        checksum += map.get(handles[i]).payload;
                    }
                }
                return checksum;
            },
            2,
            5
        );
    }

    // ------------------------------------------------------------------------
    // Scenario 4: Occupancy Scan (alive_indices()) After 50% Fragmented Churn
    // ------------------------------------------------------------------------
    {
        constexpr std::size_t SCAN_PASSES = 20;
        constexpr std::size_t LIVE_AFTER_CHURN = BUDGET / 2;
        constexpr std::size_t SCAN_TOTAL_OPS = LIVE_AFTER_CHURN * SCAN_PASSES;

        // 4a. Baseline: std::unordered_map full scan after erasing 50%
        {
            std::unordered_map<std::uint64_t, SlotBenchObject> map;
            map.reserve(BUDGET);
            for (std::size_t i = 0; i < BUDGET; ++i) {
                SlotBenchObject obj{};
                obj.id = static_cast<std::uint64_t>(i + 1);
                obj.payload = static_cast<std::uint64_t>(i + 1) * 5ULL;
                map.emplace(obj.id, obj);
            }
            for (std::size_t i = 0; i < BUDGET; i += 2) {
                map.erase(static_cast<std::uint64_t>(i + 1));
            }

            BenchmarkSuite::instance().measure(
                "SlotMap (Occupancy Scan)",
                "std::unordered_map scan 50% (baseline)",
                "20 full iterations over 50k surviving items post-50% erase",
                SCAN_TOTAL_OPS,
                sizeof(SlotBenchObject),
                [&]() -> std::uint64_t {
                    std::uint64_t checksum = 0;
                    for (std::size_t pass = 0; pass < SCAN_PASSES; ++pass) {
                        for (const auto& kv : map) {
                            checksum += kv.second.payload;
                        }
                    }
                    return checksum;
                },
                2,
                5
            );
        }

        // 4b. Contender: volt::SlotMap::alive_indices() backed by StaticBitMap occupancyMAP
        {
            volt::SlotMap<SlotBenchObject> map(ROW_CAPACITY);
            std::vector<volt::handle> handles(BUDGET);
            for (std::size_t i = 0; i < BUDGET; ++i) {
                SlotBenchObject obj{};
                obj.id = static_cast<std::uint64_t>(i + 1);
                obj.payload = static_cast<std::uint64_t>(i + 1) * 5ULL;
                handles[i] = map.create(obj);
            }
            for (std::size_t i = 0; i < BUDGET; i += 2) {
                map.destroy(handles[i]);
            }

            BenchmarkSuite::instance().measure(
                "SlotMap (Occupancy Scan)",
                "volt::SlotMap::alive_indices() scan",
                "20 passes scanning StaticBitMap occupancyMAP (50k live / 100k slots)",
                SCAN_TOTAL_OPS,
                sizeof(SlotBenchObject),
                [&]() -> std::uint64_t {
                    std::uint64_t checksum = 0;
                    for (std::size_t pass = 0; pass < SCAN_PASSES; ++pass) {
                        for (volt::usize idx : map.alive_indices()) {
                            checksum += map.get(volt::handle{idx, 0}).payload;
                        }
                    }
                    return checksum;
                },
                2,
                5
            );
        }
    }

    // Print explicit fixed-budget, stale-reference, and pointer-stability verification
    const auto verification = verify_slotmap_100k_budget_and_safety();
    print_slotmap_budget_report(verification);

    const auto stability = verify_slotmap_100k_pointer_stability();
    print_slotmap_pointer_stability_report(stability);
    } catch (const std::exception& e) {
        std::cerr << "\n[ERROR] SlotMap benchmark aborted with exception: " << e.what() << "\n";
    }
}

} // namespace volt::bench

#ifdef VOLT_SLOTMAP_BENCH_MAIN

int main() {
    volt::bench::run_slotmap_benchmarks();
    volt::bench::BenchmarkSuite::instance().print_table();
    return 0;
}

#endif
