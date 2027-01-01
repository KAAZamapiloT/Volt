#pragma once

#if __has_include(<gtest/gtest.h>)
#include <gtest/gtest.h>
#else
#include <memory>
#include "gtest_shim.hpp"
#endif

#include <volt/DB/SlotMap.hpp>

#include <cstdint>
#include <random>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace volt::tests::slotmap_detail {

struct Payload {
    int id = 0;
    double weight = 0.0;
    std::string label;

    Payload() = default;
    Payload(int i, double w, std::string lbl = "")
        : id(i), weight(w), label(std::move(lbl)) {}

    bool operator==(const Payload& other) const = default;
};

struct TrackedItem {
    static inline int constructions = 0;
    static inline int destructions = 0;
    static inline int live_instances = 0;

    int value = 0;

    explicit TrackedItem(int v = 0) : value(v) {
        ++constructions;
        ++live_instances;
    }

    TrackedItem(const TrackedItem& other) : value(other.value) {
        ++constructions;
        ++live_instances;
    }

    TrackedItem(TrackedItem&& other) noexcept : value(other.value) {
        other.value = -1;
        ++constructions;
        ++live_instances;
    }

    TrackedItem& operator=(const TrackedItem& other) = default;
    TrackedItem& operator=(TrackedItem&& other) noexcept = default;

    ~TrackedItem() {
        ++destructions;
        --live_instances;
    }

    static void reset_counters() {
        constructions = 0;
        destructions = 0;
        live_instances = 0;
    }
};

} // namespace volt::tests::slotmap_detail

// ============================================================================
// 1. Initial Empty State & Invalid Handle Queries
// ============================================================================

TEST(VoltSlotMapTest, InitialEmptyState) {
    volt::SlotMap<int> map(2048);

    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(0));
    EXPECT_EQ(map.size(), static_cast<volt::usize>(0));

    const volt::handle zero_handle{0, 1};
    EXPECT_FALSE(map.try_get(zero_handle).has_value());
    EXPECT_FALSE(map.try_get_copy(zero_handle).has_value());
    EXPECT_FALSE(map.destroy(zero_handle));

    const volt::handle invalid_handle{volt::INVALID, volt::INVALID};
    EXPECT_FALSE(map.try_get(invalid_handle).has_value());
    EXPECT_FALSE(map.try_get_copy(invalid_handle).has_value());
    EXPECT_FALSE(map.destroy(invalid_handle));
}

// ============================================================================
// 2. Create, Lookup, Copy, and In-Place Mutation
// ============================================================================

TEST(VoltSlotMapTest, CreateLookupAndMutate) {
    using volt::tests::slotmap_detail::Payload;
    volt::SlotMap<Payload> map(2048);

    const volt::handle h0 = map.create(10, 1.5, "alpha");
    const volt::handle h1 = map.create(20, 2.5, "beta");
    const volt::handle h2 = map.create(30, 3.5, "gamma");

    EXPECT_EQ(h0.index, static_cast<volt::usize>(0));
    EXPECT_EQ(h1.index, static_cast<volt::usize>(1));
    EXPECT_EQ(h2.index, static_cast<volt::usize>(2));

    EXPECT_EQ(h0.gen, static_cast<volt::usize>(1));
    EXPECT_EQ(h1.gen, static_cast<volt::usize>(1));
    EXPECT_EQ(h2.gen, static_cast<volt::usize>(1));

    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(3));
    EXPECT_EQ(map.size(), static_cast<volt::usize>(3));

    // Reference lookup & mutation
    auto ref_opt = map.try_get(h1);
    ASSERT_TRUE(ref_opt.has_value());
    EXPECT_EQ(ref_opt->get().id, 20);
    EXPECT_EQ(ref_opt->get().label, std::string("beta"));

    ref_opt->get().id = 200;
    EXPECT_EQ(map.get(h1).id, 200);

    // Copy lookup does not alias stored item
    auto copy_opt = map.try_get_copy(h0);
    ASSERT_TRUE(copy_opt.has_value());
    EXPECT_EQ(copy_opt->id, 10);
    copy_opt->id = 9999;
    EXPECT_EQ(map.get(h0).id, 10);

    // Direct get_copy (takes raw index in current API)
    EXPECT_EQ(map.get_copy(h2.index).id, 30);

    // Out-of-range index returns nullopt
    EXPECT_FALSE(map.try_get(volt::handle{999, 1}).has_value());
    EXPECT_FALSE(map.try_get_copy(volt::handle{999, 1}).has_value());
}

// ============================================================================
// 3. Destruction & Counts
// ============================================================================

TEST(VoltSlotMapTest, DestroyAndCounts) {
    volt::SlotMap<int> map(2048);

    const volt::handle h0 = map.create(100);
    const volt::handle h1 = map.create(200);
    const volt::handle h2 = map.create(300);

    EXPECT_TRUE(map.destroy(h1));
    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(2));
    EXPECT_EQ(map.size(), static_cast<volt::usize>(3));

    EXPECT_FALSE(map.try_get(h1).has_value());
    EXPECT_FALSE(map.try_get_copy(h1).has_value());

    ASSERT_TRUE(map.try_get(h0).has_value());
    ASSERT_TRUE(map.try_get(h2).has_value());
    EXPECT_EQ(map.try_get(h0)->get(), 100);
    EXPECT_EQ(map.try_get(h2)->get(), 300);

    EXPECT_TRUE(map.destroy(h0));
    EXPECT_TRUE(map.destroy(h2));
    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(0));
    EXPECT_EQ(map.size(), static_cast<volt::usize>(3));
}

// ============================================================================
// 4. Double Destroy & Never-Created Handle Safety
// ============================================================================

TEST(VoltSlotMapTest, DoubleDestroyDoesNotDuplicateFreeSlot) {
    volt::SlotMap<int> map(2048);

    const volt::handle h0 = map.create(11);
    const volt::handle h1 = map.create(22);

    EXPECT_TRUE(map.destroy(h0));
    EXPECT_FALSE(map.destroy(h0)); // double destroy must fail
    EXPECT_FALSE(map.destroy(volt::handle{42, 1}));
    EXPECT_FALSE(map.destroy(volt::handle{volt::INVALID, volt::INVALID}));

    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(1));

    // If double-destroy had pushed h0.index twice, these two creates would collide on slot 0.
    const volt::handle n0 = map.create(33);
    const volt::handle n1 = map.create(44);

    EXPECT_EQ(n0.index, h0.index);
    EXPECT_NE(n1.index, n0.index);
    EXPECT_NE(n1.index, h1.index);
    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(3));
}

// ============================================================================
// 5. Slot Reuse Order (FIFO) & Generation Increment
// ============================================================================

TEST(VoltSlotMapTest, SlotReuseOrderAndGenerationIncrement) {
    volt::SlotMap<int> map(2048);

    const volt::handle h0 = map.create(1);
    const volt::handle h1 = map.create(2);
    const volt::handle h2 = map.create(3);

    EXPECT_TRUE(map.destroy(h0));
    EXPECT_TRUE(map.destroy(h2));
    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(1));

    // DynamicRingBuffer freeIDs pops from front (FIFO)
    const volt::handle r0 = map.create(10);
    const volt::handle r1 = map.create(30);

    EXPECT_EQ(r0.index, h0.index);
    EXPECT_EQ(r0.gen, h0.gen + 1);
    EXPECT_EQ(r1.index, h2.index);
    EXPECT_EQ(r1.gen, h2.gen + 1);

    // High-water mark must not have grown during reuse
    EXPECT_EQ(map.size(), static_cast<volt::usize>(3));

    // Next create must allocate fresh slot 3
    const volt::handle r2 = map.create(40);
    EXPECT_EQ(r2.index, static_cast<volt::usize>(3));
    EXPECT_EQ(r2.gen, static_cast<volt::usize>(1));
    EXPECT_EQ(map.size(), static_cast<volt::usize>(4));
    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(4));
    EXPECT_EQ(map.get(h1), 2);
}

// ============================================================================
// 6. Generational Safety: Stale Handle After Reuse Cannot Reach New Object
// ============================================================================

TEST(VoltSlotMapTest, StaleHandleRejectedAfterReuse) {
    volt::SlotMap<int> map(2048);

    const volt::handle old_handle = map.create(111);
    EXPECT_TRUE(map.destroy(old_handle));

    const volt::handle new_handle = map.create(222);
    EXPECT_EQ(new_handle.index, old_handle.index);
    EXPECT_EQ(new_handle.gen, old_handle.gen + 1);

    // Old handle must NOT access new object
    EXPECT_FALSE(map.try_get(old_handle).has_value());
    EXPECT_FALSE(map.try_get_copy(old_handle).has_value());

    // Old handle must NOT destroy new object
    EXPECT_FALSE(map.destroy(old_handle));
    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(1));

    // New handle remains live and intact
    auto live = map.try_get(new_handle);
    ASSERT_TRUE(live.has_value());
    EXPECT_EQ(live->get(), 222);
}

TEST(VoltSlotMapTest, WrongGenerationOnLiveSlotRejected) {
    volt::SlotMap<int> map(2048);

    const volt::handle live = map.create(42);
    const volt::handle wrong_gen_zero{live.index, 0};
    const volt::handle wrong_gen_future{live.index, live.gen + 1};
    const volt::handle wrong_gen_invalid{live.index, volt::INVALID};

    EXPECT_FALSE(map.try_get(wrong_gen_zero).has_value());
    EXPECT_FALSE(map.try_get_copy(wrong_gen_zero).has_value());
    EXPECT_FALSE(map.destroy(wrong_gen_zero));

    EXPECT_FALSE(map.try_get(wrong_gen_future).has_value());
    EXPECT_FALSE(map.try_get_copy(wrong_gen_future).has_value());
    EXPECT_FALSE(map.destroy(wrong_gen_future));

    EXPECT_FALSE(map.try_get(wrong_gen_invalid).has_value());
    EXPECT_FALSE(map.destroy(wrong_gen_invalid));

    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(1));
    ASSERT_TRUE(map.try_get(live).has_value());
    EXPECT_EQ(map.try_get(live)->get(), 42);
}

TEST(VoltSlotMapTest, RepeatedSingleSlotChurnRejectsAllPriorGenerations) {
    volt::SlotMap<int> map(1024);
    std::vector<volt::handle> stale_handles;

    volt::handle current = map.create(0);
    for (int step = 1; step <= 50; ++step) {
        stale_handles.push_back(current);
        EXPECT_TRUE(map.destroy(current));

        current = map.create(step);
        EXPECT_EQ(current.index, static_cast<volt::usize>(0));
        EXPECT_EQ(current.gen, static_cast<volt::usize>(step + 1));
    }

    EXPECT_EQ(map.size(), static_cast<volt::usize>(1));
    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(1));

    for (const auto& stale : stale_handles) {
        EXPECT_FALSE(map.try_get(stale).has_value());
        EXPECT_FALSE(map.try_get_copy(stale).has_value());
        EXPECT_FALSE(map.destroy(stale));
    }

    ASSERT_TRUE(map.try_get(current).has_value());
    EXPECT_EQ(map.try_get(current)->get(), 50);
}

// ============================================================================
// 7. Free-List Ring Buffer Growth & Full Reuse
// ============================================================================

TEST(VoltSlotMapTest, FreeRingBufferGrowthAndReuse) {
    volt::SlotMap<int> map(2048);
    constexpr int COUNT = 64; // exceeds DynamicRingBuffer default capacity of 8

    std::vector<volt::handle> handles;
    handles.reserve(COUNT);

    for (int i = 0; i < COUNT; ++i) {
        handles.push_back(map.create(i));
    }
    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(COUNT));
    EXPECT_EQ(map.size(), static_cast<volt::usize>(COUNT));

    for (const auto& h : handles) {
        EXPECT_TRUE(map.destroy(h));
    }
    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(0));

    std::vector<volt::handle> reused;
    reused.reserve(COUNT);
    for (int i = 0; i < COUNT; ++i) {
        reused.push_back(map.create(i + 1000));
    }

    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(COUNT));
    EXPECT_EQ(map.size(), static_cast<volt::usize>(COUNT));

    for (int i = 0; i < COUNT; ++i) {
        EXPECT_FALSE(map.try_get(handles[i]).has_value());
        auto val = map.try_get(reused[i]);
        ASSERT_TRUE(val.has_value());
        EXPECT_EQ(val->get(), i + 1000);
        EXPECT_EQ(reused[i].gen, static_cast<volt::usize>(2));
    }
}

// ============================================================================
// 8. Object Lifetime & Views
// ============================================================================

TEST(VoltSlotMapTest, ObjectLifetimeNoLeaksOnScopeExit) {
    using volt::tests::slotmap_detail::TrackedItem;
    TrackedItem::reset_counters();

    {
        volt::SlotMap<TrackedItem> map(2048);
        std::vector<volt::handle> handles;
        for (int i = 0; i < 10; ++i) {
            handles.push_back(map.create(i));
        }

        for (int i = 0; i < 4; ++i) {
            EXPECT_TRUE(map.destroy(handles[i]));
        }

        for (int i = 0; i < 6; ++i) {
            auto h = map.create(100 + i);
            ASSERT_TRUE(map.try_get(h).has_value());
            EXPECT_EQ(map.try_get(h)->get().value, 100 + i);
        }

        EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(12));
    }

    EXPECT_EQ(TrackedItem::live_instances, 0);
    EXPECT_EQ(TrackedItem::constructions, TrackedItem::destructions);
}

TEST(VoltSlotMapTest, ItemsViewAndAliveIndices) {
    volt::SlotMap<int> map(2048);

    const auto h0 = map.create(10);
    const auto h1 = map.create(20);
    const auto h2 = map.create(30);
    (void)h0;
    (void)h2;

    int sum = 0;
    volt::usize count = 0;
    for (int v : map.items()) {
        sum += v;
        ++count;
    }

    EXPECT_EQ(count, static_cast<volt::usize>(3));
    EXPECT_EQ(sum, 60);

    std::vector<volt::usize> live_ids;
    for (volt::usize idx : map.alive_indices()) {
        live_ids.push_back(idx);
    }
    ASSERT_EQ(live_ids.size(), static_cast<std::size_t>(3));
    EXPECT_EQ(live_ids[0], static_cast<volt::usize>(0));
    EXPECT_EQ(live_ids[1], static_cast<volt::usize>(1));
    EXPECT_EQ(live_ids[2], static_cast<volt::usize>(2));

    // Destroy middle slot and ensure alive_indices() skips dead slots
    EXPECT_TRUE(map.destroy(h1));
    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(2));

    live_ids.clear();
    for (volt::usize idx : map.alive_indices()) {
        live_ids.push_back(idx);
    }
    ASSERT_EQ(live_ids.size(), static_cast<std::size_t>(2));
    EXPECT_EQ(live_ids[0], static_cast<volt::usize>(0));
    EXPECT_EQ(live_ids[1], static_cast<volt::usize>(2));
}

TEST(VoltSlotMapTest, StaticBitMapWordBoundaries) {
    volt::StaticBitMap<1024> bm;

    EXPECT_EQ(bm.get_alive_bits(), static_cast<std::size_t>(0));
    EXPECT_EQ(bm.get_unoccupied_bits(), static_cast<std::size_t>(1024));

    bm.set_index(0);
    bm.set_index(63);
    bm.set_index(64);
    bm.set_index(1023);

    EXPECT_TRUE(bm.get_bit(0));
    EXPECT_TRUE(bm.get_bit(63));
    EXPECT_TRUE(bm.get_bit(64));
    EXPECT_TRUE(bm.get_bit(1023));
    EXPECT_FALSE(bm.get_bit(1));
    EXPECT_EQ(bm.get_alive_bits(), static_cast<std::size_t>(4));
    EXPECT_EQ(bm.get_unoccupied_bits(), static_cast<std::size_t>(1020));

    std::vector<std::size_t> set_bits;
    for (std::size_t idx : bm.indices()) {
        set_bits.push_back(idx);
    }
    ASSERT_EQ(set_bits.size(), static_cast<std::size_t>(4));
    EXPECT_EQ(set_bits[0], static_cast<std::size_t>(0));
    EXPECT_EQ(set_bits[1], static_cast<std::size_t>(63));
    EXPECT_EQ(set_bits[2], static_cast<std::size_t>(64));
    EXPECT_EQ(set_bits[3], static_cast<std::size_t>(1023));

    bm.reset_index(63);
    EXPECT_FALSE(bm.get_bit(63));
    EXPECT_EQ(bm.get_alive_bits(), static_cast<std::size_t>(3));

    set_bits.clear();
    for (std::size_t idx : bm.indices()) {
        set_bits.push_back(idx);
    }
    ASSERT_EQ(set_bits.size(), static_cast<std::size_t>(3));
    EXPECT_EQ(set_bits[0], static_cast<std::size_t>(0));
    EXPECT_EQ(set_bits[1], static_cast<std::size_t>(64));
    EXPECT_EQ(set_bits[2], static_cast<std::size_t>(1023));
}

TEST(VoltSlotMapTest, OccupancyMapAcrossMultipleRows) {
    // 4096 items spans 4 rows of 1024 slots/row; 2500 items spans rows 0, 1, and 2
    volt::SlotMap<int> map(4096);
    constexpr int TOTAL = 2500;

    std::vector<volt::handle> handles;
    handles.reserve(TOTAL);
    for (int i = 0; i < TOTAL; ++i) {
        handles.push_back(map.create(i * 10));
    }

    EXPECT_EQ(map.alive_count(), static_cast<volt::usize>(TOTAL));

    // Destroy across row boundaries (1023/1024 and 2047/2048) and scattered slots
    std::vector<bool> expected_alive(TOTAL, true);
    for (int i = 0; i < TOTAL; i += 3) {
        EXPECT_TRUE(map.destroy(handles[i]));
        expected_alive[i] = false;
    }
    for (int boundary : {1023, 1024, 1025, 2047, 2048}) {
        if (expected_alive[boundary]) {
            EXPECT_TRUE(map.destroy(handles[boundary]));
            expected_alive[boundary] = false;
        }
    }

    std::vector<volt::usize> expected_indices;
    for (int i = 0; i < TOTAL; ++i) {
        if (expected_alive[i]) {
            expected_indices.push_back(static_cast<volt::usize>(i));
        }
    }

    EXPECT_EQ(map.alive_count(), expected_indices.size());

    std::vector<volt::usize> actual_indices;
    for (volt::usize idx : map.alive_indices()) {
        actual_indices.push_back(idx);
    }

    ASSERT_EQ(actual_indices.size(), expected_indices.size());
    for (std::size_t i = 0; i < expected_indices.size(); ++i) {
        EXPECT_EQ(actual_indices[i], expected_indices[i]);
    }
}

// ============================================================================
// 9. Randomized Differential Test Against Reference Oracle
// ============================================================================

TEST(VoltSlotMapTest, RandomizedDifferentialAgainstOracle) {
    volt::SlotMap<int> map(16384);

    struct OracleEntry {
        volt::usize gen;
        int value;
    };

    std::unordered_map<volt::usize, OracleEntry> live_oracle;
    std::unordered_map<volt::usize, volt::usize> last_seen_gen;
    std::vector<volt::handle> live_handles;
    std::vector<volt::handle> dead_handles;

    std::mt19937 rng(0x5107A9u);
    std::uniform_int_distribution<int> op_dist(0, 99);
    std::uniform_int_distribution<int> val_dist(-100000, 100000);

    constexpr int OPERATIONS = 10'000;

    for (int step = 0; step < OPERATIONS; ++step) {
        const int op = op_dist(rng);

        if (op < 45 || live_handles.empty()) {
            // CREATE
            const int val = val_dist(rng);
            const volt::handle h = map.create(val);

            ASSERT_NE(h.index, volt::INVALID);
            ASSERT_NE(h.gen, volt::INVALID);
            if (h.index == volt::INVALID || h.gen == volt::INVALID) {
                break;
            }
            ASSERT_TRUE(live_oracle.find(h.index) == live_oracle.end());

            auto prev_gen_it = last_seen_gen.find(h.index);
            if (prev_gen_it == last_seen_gen.end()) {
                EXPECT_EQ(h.gen, static_cast<volt::usize>(1));
            } else {
                EXPECT_EQ(h.gen, prev_gen_it->second + 1);
            }

            last_seen_gen[h.index] = h.gen;
            live_oracle[h.index] = {h.gen, val};
            live_handles.push_back(h);
        } else if (op < 70) {
            // DESTROY LIVE
            const std::size_t pos = rng() % live_handles.size();
            const volt::handle target = live_handles[pos];

            EXPECT_TRUE(map.destroy(target));
            live_oracle.erase(target.index);
            dead_handles.push_back(target);

            live_handles[pos] = live_handles.back();
            live_handles.pop_back();
        } else if (op < 85 && !dead_handles.empty()) {
            // VERIFY STALE / DEAD HANDLE REJECTION
            const std::size_t pos = rng() % dead_handles.size();
            const volt::handle stale = dead_handles[pos];

            EXPECT_FALSE(map.try_get(stale).has_value());
            EXPECT_FALSE(map.try_get_copy(stale).has_value());
            EXPECT_FALSE(map.destroy(stale));
        } else {
            // LOOKUP & MUTATE LIVE
            const std::size_t pos = rng() % live_handles.size();
            const volt::handle target = live_handles[pos];

            auto ref = map.try_get(target);
            auto cpy = map.try_get_copy(target);
            ASSERT_TRUE(ref.has_value());
            ASSERT_TRUE(cpy.has_value());

            const int expected = live_oracle.at(target.index).value;
            EXPECT_EQ(ref->get(), expected);
            EXPECT_EQ(*cpy, expected);

            const int updated = val_dist(rng);
            ref->get() = updated;
            live_oracle.at(target.index).value = updated;
        }

        EXPECT_EQ(map.alive_count(), live_oracle.size());
    }

    // Final exhaustive verification
    for (const auto& h : live_handles) {
        auto ref = map.try_get(h);
        ASSERT_TRUE(ref.has_value());
        EXPECT_EQ(ref->get(), live_oracle.at(h.index).value);
    }
    for (const auto& stale : dead_handles) {
        EXPECT_FALSE(map.try_get(stale).has_value());
        EXPECT_FALSE(map.destroy(stale));
    }
}

TEST(VoltSlotMapTest, BudgetEnforcedAndZeroCapacity) {
    // 0-item budget must be safe and immediately reject creates.
    volt::SlotMap<int> empty_map(0);
    const auto h_empty = empty_map.create(123);
    EXPECT_EQ(h_empty.index, volt::INVALID);
    EXPECT_EQ(h_empty.gen, volt::INVALID);
    EXPECT_EQ(empty_map.alive_count(), static_cast<volt::usize>(0));
    EXPECT_EQ(empty_map.size(), static_cast<volt::usize>(0));
    EXPECT_FALSE(empty_map.try_get({0, 1}).has_value());
    EXPECT_FALSE(empty_map.destroy({0, 1}));

    // Exact small budget (5 items inside a 1024-slot row).
    volt::SlotMap<int> small(5);
    std::vector<volt::handle> handles;
    for (int i = 0; i < 5; ++i) {
        const auto h = small.create(i * 10);
        EXPECT_NE(h.index, volt::INVALID);
        handles.push_back(h);
    }
    const auto over = small.create(999);
    EXPECT_EQ(over.index, volt::INVALID);
    EXPECT_EQ(over.gen, volt::INVALID);
    EXPECT_EQ(small.size(), static_cast<volt::usize>(5));

    // Destroying one frees a slot for reuse without exceeding budget.
    EXPECT_TRUE(small.destroy(handles[2]));
    const auto reused = small.create(777);
    EXPECT_EQ(reused.index, handles[2].index);
    EXPECT_EQ(small.size(), static_cast<volt::usize>(5));
    EXPECT_EQ(small.alive_count(), static_cast<volt::usize>(5));
    EXPECT_EQ(small.try_get(reused).value().get(), 777);

    // Exact row boundary (1024 items).
    volt::SlotMap<int> exact_row(1024);
    for (int i = 0; i < 1024; ++i) {
        EXPECT_NE(exact_row.create(i).index, volt::INVALID);
    }
    EXPECT_EQ(exact_row.create(1024).index, volt::INVALID);
}

namespace volt::tests {

inline int run_slotmap_tests(int argc = 0, char** argv = nullptr) {
#if __has_include(<gtest/gtest.h>)
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
#else
    (void)argc;
    (void)argv;
    return testing::UnitTest::GetInstance().RunAllTests();
#endif
}

} // namespace volt::tests

#ifdef VOLT_SLOTMAP_GTEST_MAIN

int main(int argc, char** argv) {
    return volt::tests::run_slotmap_tests(argc, argv);
}

#endif
