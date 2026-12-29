#undef NDEBUG   // keep asserts on
#include "volt/DB/Domain.hpp"   // adjust to your path
#include <cassert>
#include <cstdio>

using namespace volt;

struct Player { float x, vx; };
struct Bullet { float x, vx; };
struct Wall   { float x; };

template<class T>
concept Movable = requires(T t) { t.x; t.vx; };

int main() {
    SlotMap<Player> players{1};   // 1 row = 1024 slots
    SlotMap<Bullet> bullets{1};
    SlotMap<Wall>   walls{1};
    Domain world{players, bullets, walls};

    handle p = players.create(0.f, 1.f);
    handle b = bullets.create(0.f, 10.f);
    handle w = walls.create(5.f);

    world.each([](Movable auto& e) { e.x += e.vx; });

    assert(players.get(p).x == 1.f);
    assert(bullets.get(b).x == 10.f);
    assert(walls.get(w).x == 5.f);        // walls are skipped

    assert(bullets.destroy(b));
    assert(!bullets.try_get(b));          // dead handle

    int visited = 0;
    world.each([&](Movable auto&) { ++visited; });
    assert(visited == 1);                 // only the player

    handle b2 = bullets.create(0.f, 2.f);
    assert(b2.index == b.index);          // slot reused
    assert(b2.gen != b.gen);
    assert(!bullets.try_get(b));          // old handle still dead

    std::puts("all passed");
}
