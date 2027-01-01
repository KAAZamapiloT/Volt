#include <volt/ECS/Registry.hpp>

#include <iostream>
#include <string>
#include <vector>

struct Name {
    std::string value;
};

struct Position {
    float x = 0.0f;
    float y = 0.0f;
};

struct Velocity {
    float dx = 0.0f;
    float dy = 0.0f;
};

struct Health {
    int hp = 100;
};

int main() {
    volt::Registry world;

    auto spawn_actor = [&](std::string name, float x, float y, float dx, float dy, int hp) {
        volt::Entity e = world.CreateEntity();
        world.emplaceComponent<Name>(e, std::move(name));
        world.emplaceComponent<Position>(e, x, y);
        world.emplaceComponent<Velocity>(e, dx, dy);
        world.emplaceComponent<Health>(e, hp);
        return e;
    };

    // Actors share the {Name, Position, Velocity, Health} archetype.
    spawn_actor("Player", 0.0f, 0.0f, 1.0f, 0.5f, 100);
    spawn_actor("Goblin", 5.0f, 2.0f, -1.0f, 0.0f, 20);
    spawn_actor("Slime", 3.0f, 1.0f, 0.0f, -0.5f, 10);

    // Static prop lives in {Name, Position} — skipped by movement and damage systems.
    volt::Entity wall = world.CreateEntity();
    world.emplaceComponent<Name>(wall, "Wall");
    world.emplaceComponent<Position>(wall, 10.0f, 0.0f);

    std::cout << "Start: " << world.entity_count() << " entities, "
              << world.archetype_count() << " archetypes\n";

    std::vector<volt::Entity> to_destroy;

    for (int tick = 1; tick <= 3; ++tick) {
        std::cout << "\n--- Tick " << tick << " ---\n";

        // 1. Movement system
        world.Each<Position, Velocity>([](Position& pos, Velocity& vel) {
            pos.x += vel.dx;
            pos.y += vel.dy;
        });

        // 2. Hazard damage system: collect dead entities and destroy AFTER Each().
        to_destroy.clear();
        world.Each<Name, Health>([&](volt::Entity e, Name& name, Health& health) {
            health.hp -= 10;
            const auto& pos = world.getComponent<Position>(e);
            std::cout << "  " << name.value
                      << " pos=(" << pos.x << ", " << pos.y << ")"
                      << " hp=" << health.hp << "\n";
            if (health.hp <= 0) {
                to_destroy.push_back(e);
            }
        });

        for (volt::Entity e : to_destroy) {
            std::cout << "  -> " << world.getComponent<Name>(e).value << " defeated\n";
            world.DestroyEntity(e);
        }

        std::cout << "  Alive: " << world.entity_count()
                  << " | Wall pos=(" << world.getComponent<Position>(wall).x
                  << ", " << world.getComponent<Position>(wall).y << ")\n";
    }

    return 0;
}
