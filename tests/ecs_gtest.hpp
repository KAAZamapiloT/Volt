#pragma once

#if __has_include(<gtest/gtest.h>)
#include <gtest/gtest.h>
#else
#include <memory>
#include "gtest_shim.hpp"
#endif

#include <volt/ECS/Registry.hpp>
#include <volt/ECS/CommandBuffer.hpp>

#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace volt::tests::ecs_detail {

struct Position {
    float x = 0.0f;
    float y = 0.0f;
    constexpr bool operator==(const Position&) const noexcept = default;
};

struct Velocity {
    float dx = 0.0f;
    float dy = 0.0f;
    constexpr bool operator==(const Velocity&) const noexcept = default;
};

struct Health {
    int hp = 100;
    int max_hp = 100;
    constexpr bool operator==(const Health&) const noexcept = default;
};

struct Tag {
    std::string name;
    constexpr bool operator==(const Tag&) const noexcept = default;
};

struct TagCopy {
    std::string copy;
    explicit TagCopy(const std::string& src) : copy(src) {}
};

struct ThrowingComp {
    int value = 0;
    explicit ThrowingComp(int v) : value(v) {
        if (v < 0) {
            throw std::runtime_error("Negative value rejected");
        }
    }
};

template<std::size_t N>
struct DynTag {
    std::size_t id = N;
};

// Register N distinct component IDs cheaply without instantiating emplaceComponent N times.
template<std::size_t... Is>
void register_dyn_tag_ids(std::index_sequence<Is...>) {
    (static_cast<void>(volt::GetComponentType<DynTag<Is>>()), ...);
}

} // namespace volt::tests::ecs_detail

// ============================================================================
// 1. Entity Lifecycle Tests
// ============================================================================

TEST(VoltECSTest, EntityCreationAndLiveness) {
    volt::Registry reg;

    EXPECT_EQ(reg.entity_count(), 0u);

    volt::Entity e0 = reg.CreateEntity();
    volt::Entity e1 = reg.CreateEntity();
    volt::Entity e2 = reg.CreateEntity();

    EXPECT_NE(e0, e1);
    EXPECT_NE(e1, e2);
    EXPECT_NE(e0, e2);

    EXPECT_TRUE(reg.IsAlive(e0));
    EXPECT_TRUE(reg.IsAlive(e1));
    EXPECT_TRUE(reg.IsAlive(e2));

    EXPECT_EQ(reg.entity_count(), 3u);

    reg.DestroyEntity(e1);

    EXPECT_TRUE(reg.IsAlive(e0));
    EXPECT_FALSE(reg.IsAlive(e1));
    EXPECT_TRUE(reg.IsAlive(e2));

    EXPECT_EQ(reg.entity_count(), 2u);
}

// ============================================================================
// 2. Generational Handle Safety Test
// ============================================================================

TEST(VoltECSTest, GenerationalIndexSafety) {
    volt::Registry reg;

    volt::Entity old_handle = reg.CreateEntity();
    EXPECT_EQ(old_handle.id, 0u);
    EXPECT_EQ(old_handle.generation, 0u);
    EXPECT_TRUE(reg.IsAlive(old_handle));

    reg.DestroyEntity(old_handle);
    EXPECT_FALSE(reg.IsAlive(old_handle));

    // Creating a new entity should reuse ID 0 with incremented generation
    volt::Entity new_handle = reg.CreateEntity();
    EXPECT_EQ(new_handle.id, 0u);
    EXPECT_EQ(new_handle.generation, 1u);

    // Stale handle with generation 0 must be safely rejected
    EXPECT_FALSE(reg.IsAlive(old_handle));
    EXPECT_TRUE(reg.IsAlive(new_handle));
}

// ============================================================================
// 3. Component Emplace & Get Tests
// ============================================================================

TEST(VoltECSTest, ComponentEmplaceAndGet) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;
    volt::Entity e = reg.CreateEntity();

    EXPECT_FALSE(reg.hasComponent<Position>(e));
    EXPECT_FALSE(reg.hasComponent<Velocity>(e));

    reg.emplaceComponent<Position>(e, 10.5f, 20.25f);

    EXPECT_TRUE(reg.hasComponent<Position>(e));
    EXPECT_FALSE(reg.hasComponent<Velocity>(e));

    Position& pos = reg.getComponent<Position>(e);
    EXPECT_FLOAT_EQ(pos.x, 10.5f);
    EXPECT_FLOAT_EQ(pos.y, 20.25f);

    // Mutate through reference
    pos.x = 99.0f;
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(e).x, 99.0f);

    // Const registry access
    const volt::Registry& const_reg = reg;
    const Position& const_pos = const_reg.getComponent<Position>(e);
    EXPECT_FLOAT_EQ(const_pos.x, 99.0f);

    // In-place update when component already exists
    reg.emplaceComponent<Position>(e, 100.0f, 200.0f);
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(e).x, 100.0f);
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(e).y, 200.0f);
}

// ============================================================================
// 4. Multi-Component Archetype Migration Test
// ============================================================================

TEST(VoltECSTest, MultiComponentMigration) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;
    volt::Entity e = reg.CreateEntity();

    // 1. Start with Position (Archetype: {Position})
    reg.emplaceComponent<Position>(e, 1.0f, 2.0f);
    EXPECT_TRUE(reg.hasComponent<Position>(e));

    // 2. Add Velocity (Archetype: {Position, Velocity})
    reg.emplaceComponent<Velocity>(e, 0.5f, -0.5f);
    EXPECT_TRUE(reg.hasComponent<Position>(e));
    EXPECT_TRUE(reg.hasComponent<Velocity>(e));
    // Verify Position was preserved during migration
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(e).x, 1.0f);
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(e).y, 2.0f);

    // 3. Add Health (Archetype: {Position, Velocity, Health})
    reg.emplaceComponent<Health>(e, 85, 100);
    EXPECT_TRUE(reg.hasComponent<Position>(e));
    EXPECT_TRUE(reg.hasComponent<Velocity>(e));
    EXPECT_TRUE(reg.hasComponent<Health>(e));

    // Verify all 3 components are intact
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(e).x, 1.0f);
    EXPECT_FLOAT_EQ(reg.getComponent<Velocity>(e).dx, 0.5f);
    EXPECT_EQ(reg.getComponent<Health>(e).hp, 85);
}

// ============================================================================
// 5. Component Removal Test
// ============================================================================

TEST(VoltECSTest, ComponentRemoval) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;
    volt::Entity e = reg.CreateEntity();

    reg.emplaceComponent<Position>(e, 5.0f, 15.0f);
    reg.emplaceComponent<Velocity>(e, 1.0f, 2.0f);
    reg.emplaceComponent<Health>(e, 50, 100);

    // Remove Velocity
    reg.removeComponent<Velocity>(e);

    EXPECT_FALSE(reg.hasComponent<Velocity>(e));
    EXPECT_TRUE(reg.hasComponent<Position>(e));
    EXPECT_TRUE(reg.hasComponent<Health>(e));

    // Remaining components retain their data
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(e).x, 5.0f);
    EXPECT_EQ(reg.getComponent<Health>(e).hp, 50);

    // Remove all components
    reg.removeAllComponents(e);

    EXPECT_FALSE(reg.hasComponent<Position>(e));
    EXPECT_FALSE(reg.hasComponent<Velocity>(e));
    EXPECT_FALSE(reg.hasComponent<Health>(e));
    EXPECT_TRUE(reg.IsAlive(e));
}

// ============================================================================
// 6. Swap-and-Pop Column Integrity Test
// ============================================================================

TEST(VoltECSTest, SwapAndPopIntegrity) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;

    volt::Entity e0 = reg.CreateEntity();
    volt::Entity e1 = reg.CreateEntity();
    volt::Entity e2 = reg.CreateEntity();

    reg.emplaceComponent<Position>(e0, 10.0f, 0.0f);
    reg.emplaceComponent<Position>(e1, 20.0f, 0.0f);
    reg.emplaceComponent<Position>(e2, 30.0f, 0.0f);

    // Destroy entity e0 (row 0). The last entity e2 (row 2) must be swapped into row 0!
    reg.DestroyEntity(e0);

    EXPECT_FALSE(reg.IsAlive(e0));
    EXPECT_TRUE(reg.IsAlive(e1));
    EXPECT_TRUE(reg.IsAlive(e2));

    // e2's Position must still be accessible and correct
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(e2).x, 30.0f);
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(e1).x, 20.0f);

    // Destroy e2 now
    reg.DestroyEntity(e2);
    EXPECT_FALSE(reg.IsAlive(e2));
    EXPECT_TRUE(reg.IsAlive(e1));
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(e1).x, 20.0f);
}

// ============================================================================
// 7. System Query / Each Iteration Tests
// ============================================================================

TEST(VoltECSTest, QueryEach) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;

    // Create 30 entities with {Position, Velocity}
    for (int i = 0; i < 30; ++i) {
        auto e = reg.CreateEntity();
        reg.emplaceComponent<Position>(e, static_cast<float>(i), 0.0f);
        reg.emplaceComponent<Velocity>(e, 1.0f, 2.0f);
    }

    // Create 20 entities with {Position, Velocity, Health}
    for (int i = 0; i < 20; ++i) {
        auto e = reg.CreateEntity();
        reg.emplaceComponent<Position>(e, 100.0f, 0.0f);
        reg.emplaceComponent<Velocity>(e, 5.0f, 5.0f);
        reg.emplaceComponent<Health>(e, 100, 100);
    }

    // Create 15 entities with ONLY {Position}
    for (int i = 0; i < 15; ++i) {
        auto e = reg.CreateEntity();
        reg.emplaceComponent<Position>(e, -1.0f, -1.0f);
    }

    // Query 1: Each<Position, Velocity> with Entity handle parameter
    // Must match 30 + 20 = 50 entities
    std::size_t matched_count = 0;
    reg.Each<Position, Velocity>([&](volt::Entity e, Position& p, Velocity& v) {
        EXPECT_TRUE(reg.IsAlive(e));
        p.x += v.dx;
        p.y += v.dy;
        ++matched_count;
    });
    EXPECT_EQ(matched_count, 50u);

    // Query 2: Each<Position, Velocity> without Entity handle parameter
    matched_count = 0;
    reg.Each<Position, Velocity>([&](Position& p, Velocity& v) {
        (void)p;
        (void)v;
        ++matched_count;
    });
    EXPECT_EQ(matched_count, 50u);

    // Query 3: Each<Health> must match only 20 entities
    std::size_t health_count = 0;
    reg.Each<Health>([&](Health& h) {
        EXPECT_EQ(h.hp, 100);
        ++health_count;
    });
    EXPECT_EQ(health_count, 20u);
}

// ============================================================================
// 8. 10,000 Entities Stress Test
// ============================================================================

TEST(VoltECSTest, Stress10kEntities) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;
    constexpr std::size_t TOTAL = 10'000;
    std::vector<volt::Entity> entities;
    entities.reserve(TOTAL);

    for (std::size_t i = 0; i < TOTAL; ++i) {
        auto e = reg.CreateEntity();
        reg.emplaceComponent<Position>(e, static_cast<float>(i), static_cast<float>(i * 2));
        reg.emplaceComponent<Velocity>(e, 1.0f, 1.0f);
        entities.push_back(e);
    }

    EXPECT_EQ(reg.entity_count(), TOTAL);

    // Run movement system
    std::size_t processed = 0;
    reg.Each<Position, Velocity>([&](Position& p, Velocity& v) {
        p.x += v.dx;
        p.y += v.dy;
        ++processed;
    });
    EXPECT_EQ(processed, TOTAL);

    // Destroy 50% of entities (all even indices)
    for (std::size_t i = 0; i < TOTAL; i += 2) {
        reg.DestroyEntity(entities[i]);
    }

    EXPECT_EQ(reg.entity_count(), TOTAL / 2);

    // Verify all odd indices are still alive with correct values
    for (std::size_t i = 1; i < TOTAL; i += 2) {
        EXPECT_TRUE(reg.IsAlive(entities[i]));
        const auto& pos = reg.getComponent<Position>(entities[i]);
        EXPECT_FLOAT_EQ(pos.x, static_cast<float>(i + 1));
    }

    // Run system again over remaining 5,000
    processed = 0;
    reg.Each<Position, Velocity>([&](Position& p, Velocity& v) {
        (void)p;
        (void)v;
        ++processed;
    });
    EXPECT_EQ(processed, TOTAL / 2);
}

// ============================================================================
// 9. Unbounded Component Types (>64 and >512) Test
// ============================================================================

TEST(VoltECSTest, DynamicBitMapBeyond512Components) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;

    // Register 600 distinct component types across multiple 64-bit buckets.
    register_dyn_tag_ids(std::make_index_sequence<600>{});
    EXPECT_TRUE(volt::GetComponentType<DynTag<599>>() >= 512u);

    // Attach components spanning buckets 0, 1, 8, and 9 on a single entity.
    volt::Entity e = reg.CreateEntity();
    reg.emplaceComponent<DynTag<0>>(e, 0u);
    reg.emplaceComponent<DynTag<64>>(e, 64u);
    reg.emplaceComponent<DynTag<70>>(e, 70u);
    reg.emplaceComponent<DynTag<512>>(e, 512u);
    reg.emplaceComponent<DynTag<599>>(e, 599u);

    EXPECT_TRUE(reg.hasComponent<DynTag<0>>(e));
    EXPECT_TRUE(reg.hasComponent<DynTag<64>>(e));
    EXPECT_TRUE(reg.hasComponent<DynTag<70>>(e));
    EXPECT_TRUE(reg.hasComponent<DynTag<512>>(e));
    EXPECT_TRUE(reg.hasComponent<DynTag<599>>(e));
    EXPECT_FALSE(reg.hasComponent<DynTag<550>>(e));

    EXPECT_EQ(reg.getComponent<DynTag<512>>(e).id, 512u);
    EXPECT_EQ(reg.getComponent<DynTag<599>>(e).id, 599u);

    std::size_t multi_matches = 0;
    reg.Each<DynTag<64>, DynTag<512>, DynTag<599>>(
        [&](volt::Entity hit, DynTag<64>& a, DynTag<512>& b, DynTag<599>& c) {
            EXPECT_EQ(hit, e);
            EXPECT_EQ(a.id, 64u);
            EXPECT_EQ(b.id, 512u);
            EXPECT_EQ(c.id, 599u);
            ++multi_matches;
        });
    EXPECT_EQ(multi_matches, 1u);

    // Remove a low bit and confirm high bits in later buckets stay intact.
    reg.removeComponent<DynTag<0>>(e);
    EXPECT_FALSE(reg.hasComponent<DynTag<0>>(e));
    EXPECT_TRUE(reg.hasComponent<DynTag<599>>(e));
    EXPECT_EQ(reg.getComponent<DynTag<599>>(e).id, 599u);
}

// ============================================================================
// 10. Trailing-Zero Trim Canonical Archetype Test
// ============================================================================

TEST(VoltECSTest, DynamicBitMapTrimPreventsDuplicateArchetypes) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;

    volt::Entity e_pos = reg.CreateEntity();
    reg.emplaceComponent<Position>(e_pos, 1.0f, 2.0f);
    const std::size_t after_pos = reg.archetype_count();

    // Add a high-bucket component, then remove it: mask must match {Position} again.
    volt::Entity e_high = reg.CreateEntity();
    reg.emplaceComponent<Position>(e_high, 3.0f, 4.0f);
    reg.emplaceComponent<DynTag<550>>(e_high, 550u);
    EXPECT_EQ(reg.archetype_count(), after_pos + 1);

    reg.removeComponent<DynTag<550>>(e_high);
    EXPECT_EQ(reg.archetype_count(), after_pos + 1);

    std::size_t pos_count = 0;
    reg.Each<Position>([&](Position&) { ++pos_count; });
    EXPECT_EQ(pos_count, 2u);
}

// ============================================================================
// 11. emplaceComponent Construction Order & Throw Safety Test
// ============================================================================

TEST(VoltECSTest, EmplaceConstructsBeforeMovingOldColumns) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;

    volt::Entity e = reg.CreateEntity();
    reg.emplaceComponent<Tag>(e, "Hero");

    // Reference an existing string component on the same entity while adding TagCopy.
    reg.emplaceComponent<TagCopy>(e, reg.getComponent<Tag>(e).name);
    EXPECT_EQ(reg.getComponent<TagCopy>(e).copy, std::string("Hero"));
    EXPECT_EQ(reg.getComponent<Tag>(e).name, std::string("Hero"));

    // If T's constructor throws, old components and archetype membership stay intact.
    bool threw = false;
    try {
        reg.emplaceComponent<ThrowingComp>(e, -1);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    EXPECT_TRUE(threw);
    EXPECT_FALSE(reg.hasComponent<ThrowingComp>(e));
    EXPECT_EQ(reg.getComponent<Tag>(e).name, std::string("Hero"));
    EXPECT_EQ(reg.getComponent<TagCopy>(e).copy, std::string("Hero"));
}

// ============================================================================
// 12. emplaceComponent Rejects Dead / Stale Entities Test
// ============================================================================

TEST(VoltECSTest, EmplaceThrowsOnDeadOrStaleEntity) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;

    bool threw_null = false;
    try {
        reg.emplaceComponent<Position>(volt::NullEntity, 1.0f, 2.0f);
    } catch (const std::invalid_argument&) {
        threw_null = true;
    }
    EXPECT_TRUE(threw_null);

    volt::Entity e = reg.CreateEntity();
    reg.DestroyEntity(e);

    bool threw_dead = false;
    try {
        reg.emplaceComponent<Position>(e, 1.0f, 2.0f);
    } catch (const std::invalid_argument&) {
        threw_dead = true;
    }
    EXPECT_TRUE(threw_dead);

    // Reuse the ID with a bumped generation and verify the stale handle cannot touch it.
    volt::Entity reused = reg.CreateEntity();
    EXPECT_EQ(reused.id, e.id);
    EXPECT_NE(reused.generation, e.generation);
    reg.emplaceComponent<Position>(reused, 42.0f, 99.0f);

    bool threw_stale = false;
    try {
        reg.emplaceComponent<Position>(e, -99.0f, -99.0f);
    } catch (const std::invalid_argument&) {
        threw_stale = true;
    }
    EXPECT_TRUE(threw_stale);
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(reused).x, 42.0f);
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(reused).y, 99.0f);
}

// ============================================================================
// 13. Query Cache Updates on New Matching Archetypes Test
// ============================================================================

TEST(VoltECSTest, QueryCacheUpdatesOnNewMatchingArchetype) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;

    volt::Entity e0 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e0, 1.0f, 2.0f);

    // Populate queryCache_ for {Position} before {Position, Velocity} exists.
    std::size_t count = 0;
    reg.Each<Position>([&](Position&) { ++count; });
    EXPECT_EQ(count, 1u);

    // Creating a new matching archetype must append it to the cached query vector.
    volt::Entity e1 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e1, 3.0f, 4.0f);
    reg.emplaceComponent<Velocity>(e1, 5.0f, 6.0f);

    // Adding a non-matching archetype must not affect {Position}.
    volt::Entity e2 = reg.CreateEntity();
    reg.emplaceComponent<Health>(e2, 50, 100);

    count = 0;
    reg.Each<Position>([&](Position&) { ++count; });
    EXPECT_EQ(count, 2u);

    // Destroying the only entity in {Position} leaves an empty cached archetype that must be skipped.
    reg.DestroyEntity(e0);
    count = 0;
    reg.Each<Position>([&](Position& p) {
        EXPECT_FLOAT_EQ(p.x, 3.0f);
        ++count;
    });
    EXPECT_EQ(count, 1u);
}

// ============================================================================
// 14. Iteration Guard: Nested Reads & Exception Unwinding Test
// ============================================================================

TEST(VoltECSTest, EachAllowsNestedReadsAndResetsGuardOnThrow) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;

    volt::Entity e0 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e0, 1.0f, 0.0f);
    reg.emplaceComponent<Health>(e0, 100, 100);

    volt::Entity e1 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e1, 2.0f, 0.0f);

    // Nested read-only Each calls must increment/decrement the guard cleanly.
    std::size_t pairs = 0;
    reg.Each<Position>([&](Position&) {
        reg.Each<Health>([&](Health&) { ++pairs; });
    });
    EXPECT_EQ(pairs, 2u);

    // Throwing out of Each must still decrement iterating_ via ~Guard().
    bool threw = false;
    try {
        reg.Each<Position>([&](Position&) {
            throw std::runtime_error("abort iteration");
        });
    } catch (const std::runtime_error&) {
        threw = true;
    }
    EXPECT_TRUE(threw);

    // All structural mutators must work normally once Each has exited.
    volt::Entity e2 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e2, 3.0f, 0.0f);
    reg.removeComponent<Position>(e1);
    reg.removeAllComponents(e0);
    reg.DestroyEntity(e2);
    EXPECT_EQ(reg.entity_count(), 2u);
}

#if defined(GTEST_HAS_DEATH_TEST) && !defined(NDEBUG)
// ============================================================================
// 15. Iteration Guard: Structural Mutation Death Test (Debug + GoogleTest)
// ============================================================================

TEST(VoltECSTest, EachGuardAbortsOnStructuralMutation) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;
    volt::Entity e = reg.CreateEntity();
    reg.emplaceComponent<Position>(e, 1.0f, 2.0f);

    EXPECT_DEATH(
        reg.Each<Position>([&](volt::Entity hit, Position&) {
            reg.emplaceComponent<Velocity>(hit, 1.0f, 1.0f);
        }),
        "Cannot modify ECS structure during Each");
}
#endif

// ============================================================================
// 16. CommandBuffer Defers Mutations During Each & Applies on Flush Test
// ============================================================================

TEST(VoltECSTest, CommandBufferDefersAndFlushes) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;
    volt::CommandBuffer cb;

    volt::Entity e0 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e0, 1.0f, 1.0f);
    reg.emplaceComponent<Health>(e0, 10, 100);

    volt::Entity e1 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e1, 2.0f, 2.0f);
    reg.emplaceComponent<Health>(e1, 100, 100);

    volt::Entity e2 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e2, 3.0f, 3.0f);
    reg.emplaceComponent<Health>(e2, 100, 100);

    reg.Each<Position, Health>([&](volt::Entity e, Position&, Health& h) {
        if (h.hp <= 10) {
            cb.destroy(e);
        } else if (e == e1) {
            cb.add<Velocity>(e, Velocity{3.0f, 4.0f});
        } else if (e == e2) {
            cb.remove<Health>(e);
        }
    });

    // Nothing has been mutated yet before flush().
    EXPECT_EQ(reg.entity_count(), 3u);
    EXPECT_TRUE(reg.IsAlive(e0));
    EXPECT_FALSE(reg.hasComponent<Velocity>(e1));
    EXPECT_TRUE(reg.hasComponent<Health>(e2));

    cb.flush(reg);

    EXPECT_EQ(reg.entity_count(), 2u);
    EXPECT_FALSE(reg.IsAlive(e0));
    EXPECT_TRUE(reg.hasComponent<Velocity>(e1));
    EXPECT_FLOAT_EQ(reg.getComponent<Velocity>(e1).dx, 3.0f);
    EXPECT_FLOAT_EQ(reg.getComponent<Velocity>(e1).dy, 4.0f);
    EXPECT_FALSE(reg.hasComponent<Health>(e2));
    EXPECT_TRUE(reg.hasComponent<Position>(e2));

    // Flushing an empty buffer again is a safe no-op.
    cb.flush(reg);
    EXPECT_EQ(reg.entity_count(), 2u);
}

// ============================================================================
// 17. CommandBuffer Dead/Stale Ordering & Reuse Across Flushes Test
// ============================================================================

TEST(VoltECSTest, CommandBufferSkipsDeadAndStaleAndReusesBuffers) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;
    volt::CommandBuffer cb;

    volt::Entity e0 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e0, 1.0f, 2.0f);

    // destroy followed by add/remove on the same entity must not throw or crash.
    cb.destroy(e0);
    cb.add<Velocity>(e0, Velocity{9.0f, 9.0f});
    cb.remove<Position>(e0);
    cb.flush(reg);
    EXPECT_FALSE(reg.IsAlive(e0));

    // Reuse slot ID with incremented generation; stale commands targeting e0 must be ignored.
    volt::Entity reused = reg.CreateEntity();
    EXPECT_EQ(reused.id, e0.id);
    EXPECT_NE(reused.generation, e0.generation);

    cb.add<Velocity>(e0, Velocity{5.0f, 5.0f});
    cb.destroy(e0);
    cb.add<Position>(reused, Position{7.0f, 8.0f});
    cb.flush(reg);

    EXPECT_TRUE(reg.IsAlive(reused));
    EXPECT_FALSE(reg.hasComponent<Velocity>(reused));
    EXPECT_TRUE(reg.hasComponent<Position>(reused));
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(reused).x, 7.0f);
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(reused).y, 8.0f);

    // Second flush verifies double-buffered swap reuses cleanly.
    cb.add<Health>(reused, Health{42, 100});
    cb.flush(reg);
    EXPECT_TRUE(reg.hasComponent<Health>(reused));
    EXPECT_EQ(reg.getComponent<Health>(reused).hp, 42);
}

// ============================================================================
// 18. CommandBuffer Exception Safety & Guard Reset Test
// ============================================================================

TEST(VoltECSTest, CommandBufferResetsOnThrow) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;
    volt::CommandBuffer cb;

    volt::Entity e = reg.CreateEntity();
    reg.emplaceComponent<Position>(e, 1.0f, 2.0f);

    // Trigger a throw inside flush() by arming the flag after queueing.
    struct ThrowWhenArmed {
        bool* armed = nullptr;
        ThrowWhenArmed() = default;
        explicit ThrowWhenArmed(bool* flag) : armed(flag) {}
        ThrowWhenArmed(const ThrowWhenArmed&) = default;
        ThrowWhenArmed& operator=(const ThrowWhenArmed&) = default;
        ThrowWhenArmed(ThrowWhenArmed&& other) : armed(other.armed) {
            if (armed && *armed) {
                throw std::runtime_error("boom during flush");
            }
        }
        ThrowWhenArmed& operator=(ThrowWhenArmed&&) = default;
    };
    bool armed = false;
    cb.add<ThrowWhenArmed>(e, ThrowWhenArmed{&armed});
    armed = true;

    bool threw = false;
    try {
        cb.flush(reg);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    EXPECT_TRUE(threw);
    EXPECT_FALSE(reg.hasComponent<ThrowWhenArmed>(e));

    // Reset guard must have cleared running_ and reset flushing_ = false.
    cb.add<Velocity>(e, Velocity{4.0f, 5.0f});
    cb.flush(reg);
    EXPECT_TRUE(reg.hasComponent<Velocity>(e));
    EXPECT_FLOAT_EQ(reg.getComponent<Velocity>(e).dx, 4.0f);
    EXPECT_FLOAT_EQ(reg.getComponent<Velocity>(e).dy, 5.0f);
}

// ============================================================================
// 19. CV/Ref Normalization in Component IDs, Columns, and Each() Test
// ============================================================================

TEST(VoltECSTest, EachNormalizesCvRefQualifiers) {
    using namespace volt::tests::ecs_detail;

    static_assert(std::is_same_v<
                  decltype(std::declval<volt::Archetype>().get_column<const Position>()),
                  volt::ComponentColumn<Position>*>);
    static_assert(std::is_same_v<
                  decltype(std::declval<volt::Archetype>().get_column<const Position&>()),
                  volt::ComponentColumn<Position>*>);

    const volt::ComponentType base_id = volt::GetComponentType<Position>();
    EXPECT_EQ(volt::GetComponentType<const Position>(), base_id);
    EXPECT_EQ(volt::GetComponentType<volatile Position>(), base_id);
    EXPECT_EQ(volt::GetComponentType<Position&>(), base_id);
    EXPECT_EQ(volt::GetComponentType<const Position&>(), base_id);

    volt::Registry reg;
    volt::Entity e = reg.CreateEntity();
    reg.emplaceComponent<Position>(e, 1.0f, 2.0f);
    reg.emplaceComponent<Velocity>(e, 3.0f, 4.0f);

    const std::size_t arches_before = reg.archetype_count();
    EXPECT_TRUE(reg.hasComponent<const Position>(e));
    EXPECT_TRUE(reg.hasComponent<const Position&>(e));

    std::size_t seen = 0;
    reg.Each<const Position, Velocity>([&](const Position& p, Velocity& v) {
        v.dx += p.x;
        ++seen;
    });
    EXPECT_EQ(seen, 1u);
    EXPECT_FLOAT_EQ(reg.getComponent<Velocity>(e).dx, 4.0f);

    // Generic lambdas must still receive const Pos& for const queries.
    seen = 0;
    reg.Each<const Position>([&](auto& p) {
        static_assert(std::is_const_v<std::remove_reference_t<decltype(p)>>);
        EXPECT_FLOAT_EQ(p.x, 1.0f);
        ++seen;
    });
    EXPECT_EQ(seen, 1u);

    seen = 0;
    reg.Each<const Position&>([&](auto& p) {
        static_assert(std::is_const_v<std::remove_reference_t<decltype(p)>>);
        ++seen;
    });
    EXPECT_EQ(seen, 1u);

    // Mutable reference query must still mutate in place.
    reg.Each<Position&>([&](auto& p) {
        static_assert(!std::is_const_v<std::remove_reference_t<decltype(p)>>);
        p.x += 10.0f;
    });
    EXPECT_FLOAT_EQ(reg.getComponent<Position>(e).x, 11.0f);
    EXPECT_EQ(reg.archetype_count(), arches_before);
}

// ============================================================================
// 20. Query Cache Populates in Archetype Creation Order Test
// ============================================================================

TEST(VoltECSTest, QueryCacheUsesCreationOrder) {
    using namespace volt::tests::ecs_detail;

    volt::Registry reg;

    auto e1 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e1, 1.0f, 0.0f);

    auto e2 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e2, 2.0f, 0.0f);
    reg.emplaceComponent<Velocity>(e2, 0.0f, 0.0f);

    auto e3 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e3, 3.0f, 0.0f);
    reg.emplaceComponent<Health>(e3, 100, 100);

    auto e4 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e4, 4.0f, 0.0f);
    reg.emplaceComponent<Velocity>(e4, 0.0f, 0.0f);
    reg.emplaceComponent<Health>(e4, 100, 100);

    std::vector<float> order;
    reg.Each<const Position>([&](const Position& p) { order.push_back(p.x); });
    EXPECT_EQ(order.size(), 4u);
    if (order.size() == 4u) {
        EXPECT_FLOAT_EQ(order[0], 1.0f);
        EXPECT_FLOAT_EQ(order[1], 2.0f);
        EXPECT_FLOAT_EQ(order[2], 3.0f);
        EXPECT_FLOAT_EQ(order[3], 4.0f);
    }

    // A new matching archetype created after cache fill appends at the end.
    auto e5 = reg.CreateEntity();
    reg.emplaceComponent<Position>(e5, 5.0f, 0.0f);
    reg.emplaceComponent<Tag>(e5, "late");

    order.clear();
    reg.Each<const Position>([&](const Position& p) { order.push_back(p.x); });
    EXPECT_EQ(order.size(), 5u);
    if (order.size() == 5u) {
        EXPECT_FLOAT_EQ(order[4], 5.0f);
    }
}

// ============================================================================
// 21. Moved-From Registry Zeroes Counters Test
// ============================================================================

TEST(VoltECSTest, RegistryMoveZeroesSourceCounters) {
    using namespace volt::tests::ecs_detail;

    volt::Registry src;
    volt::Entity e0 = src.CreateEntity();
    src.emplaceComponent<Position>(e0, 10.0f, 20.0f);
    volt::Entity e1 = src.CreateEntity();
    src.emplaceComponent<Position>(e1, 30.0f, 40.0f);
    ASSERT_EQ(src.entity_count(), 2u);

    volt::Registry dst(std::move(src));
    EXPECT_EQ(dst.entity_count(), 2u);
    EXPECT_EQ(src.entity_count(), 0u);
    EXPECT_TRUE(dst.IsAlive(e0));
    EXPECT_TRUE(dst.IsAlive(e1));
    EXPECT_FALSE(src.IsAlive(e0));

    volt::Registry dst2;
    dst2 = std::move(dst);
    EXPECT_EQ(dst2.entity_count(), 2u);
    EXPECT_EQ(dst.entity_count(), 0u);

    float sum_x = 0.0f;
    dst2.Each<const Position>([&](const Position& p) { sum_x += p.x; });
    EXPECT_FLOAT_EQ(sum_x, 40.0f);

    // Source object stays usable with accurate counts after move.
    volt::Entity fresh = src.CreateEntity();
    EXPECT_TRUE(src.IsAlive(fresh));
    EXPECT_EQ(src.entity_count(), 1u);
}

namespace volt::tests {

inline int run_ecs_tests(int argc = 0, char** argv = nullptr) {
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

#ifdef VOLT_ECS_GTEST_MAIN

int main(int argc, char** argv) {
    return volt::tests::run_ecs_tests(argc, argv);
}

#endif
