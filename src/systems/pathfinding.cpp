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
                ao.position_hash = hashPosition(transform.getPosition());
                small_entities[ao.position_hash].push_back(entity);
                ao.state = AvoidObject::InternalState::SmallEntity;
            }
            break;
        case AvoidObject::InternalState::BigEntity:
            // The avoidance range might've changed since this entity was
            // classified.
            if (ao.range <= small_object_max_size) {
                big_entities.erase(std::remove_if(big_entities.begin(), big_entities.end(), [oe=entity](sp::ecs::Entity e) { return e == oe; } ), big_entities.end());
                ao.position_hash = hashPosition(transform.getPosition());
                small_entities[ao.position_hash].push_back(entity);
                ao.state = AvoidObject::InternalState::SmallEntity;
            }
            break;
        case AvoidObject::InternalState::SmallEntity:
            // The avoidance range might've changed since this entity was
            // classified.
            if (ao.range > small_object_max_size) {
                auto& so = small_entities[ao.position_hash];
                so.erase(std::remove_if(so.begin(), so.end(), [oe=entity](sp::ecs::Entity e) { return e == oe; } ), so.end());
                big_entities.push_back(entity);
                ao.state = AvoidObject::InternalState::BigEntity;
            } else if (ao.position_hash != hashPosition(transform.getPosition())) {
                auto& so = small_entities[ao.position_hash];
                so.erase(std::remove_if(so.begin(), so.end(), [oe=entity](sp::ecs::Entity e) { return e == oe; } ), so.end());
                ao.position_hash = hashPosition(transform.getPosition());
                small_entities[ao.position_hash].push_back(entity);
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

    if (route.size() == 0 || glm::length(route.back() - end) > 2000)
    {
        route.clear();
        int recursion_counter = 0;
        recursivePlan(start, end, recursion_counter);
        route.push_back(end);

        insert_idx = 0;
        remove_idx = 1;
        remove_idx2 = 1;
    }else{
        route.back() = end;

        glm::vec2 p0 = start;
        if (insert_idx < route.size())
        {
            if (insert_idx > 0)
                p0 = route[insert_idx - 1];
            glm::vec2 p1 = route[insert_idx];

            glm::vec2 new_point{};
            if (checkToAvoid(p0, p1, new_point))
            {
                route.insert(route.begin() + insert_idx, new_point);
            }
            insert_idx++;
        }else if (remove_idx < route.size())
        {
            if (remove_idx > 1)
                p0 = route[remove_idx - 2];
            glm::vec2 p1 = route[remove_idx];
            glm::vec2 new_position{};
            glm::vec2 alt_position{};
            if (!checkToAvoid(p0, p1, new_position, &alt_position))
            {
                route.erase(route.begin() + remove_idx - 1);
            }else{
                if (glm::length2(route[remove_idx-1] - new_position) > 200.0f*200.0f && glm::length2(route[remove_idx-1] - alt_position) > 200.0f * 200.0f)
                    route[remove_idx-1] = new_position;
                remove_idx++;
            }
        }else if (remove_idx2 < route.size())
        {
            glm::vec2 new_point{};
            glm::vec2 p1 = route[remove_idx2];
            if (!checkToAvoid(p0, p1, new_point))
            {
                route.erase(route.begin(), route.begin() + remove_idx2);
            }else{
                remove_idx2++;
            }
        }else{
            insert_idx = 0;
            remove_idx = 1;
            remove_idx2 = 1;
        }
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

bool PathPlanner::checkToAvoid(glm::vec2 start, glm::vec2 end, glm::vec2& new_point, glm::vec2* alt_point)
{
    glm::vec2 start_end_diff = end - start;
    float start_end_length = glm::length(start_end_diff);
    if (start_end_length < 100.0f)
        return false;
    const glm::vec2 dir = start_end_diff / start_end_length;

    float first_avoid_f = start_end_length;
    float first_avoid_radius = 0.0f;
    sp::ecs::Entity avoid_object;
    glm::vec2 first_avoid_q{};

    auto consider = [&](sp::ecs::Entity e)
    {
        auto ao = e.getComponent<AvoidObject>();
        auto transform = e.getComponent<sp::Transform>();
        if (!ao || !transform) return;

        glm::vec2 position = transform->getPosition();
        float avoid_radius = ao->range + my_size;
        float radius = avoid_radius;

        // If the endpoint's already inside the avoidance radius, use the
        // physics body radius as a fallback.
        if (glm::length2(start - position) < avoid_radius * avoid_radius
            || glm::length2(end - position) < avoid_radius * avoid_radius)
        {
            if (auto physics = e.getComponent<sp::Physics>())
                radius = std::max(physics->getSize().x, physics->getSize().y) + my_size;

            if (glm::length2(start - position) < radius * radius
                || glm::length2(end - position) < radius * radius)
                return;
        }

        float radius2 = radius * radius;

        // Clamp to the closest point on this segment.
        float t = glm::clamp(
            glm::dot(start_end_diff, position - start) / start_end_length,
            0.0f, start_end_length
        );
        glm::vec2 q = start + dir * t;
        if (glm::length2(q - position) >= radius2) return;

        if (t < first_avoid_f)
        {
            avoid_object = e;
            first_avoid_f = t;
            first_avoid_q = q;
            first_avoid_radius = radius;
        }
    };

    // Consider large-entity pathfinding.
    for (auto e : path_finding_system->big_entities) consider(e);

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
            for (auto e : path_finding_system->small_entities[hash]) consider(e);

            error -= dy;
            if (error < 0)
            {
                y += ystep;
                error += dx;
            }
        }
    }

    if (!avoid_object) return false;

    auto transform = avoid_object.getComponent<sp::Transform>();
    glm::vec2 position = transform->getPosition();

    // Pick the shortest detour route.
    glm::vec2 to_q = first_avoid_q - position;
    glm::vec2 normal;
    if (glm::length2(to_q) > 0.0001f) normal = glm::normalize(to_q);
    else normal = glm::vec2(-dir.y, dir.x);

    // Add 20% clearance regardless of route.
    const float detour = first_avoid_radius * 1.2f;
    glm::vec2 side_a = position + normal * detour;
    glm::vec2 side_b = position - normal * detour;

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

    return true;
}
