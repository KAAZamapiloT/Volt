#pragma once

#include <volt/types/EngineTypes.hpp>
#include <volt/ECS/Entity.hpp>
#include <volt/ECS/Component.hpp>
#include <cassert>
#include <memory>
#include <unordered_map>
#include <vector>
#include <type_traits>
namespace volt {

class Archetype; // Forward declaration


/// <summary>
///  stores a pointer to Archetype and it will be used to know which archetype an entity belongs to in the array of archetypes
///  row index of array
///  genreration is to know how many times the entity has been destroyed and recreated
/// A nullptr means entity is dead
/// </summary>
///
struct EntityRecord {
    Archetype* archetype = nullptr;
    u32 row = 0;
    u32 generation = 0;
};


/* a componenet colum stores lists od componets */
/// <summary>
/// an interface of a component column
/// move row to -> make a row move to a destiantion column
/// swap pop -> swap a row
/// size -> return size of coloumn
/// </summary>
class IComponentColumn {
public:
    virtual ~IComponentColumn() = default;
    virtual void move_row_to(usize src_row, IComponentColumn* dest_col) = 0;
    virtual void swap_pop(usize row) = 0;
    virtual usize size() const noexcept = 0;
    [[nodiscard]] virtual std::unique_ptr<IComponentColumn> create_empty() const = 0;
};



/// <summary>
/// a class which implementes interface of componente column
///  data -> storage of components of type T
///
/// </summary>
/// <typeparam name="T"></typeparam>
template<typename T>
class ComponentColumn : public IComponentColumn {
public:
    std::vector<T> data;

    void move_row_to(usize src_row, IComponentColumn* dest_col) override {
        assert(src_row < data.size());
        auto* dest = static_cast<ComponentColumn<T>*>(dest_col);
        dest->data.push_back(std::move(data[src_row]));
    }

    void swap_pop(usize row) override {
        assert(row < data.size());
        if (row + 1 < data.size()) {
            data[row] = std::move(data.back());
        }
        data.pop_back();
    }

    usize size() const noexcept override {
        return data.size();
    }

    [[nodiscard]] std::unique_ptr<IComponentColumn> create_empty() const override {
        return std::make_unique<ComponentColumn<T>>();
    }
};




/// <summary>
/// Archtype stores -> component masks -> aggerigration of diffrent type of componets -> has a fixed signature
/// entites->stores entites belonging to particular Archetype
/// type to column -> amps a type to column that is index of that component type
/// columns -> stores index of a compoentne column
/// </summary>
class Archetype {
public:
    ComponentMask mask{};
    std::vector<Entity> entities;
    std::vector<std::unique_ptr<IComponentColumn>> columns;
    std::unordered_map<ComponentType, usize> type_to_column;

    explicit Archetype(const ComponentMask& m = {}) : mask(m) {}

    [[nodiscard]] usize size() const noexcept {
        return entities.size();
    }

    [[nodiscard]] bool empty() const noexcept {
        return entities.empty();
    }

    [[nodiscard]] const ComponentMask& get_mask() const noexcept {
        return mask;
    }

    template<typename T>
    void register_column() {
        using raw=std::remove_cvref_t<T>;
        ComponentType type = GetComponentType<raw>();
        if (!type_to_column.contains(type)) {
            type_to_column[type] = columns.size();
            columns.push_back(std::make_unique<ComponentColumn<raw>>());
        }
    }

    template<typename T>
    ComponentColumn<std::remove_cvref_t<T>>* get_column() {
        static_assert(!std::is_same_v<T, bool>,
                      "bool is not supported as a Volt ECS component (std::vector<bool> proxy)");
        using raw = std::remove_cvref_t<T>;
        ComponentType type = GetComponentType<raw>();
        auto it = type_to_column.find(type);
        if (it == type_to_column.end()) return nullptr;
        return static_cast<ComponentColumn<raw>*>(columns[it->second].get());
    }

    IComponentColumn* get_column_by_type(ComponentType type) {
        auto it = type_to_column.find(type);
        if (it == type_to_column.end()) return nullptr;
        return columns[it->second].get();
    }

    usize add_entity(Entity e) {
        entities.push_back(e);
        return entities.size() - 1;
    }


    Entity remove_entity(usize row) {
        assert(row < entities.size());
        for (auto& col : columns) {
            col->swap_pop(row);
        }

        Entity swapped = NullEntity;
        if (row + 1 < entities.size()) {
            entities[row] = entities.back();
            swapped = entities[row];
        }
        entities.pop_back();
        return swapped;
    }
};

} // namespace volt
