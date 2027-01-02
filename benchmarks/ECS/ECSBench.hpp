#pragma once

#include <BenchmarkHarness.hpp>
#include <volt/ECS/Registry.hpp>
#include <volt/ECS/CommandBuffer.hpp>

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

namespace volt::bench::ecs_detail {

struct Pos {
    float x = 0.0f;
    float y = 0.0f;
};

struct Vel {
    float dx = 0.0f;
    float dy = 0.0f;
};

struct Health {
    int hp = 100;
};

struct ActorAoS {
    float x = 0.0f;
    float y = 0.0f;
    float dx = 0.0f;
    float dy = 0.0f;
};

template<std::size_t N>
struct LowTag {
    int v = static_cast<int>(N);
};

template<std::size_t N>
struct HighTag {
    int v = static_cast<int>(N);
};

template<std::size_t... Is>
void register_high_tag_ids(std::index_sequence<Is...>) {
    (static_cast<void>(volt::GetComponentType<HighTag<Is>>()), ...);
}

// Populate N non-matching archetypes (one distinct tag per archetype, starting at Offset).
template<template<std::size_t> class TagT, std::size_t Offset = 0, std::size_t... Is>
void add_decoy_archetypes(volt::Registry& reg, std::index_sequence<Is...>) {
    ([&]() {
        volt::Entity e = reg.CreateEntity();
        reg.emplaceComponent<TagT<Offset + Is>>(e, static_cast<int>(Offset + Is));
    }(), ...);
}

inline std::uint64_t hash_pos_pair(float x, float y) {
    const std::int64_t xi = static_cast<std::int64_t>(x * 100.0f);
    const std::int64_t yi = static_cast<std::int64_t>(y * 100.0f);
    return static_cast<std::uint64_t>(xi * 31 + yi);
}

} // namespace volt::bench::ecs_detail

namespace volt::bench {

inline void run_ecs_benchmarks() {
    using namespace ecs_detail;
    auto& suite = BenchmarkSuite::instance();

    // ------------------------------------------------------------------------
    // 1. Hot Iteration: AoS std::vector vs volt::Registry::Each (50K entities)
    // ------------------------------------------------------------------------
    {
        constexpr std::size_t ENTITIES = 50'000;
        constexpr std::size_t TICKS = 10;
        constexpr std::size_t OPS = ENTITIES * TICKS;
        constexpr std::size_t BYTES_PER_OP = sizeof(Pos) + sizeof(Vel);

        std::vector<ActorAoS> aos;
        aos.reserve(ENTITIES);
        volt::Registry reg;

        for (std::size_t i = 0; i < ENTITIES; ++i) {
            const float fx = static_cast<float>(i % 1000);
            const float fy = static_cast<float>(i % 500);
            const float dx = 1.0f;
            const float dy = 0.5f;
            aos.push_back(ActorAoS{ fx, fy, dx, dy });

            volt::Entity e = reg.CreateEntity();
            reg.emplaceComponent<Pos>(e, fx, fy);
            reg.emplaceComponent<Vel>(e, dx, dy);
        }

        suite.measure(
            "ECS (50K Iterate)",
            "std::vector<ActorAoS> (baseline)",
            "Contiguous 16-byte structs; 50K entities x 10 ticks",
            OPS,
            BYTES_PER_OP,
            [&]() -> std::uint64_t {
                std::uint64_t checksum = 0;
                for (std::size_t t = 0; t < TICKS; ++t) {
                    for (auto& a : aos) {
                        a.x += a.dx;
                        a.y += a.dy;
                        checksum += hash_pos_pair(a.x, a.y);
                    }
                }
                return checksum;
            });

        suite.measure(
            "ECS (50K Iterate)",
            "volt::Registry::Each<Pos, Vel>",
            "Single matching archetype; SoA Pos/Vel columns x 10 ticks",
            OPS,
            BYTES_PER_OP,
            [&]() -> std::uint64_t {
                std::uint64_t checksum = 0;
                for (std::size_t t = 0; t < TICKS; ++t) {
                    reg.Each<Pos, Vel>([&](Pos& p, Vel& v) {
                        p.x += v.dx;
                        p.y += v.dy;
                        checksum += hash_pos_pair(p.x, p.y);
                    });
                }
                return checksum;
            });
    }

    // ------------------------------------------------------------------------
    // 2. Archetype Rescan Cost: 2 matching vs 34 archetypes (32 non-matching)
    //    (Measures current Each() rescan overhead — baseline for query caching)
    // ------------------------------------------------------------------------
    {
        constexpr std::size_t MATCHING_ENTITIES = 256;
        constexpr std::size_t QUERIES = 2'000;

        auto make_matching_world = []() {
            volt::Registry reg;
            for (std::size_t i = 0; i < MATCHING_ENTITIES / 2; ++i) {
                volt::Entity e = reg.CreateEntity();
                reg.emplaceComponent<Pos>(e, static_cast<float>(i), 0.0f);
                reg.emplaceComponent<Vel>(e, 1.0f, 1.0f);
            }
            for (std::size_t i = 0; i < MATCHING_ENTITIES / 2; ++i) {
                volt::Entity e = reg.CreateEntity();
                reg.emplaceComponent<Pos>(e, static_cast<float>(i), 1.0f);
                reg.emplaceComponent<Vel>(e, 1.0f, 1.0f);
                reg.emplaceComponent<Health>(e, 100);
            }
            return reg;
        };

        volt::Registry clean_reg = make_matching_world();

        volt::Registry low_reg = make_matching_world();
        add_decoy_archetypes<LowTag>(low_reg, std::make_index_sequence<32>{});

        // Register 520 HighTag IDs so HighTag<488..519> live past bit 512 (buckets 8-9).
        register_high_tag_ids(std::make_index_sequence<520>{});
        volt::Registry high_reg = make_matching_world();
        add_decoy_archetypes<HighTag, 488>(high_reg, std::make_index_sequence<32>{});

        suite.measure(
            "ECS (Query Scan, 2K calls)",
            "2 matching archetypes (baseline)",
            "256 matching entities across 2 archetypes; no decoys",
            QUERIES,
            0,
            [&]() -> std::uint64_t {
                std::uint64_t checksum = 0;
                for (std::size_t q = 0; q < QUERIES; ++q) {
                    clean_reg.Each<Pos, Vel>([&](Pos& p, Vel& v) {
                        p.x += v.dx;
                        checksum += static_cast<std::uint64_t>(p.x);
                    });
                }
                return checksum;
            });

        suite.measure(
            "ECS (Query Scan, 2K calls)",
            "32 decoy archetypes (1-bucket mask)",
            "Same 256 matching entities + 32 non-matching LowTag archetypes",
            QUERIES,
            0,
            [&]() -> std::uint64_t {
                std::uint64_t checksum = 0;
                for (std::size_t q = 0; q < QUERIES; ++q) {
                    low_reg.Each<Pos, Vel>([&](Pos& p, Vel& v) {
                        p.x += v.dx;
                        checksum += static_cast<std::uint64_t>(p.x);
                    });
                }
                return checksum;
            });

        suite.measure(
            "ECS (Query Scan, 2K calls)",
            "32 decoy archetypes (9-bucket mask)",
            "Same 256 matching entities + 32 HighTag archetypes (>512 IDs)",
            QUERIES,
            0,
            [&]() -> std::uint64_t {
                std::uint64_t checksum = 0;
                for (std::size_t q = 0; q < QUERIES; ++q) {
                    high_reg.Each<Pos, Vel>([&](Pos& p, Vel& v) {
                        p.x += v.dx;
                        checksum += static_cast<std::uint64_t>(p.x);
                    });
                }
                return checksum;
            });
    }

    // ------------------------------------------------------------------------
    // 3. Structural Lifecycle: unordered_map vs volt::Registry (10K spawn+kill)
    // ------------------------------------------------------------------------
    {
        constexpr std::size_t N = 10'000;
        constexpr std::size_t BYTES_PER_OP = sizeof(ActorAoS);

        suite.measure(
            "ECS (10K Spawn+Destroy)",
            "std::unordered_map<u32, ActorAoS> (baseline)",
            "Insert 10K entries, read back, erase all 10K",
            N,
            BYTES_PER_OP,
            [&]() -> std::uint64_t {
                std::unordered_map<u32, ActorAoS> map;
                map.reserve(N);
                std::uint64_t checksum = 0;
                for (std::size_t i = 0; i < N; ++i) {
                    const u32 id = static_cast<u32>(i);
                    map[id] = ActorAoS{ static_cast<float>(i), 1.0f, 2.0f, 3.0f };
                }
                for (std::size_t i = 0; i < N; ++i) {
                    const u32 id = static_cast<u32>(i);
                    const auto& a = map[id];
                    checksum += hash_pos_pair(a.x, a.y);
                    map.erase(id);
                }
                return checksum;
            });

        suite.measure(
            "ECS (10K Spawn+Destroy)",
            "volt::Registry (create+emplace+destroy)",
            "Create 10K, emplace Pos+Vel, read back, destroy all 10K",
            N,
            BYTES_PER_OP,
            [&]() -> std::uint64_t {
                volt::Registry reg;
                std::vector<volt::Entity> ids;
                ids.reserve(N);
                std::uint64_t checksum = 0;
                for (std::size_t i = 0; i < N; ++i) {
                    volt::Entity e = reg.CreateEntity();
                    reg.emplaceComponent<Pos>(e, static_cast<float>(i), 1.0f);
                    reg.emplaceComponent<Vel>(e, 2.0f, 3.0f);
                    ids.push_back(e);
                }
                for (volt::Entity e : ids) {
                    const auto& p = reg.getComponent<Pos>(e);
                    checksum += hash_pos_pair(p.x, p.y);
                    reg.DestroyEntity(e);
                }
                return checksum;
            });
    }

    // ------------------------------------------------------------------------
    // 4. Deferred Structural Ops: std::vector<Entity> vs volt::CommandBuffer
    //    (10K add Vel + 10K remove Vel = 20K deferred ops per rep)
    // ------------------------------------------------------------------------
    {
        constexpr std::size_t N = 10'000;
        constexpr std::size_t OPS = N * 2;

        volt::Registry vec_reg;
        volt::Registry cb_reused_reg;
        volt::Registry cb_fresh_reg;
        for (std::size_t i = 0; i < N; ++i) {
            const float fx = static_cast<float>(i);
            volt::Entity e0 = vec_reg.CreateEntity();
            vec_reg.emplaceComponent<Pos>(e0, fx, 1.0f);

            volt::Entity e1 = cb_reused_reg.CreateEntity();
            cb_reused_reg.emplaceComponent<Pos>(e1, fx, 1.0f);

            volt::Entity e2 = cb_fresh_reg.CreateEntity();
            cb_fresh_reg.emplaceComponent<Pos>(e2, fx, 1.0f);
        }

        std::vector<volt::Entity> pending;
        pending.reserve(N);

        suite.measure(
            "ECS (10K Deferred Add+Remove)",
            "std::vector<Entity> + direct (baseline)",
            "Collect 10K in Each, emplace Vel, collect 10K, remove Vel",
            OPS,
            sizeof(Vel),
            [&]() -> std::uint64_t {
                std::uint64_t checksum = 0;
                pending.clear();
                vec_reg.Each<Pos>([&](volt::Entity e, Pos& p) {
                    pending.push_back(e);
                    checksum += static_cast<std::uint64_t>(p.x);
                });
                for (volt::Entity e : pending) {
                    vec_reg.emplaceComponent<Vel>(e, 1.0f, 2.0f);
                }

                pending.clear();
                vec_reg.Each<Pos, Vel>([&](volt::Entity e, Pos&, Vel& v) {
                    pending.push_back(e);
                    checksum += static_cast<std::uint64_t>(v.dx);
                });
                for (volt::Entity e : pending) {
                    vec_reg.removeComponent<Vel>(e);
                }
                return checksum;
            });

        volt::CommandBuffer reused_cb;

        suite.measure(
            "ECS (10K Deferred Add+Remove)",
            "volt::CommandBuffer (reused)",
            "Double-buffered cb.add/remove + flush across reps",
            OPS,
            sizeof(Vel),
            [&]() -> std::uint64_t {
                std::uint64_t checksum = 0;
                cb_reused_reg.Each<Pos>([&](volt::Entity e, Pos& p) {
                    reused_cb.add<Vel>(e, Vel{ 1.0f, 2.0f });
                    checksum += static_cast<std::uint64_t>(p.x);
                });
                reused_cb.flush(cb_reused_reg);

                cb_reused_reg.Each<Pos, Vel>([&](volt::Entity e, Pos&, Vel& v) {
                    reused_cb.remove<Vel>(e);
                    checksum += static_cast<std::uint64_t>(v.dx);
                });
                reused_cb.flush(cb_reused_reg);
                return checksum;
            });

        suite.measure(
            "ECS (10K Deferred Add+Remove)",
            "volt::CommandBuffer (fresh per rep)",
            "New CommandBuffer each rep (no vector capacity reuse)",
            OPS,
            sizeof(Vel),
            [&]() -> std::uint64_t {
                std::uint64_t checksum = 0;
                volt::CommandBuffer fresh_cb;
                cb_fresh_reg.Each<Pos>([&](volt::Entity e, Pos& p) {
                    fresh_cb.add<Vel>(e, Vel{ 1.0f, 2.0f });
                    checksum += static_cast<std::uint64_t>(p.x);
                });
                fresh_cb.flush(cb_fresh_reg);

                cb_fresh_reg.Each<Pos, Vel>([&](volt::Entity e, Pos&, Vel& v) {
                    fresh_cb.remove<Vel>(e);
                    checksum += static_cast<std::uint64_t>(v.dx);
                });
                fresh_cb.flush(cb_fresh_reg);
                return checksum;
            });
    }

    // ------------------------------------------------------------------------
    // 5. Archetype Ping-Pong: 1-bucket vs 9-bucket DynamicBitMap migrations
    //    (10K add Vel + 10K remove Vel = 20K migrations per rep)
    // ------------------------------------------------------------------------
    {
        constexpr std::size_t N = 10'000;
        constexpr std::size_t OPS = N * 2;

        register_high_tag_ids(std::make_index_sequence<520>{});

        volt::Registry low_reg;
        volt::Registry high_reg;
        std::vector<volt::Entity> low_ids;
        std::vector<volt::Entity> high_ids;
        low_ids.reserve(N);
        high_ids.reserve(N);

        for (std::size_t i = 0; i < N; ++i) {
            const float fx = static_cast<float>(i);
            volt::Entity e0 = low_reg.CreateEntity();
            low_reg.emplaceComponent<Pos>(e0, fx, 1.0f);
            low_ids.push_back(e0);

            volt::Entity e1 = high_reg.CreateEntity();
            high_reg.emplaceComponent<Pos>(e1, fx, 1.0f);
            high_reg.emplaceComponent<HighTag<519>>(e1, static_cast<int>(i));
            high_ids.push_back(e1);
        }

        suite.measure(
            "ECS (10K Archetype Ping-Pong)",
            "1-bucket masks (baseline)",
            "Direct emplace+remove Vel on 10K {Pos} entities",
            OPS,
            sizeof(Pos) + sizeof(Vel),
            [&]() -> std::uint64_t {
                std::uint64_t checksum = 0;
                for (volt::Entity e : low_ids) {
                    auto& v = low_reg.emplaceComponent<Vel>(e, 1.0f, 2.0f);
                    checksum += static_cast<std::uint64_t>(v.dx);
                }
                for (volt::Entity e : low_ids) {
                    low_reg.removeComponent<Vel>(e);
                }
                return checksum;
            });

        suite.measure(
            "ECS (10K Archetype Ping-Pong)",
            "9-bucket masks (HighTag>512)",
            "Direct emplace+remove Vel on 10K {Pos, HighTag<519>} entities",
            OPS,
            sizeof(Pos) + sizeof(Vel),
            [&]() -> std::uint64_t {
                std::uint64_t checksum = 0;
                for (volt::Entity e : high_ids) {
                    auto& v = high_reg.emplaceComponent<Vel>(e, 1.0f, 2.0f);
                    checksum += static_cast<std::uint64_t>(v.dx);
                }
                for (volt::Entity e : high_ids) {
                    high_reg.removeComponent<Vel>(e);
                }
                return checksum;
            });
    }
}

} // namespace volt::bench
