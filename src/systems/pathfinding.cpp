#include "systems/pathfinding.h"
#include "components/avoidobject.h"
#include "components/collision.h"
#include "ecs/query.h"
#include "glm/gtx/norm.hpp"
#include <math.h>

const float small_object_grid_size = 5000.0f;
const float small_object_max_size = 1000.0f;
static PathFindingSystem* path_finding_system;

static uint32_t hashPosition(glm::vec2 position)
{
    uint32_t x = std::floor(position.x / small_object_grid_size);
    uint32_t y = std::floor(position.y / small_object_grid_size);
    return x ^ (y << 16);
}

PathFindingSystem::PathFindingSystem()
{
    path_finding_system = this;
}

void PathFindingSystem::update(float delta)
{
    // Remove any entities that were destroyed or no longer have the required
    // components.
    auto is_stale = [](sp::ecs::Entity e)
    {
        return !bool(e) || !e.getComponent<AvoidObject>() || !e.getComponent<sp::Transform>();
    };
    big_entities.erase(std::remove_if(big_entities.begin(), big_entities.end(), is_stale), big_entities.end());
    for (auto& it : small_entities)
        it.second.erase(std::remove_if(it.second.begin(), it.second.end(), is_stale), it.second.end());

    for(auto [entity, dao] : sp::ecs::Query<DelayedAvoidObject>()) {
        dao.delay -= delta;
        if (dao.delay <= 0.0f) {
            entity.addComponent<AvoidObject>().setRange(dao.getRange());
            entity.removeComponent<DelayedAvoidObject>();
        }
    }

    // Update big and small object lists.
    for(auto [entity, ao, transform] : sp::ecs::Query<AvoidObject, sp::Transform>()) {
        switch(ao.state) {
        case AvoidObject::InternalState::New:
            if (ao.getRange() > small_object_max_size) {
                big_entities.push_back(entity);
                ao.state = AvoidObject::InternalState::BigEntity;
            } else {
                ao.setPositionHash(hashPosition(transform.getPosition()));
                small_entities[ao.getPositionHash()].push_back(entity);
                ao.state = AvoidObject::InternalState::SmallEntity;
            }
            break;
        case AvoidObject::InternalState::BigEntity:
            // The avoidance range might've changed since this entity was
            // classified.
            if (ao.getRange() <= small_object_max_size) {
                big_entities.erase(std::remove_if(big_entities.begin(), big_entities.end(), [oe=entity](sp::ecs::Entity e) { return e == oe; } ), big_entities.end());
                ao.getPositionHash() = hashPosition(transform.getPosition());
                small_entities[ao.getPositionHash()].push_back(entity);
                ao.state = AvoidObject::InternalState::SmallEntity;
            }
            break;
        case AvoidObject::InternalState::SmallEntity:
            // The avoidance range might've changed since this entity was
            // classified.
            if (ao.getRange() > small_object_max_size) {
                auto& so = small_entities[ao.getPositionHash()];
                so.erase(std::remove_if(so.begin(), so.end(), [oe=entity](sp::ecs::Entity e) { return e == oe; } ), so.end());
                big_entities.push_back(entity);
                ao.state = AvoidObject::InternalState::BigEntity;
            }
            else if (ao.getPositionHash() != hashPosition(transform.getPosition()))
            {
                auto& so = small_entities[ao.getPositionHash()];
                so.erase(std::remove_if(so.begin(), so.end(), [oe=entity](sp::ecs::Entity e) { return e == oe; } ), so.end());
                ao.setPositionHash(hashPosition(transform.getPosition()));
                small_entities[ao.getPositionHash()].push_back(entity);
            }
            break;
        }
    }
}


PathPlanner::PathPlanner()
{
}

void PathPlanner::plan(float my_radius, glm::vec2 start, glm::vec2 end)
{
    my_size = my_radius;

    // Keep avoiding an obstacle even when either an entity or its pathfinding
    // target are inside an obstacle's avoidance radius.
    auto visit_nearby = [&](glm::vec2 point, auto&& fn)
    {
        for (auto e : path_finding_system->big_entities) fn(e);

        int cx = std::floor(point.x / small_object_grid_size);
        int cy = std::floor(point.y / small_object_grid_size);

        for (int dx = -1; dx <= 1; dx++)
        {
            for (int dy = -1; dy <= 1; dy++)
            {
                auto it = path_finding_system->small_entities.find(hashPosition({(cx + dx) * small_object_grid_size, (cy + dy) * small_object_grid_size}));
                if (it == path_finding_system->small_entities.end()) continue;
                for (auto e : it->second) fn(e);
            }
        }
    };

    auto push_out_of_avoid = [&](glm::vec2 point)
    {
        for (int iteration = 0; iteration < 8; iteration++)
        {
            bool moved = false;

            visit_nearby(point, [&](sp::ecs::Entity e)
            {
                auto ao = e.getComponent<AvoidObject>();
                auto transform = e.getComponent<sp::Transform>();
                if (!ao || !transform)
                    return;
                float r = ao->getRange() + my_size + 1.0f;
                glm::vec2 center = transform->getPosition();
                glm::vec2 offset = point - center;
                float offset_length = glm::length(offset);
                if (offset_length < r)
                {
                    if (offset_length < 0.001f) offset = glm::vec2(1.0f, 0.0f);
                    else offset /= offset_length;
                    point = center + offset * r;
                    moved = true;
                }
            });

            if (!moved) break;
        }
        return point;
    };

    glm::vec2 planned_start = push_out_of_avoid(start);
    glm::vec2 planned_end = push_out_of_avoid(end);

    // If the pathfinding entity is in an avoidance radius, route to the nearest
    // safe point first, then plan the rest from there.
    if (glm::length2(planned_start - start) > 1.0f)
    {
        route.clear();
        int recursion_counter = 0;
        recursivePlan(planned_start, planned_end, recursion_counter);
        route.insert(route.begin(), planned_start);
        return;
    }

    // Replan ONLY when part of the current route is no longer clear.
    // Otherwise the route thrashes constantly.
    bool replan = route.size() == 0 || glm::length(route.back() - planned_end) > 2000;
    if (!replan)
    {
        route.back() = planned_end;

        glm::vec2 p0 = start;
        for (auto p1 : route)
        {
            glm::vec2 new_point{};
            if (checkToAvoid(p0, p1, new_point, nullptr, true))
            {
                replan = true;
                break;
            }
            p0 = p1;
        }
    }

    if (replan)
    {
        route.clear();
        int recursion_counter = 0;
        recursivePlan(start, planned_end, recursion_counter);
        route.push_back(planned_end);
    }

    // Discard waypoints that are already behind us.
    while (route.size() > 1)
    {
        glm::vec2 new_point{};
        if (checkToAvoid(start, route[1], new_point, nullptr, true)) break;
        route.erase(route.begin());
    }
}

void PathPlanner::clear()
{
    route.clear();
}

void PathPlanner::recursivePlan(glm::vec2 start, glm::vec2 end, int& recursion_counter)
{
    glm::vec2 new_point{};
    if (recursion_counter < 100 && checkToAvoid(start, end, new_point))
    {
        recursion_counter += 1;
        recursivePlan(start, new_point, recursion_counter);
        recursivePlan(new_point, end, recursion_counter);
    }else{
        route.push_back(end);
    }
}

bool PathPlanner::checkToAvoid(glm::vec2 start, glm::vec2 end, glm::vec2& new_point, glm::vec2* alt_point, bool strict)
{
    glm::vec2 start_end_diff = end - start;
    float start_end_length = glm::length(start_end_diff);
    if (start_end_length < 100.0f)
        return false;
    const glm::vec2 dir = start_end_diff / start_end_length;

    auto contains = [&](glm::vec2 point, sp::ecs::Entity e)
    {
        auto ao = e.getComponent<AvoidObject>();
        auto transform = e.getComponent<sp::Transform>();
        if (!ao || !transform) return false;
        float r = ao->getRange() + my_size;
        return glm::length2(point - transform->getPosition()) < r * r;
    };

    sp::ecs::Entity avoid_object;
    bool avoid_is_big = false;
    float first_avoid_t = start_end_length;
    glm::vec2 first_avoid_q{};
    float first_avoid_radius = 0.0f;

    // Consider the path around a given entity.
    auto consider = [&](sp::ecs::Entity e, bool is_big)
    {
        auto ao = e.getComponent<AvoidObject>();
        auto transform = e.getComponent<sp::Transform>();
        if (!ao || !transform) return;

        const glm::vec2 position = transform->getPosition();
        const float radius = ao->getRange() + my_size;
        const float radius2 = radius * radius;

        // Skip if an endpoint's already in the effective radius.
        if (!strict
            && (glm::length2(start - position) < radius2
            || glm::length2(end - position) < radius2))
            return;

        // Clamp to segment.
        float t = glm::clamp(
            glm::dot(start_end_diff, position - start) / start_end_length,
            0.0f, start_end_length
        );
        glm::vec2 q = start + dir * t;
        if (glm::length2(q - position) >= radius2) return;

        if (t < first_avoid_t)
        {
            avoid_object = e;
            avoid_is_big = is_big;
            first_avoid_t = t;
            first_avoid_q = q;
            first_avoid_radius = radius;
        }
    };

    // Consider large-entity pathfinding.
    for (auto e : path_finding_system->big_entities) consider(e, true);

    {
        // Bresenham's line algorithm
        int x1 = std::floor(start.x / small_object_grid_size);
        int y1 = std::floor(start.y / small_object_grid_size);
        int x2 = std::floor(end.x / small_object_grid_size);
        int y2 = std::floor(end.y / small_object_grid_size);

        const bool steep = abs(y2 - y1) > abs(x2 - x1);
        if (steep)
        {
            std::swap(x1, y1);
            std::swap(x2, y2);
        }

        if (x1 > x2)
        {
            std::swap(x1, x2);
            std::swap(y1, y2);
        }

        const int dx = x2 - x1;
        const int dy = abs(y2 - y1);

        int error = dx / 2;
        const int ystep = (y1 < y2) ? 1 : -1;
        int y = y1;

        for (int x = x1; x <= x2; x++)
        {
            uint32_t hash;
            if (steep)
                hash = hashPosition({y * small_object_grid_size, x * small_object_grid_size});
            else
                hash = hashPosition({x * small_object_grid_size, y * small_object_grid_size});

            // Consider small-entity pathfinding.
            for (auto e : path_finding_system->small_entities[hash])
                consider(e, false);

            error -= dy;
            if (error < 0)
            {
                y += ystep;
                error += dx;
            }
        }
    }

    if (!avoid_object) return false;

    glm::vec2 position;
    float radius = first_avoid_radius;
    glm::vec2 q = first_avoid_q;

    // Group overlapping large obstacles and avoid as a single obstacle.
    if (avoid_is_big)
    {
        std::vector<sp::ecs::Entity> cluster;
        cluster.push_back(avoid_object);
        bool changed = true;
        while (changed)
        {
            changed = false;
            for (auto e : path_finding_system->big_entities)
            {
                if (std::find(cluster.begin(), cluster.end(), e) != cluster.end()) continue;
                if (contains(start, e) || contains(end, e)) continue;

                auto ao = e.getComponent<AvoidObject>();
                auto transform = e.getComponent<sp::Transform>();
                if (!ao || !transform) continue;

                for (auto other : cluster)
                {
                    auto other_ao = other.getComponent<AvoidObject>();
                    auto other_transform = other.getComponent<sp::Transform>();
                    if (!other_ao || !other_transform) continue;

                    float overlap = ao->getRange() + other_ao->getRange();
                    if (glm::length2(transform->getPosition() - other_transform->getPosition()) < overlap * overlap)
                    {
                        cluster.push_back(e);
                        changed = true;
                        break;
                    }
                }
            }
        }

        float min_x = 1e30f;
        float max_x = -1e30f;
        float min_y = 1e30f;
        float max_y = -1e30f;
        for (auto e : cluster)
        {
            auto ao = e.getComponent<AvoidObject>();
            auto transform = e.getComponent<sp::Transform>();
            if (!ao || !transform) continue;

            glm::vec2 p = transform->getPosition();
            min_x = std::min(min_x, p.x - ao->getRange());
            max_x = std::max(max_x, p.x + ao->getRange());
            min_y = std::min(min_y, p.y - ao->getRange());
            max_y = std::max(max_y, p.y + ao->getRange());
        }
        position = glm::vec2((min_x + max_x) * 0.5f, (min_y + max_y) * 0.5f);

        float merged_radius = 0.0f;
        for (auto e : cluster)
        {
            auto ao = e.getComponent<AvoidObject>();
            auto transform = e.getComponent<sp::Transform>();
            if (!ao || !transform) continue;

            merged_radius = std::max(merged_radius, glm::length(transform->getPosition() - position) + ao->getRange());
        }
        radius = merged_radius + my_size;

        float t = glm::clamp(glm::dot(start_end_diff, position - start) / start_end_length, 0.0f, start_end_length);
        q = start + dir * t;
    }
    else position = avoid_object.getComponent<sp::Transform>()->getPosition();

    glm::vec2 normal;
    if (glm::length2(q - position) > 0.0001f) normal = glm::normalize(q - position);
    else normal = glm::vec2(-dir.y, dir.x);

    auto point_clear = [&](glm::vec2 point)
    {
        auto test = [&](sp::ecs::Entity e)
        {
            auto ao = e.getComponent<AvoidObject>();
            auto transform = e.getComponent<sp::Transform>();
            if (!ao || !transform) return false;

            float r = (ao->getRange() + my_size) * 1.05f;
            return glm::length2(point - transform->getPosition()) < r * r;
        };

        for (auto e : path_finding_system->big_entities)
            if (test(e)) return false;

        int cx = std::floor(point.x / small_object_grid_size);
        int cy = std::floor(point.y / small_object_grid_size);
        for (int dx = -1; dx <= 1; dx++)
        {
            for (int dy = -1; dy <= 1; dy++)
            {
                auto it = path_finding_system->small_entities.find(hashPosition({(cx + dx) * small_object_grid_size, (cy + dy) * small_object_grid_size}));
                if (it == path_finding_system->small_entities.end()) continue;

                for (auto e : it->second) if (test(e)) return false;
            }
        }
        return true;
    };

    // Add 20% clearance regardless of route.
    float detour = radius * 1.2f;
    glm::vec2 side_a{};
    glm::vec2 side_b{};
    bool clear_a = false;
    bool clear_b = false;

    // Cap decision-making to 5 attempts.
    for (int attempt = 0; attempt < 5; attempt++)
    {
        side_a = position + normal * detour;
        side_b = position - normal * detour;
        clear_a = point_clear(side_a);
        clear_b = point_clear(side_b);
        if (clear_a || clear_b) break;
        detour *= 1.5f;
    }

    if (clear_a && clear_b)
    {
        if (glm::length2(start - side_a) + glm::length2(end - side_a) <= glm::length2(start - side_b) + glm::length2(end - side_b))
        {
            new_point = side_a;
            if (alt_point) *alt_point = side_b;
        }
        else
        {
            new_point = side_b;
            if (alt_point) *alt_point = side_a;
        }
    }
    else if (clear_a)
    {
        new_point = side_a;
        if (alt_point) *alt_point = side_b;
    }
    else if (clear_b)
    {
        new_point = side_b;
        if (alt_point) *alt_point = side_a;
    }
    else
    {
        new_point = side_a;
        if (alt_point) *alt_point = side_b;
    }

    return true;
}
