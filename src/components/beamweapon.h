#pragma once
#include "ecs/entity.h"
#include "shipsystem.h"
#include "components/collision.h"
#include "systems/damage.h"
#include "glm/vec3.hpp"
#include "glm/gtc/type_precision.hpp"
#include "resources.h"

class BeamWeaponSys : public ShipSystem
{
public:
    class MountPoint
    {
    public:
        // Beam configuration
        // Visual position on the 3D model where this beam is fired from.
        glm::vec3 position;
        float arc = 0.0f;
        float direction = 0.0f;
        float range = 0.0f;
        float turret_arc = 0.0f;
        float turret_direction = 0.0f;
        float turret_rotation_rate = 0.0f;
        float cycle_time = 6.0f;
        glm::u8vec4 arc_color{255, 0, 0, 128};
        glm::u8vec4 arc_color_fire{255, 255, 0, 128};
        DamageType damage_type = DamageType::Energy;
        string texture = "texture/beam_orange.png";
        // Server-side only
        float damage = 1.0f;
        float energy_per_beam_fire = 3.0f;
        float heat_per_beam_fire = 0.02f;

        // Beam runtime state
        float cooldown = 0.0f;

        glm::vec3 getPosition() const { return position; }
        void setPosition(glm::vec3 value) { this->position = value; }
        float getArc() const { return arc; }
        void setArc(float value) { this->arc = std::clamp(value, 0.0f, 360.0f); }
        float getDirection() const { return direction; }
        void setDirection(float value) { this->direction = fmodf(value, 360.0f); if (this->direction < 0.0f) this->direction += 360.0f; }
        float getRange() const { return range; }
        void setRange(float value) { this->range = std::max(0.0f, value); }
        float getTurretArc() const { return turret_arc; }
        void setTurretArc(float value) { this->turret_arc = std::clamp(value, 0.0f, 360.0f); }
        // Keep the turret's center direction within the beam's firing arc.
        float getTurretDirection() const { return turret_direction; }
        void setTurretDirection(float value);
        float getTurretRotationRate() const { return turret_rotation_rate; }
        void setTurretRotationRate(float value) { this->turret_rotation_rate = std::max(0.0f, value); }
        float getCycleTime() const { return cycle_time; }
        void setCycleTime(float value) { this->cycle_time = std::max(0.0f, value); }
        float getDamage() const { return damage; }
        void setDamage(float value) { this->damage = value; }
        float getEnergyPerBeamFire() const { return energy_per_beam_fire; }
        void setEnergyPerBeamFire(float value) { this->energy_per_beam_fire = std::max(0.0f, value); }
        float getHeatPerBeamFire() const { return heat_per_beam_fire; }
        void setHeatPerBeamFire(float value) { this->heat_per_beam_fire = std::max(0.0f, value); }
        glm::u8vec4 getArcColor() const { return arc_color; }
        void setArcColor(glm::u8vec4 value) { this->arc_color = value; }
        glm::u8vec4 getArcColorFire() const { return arc_color_fire; }
        void setArcColorFire(glm::u8vec4 value) { this->arc_color_fire = value; }
        DamageType getDamageType() const { return damage_type; }
        void setDamageType(DamageType value) { this->damage_type = value; }
        float getCooldown() const { return cooldown; }
        void setCooldown(float value) { this->cooldown = std::max(0.0f, value); }
        const string& getTexture() const { return texture; }
        void setTexture(const string& value) { if (getResourceStream(value)) { this->texture = value; } }
    };

    constexpr static int max_frequency = 20;
    int frequency = 0;
    ShipSystem::Type system_target = ShipSystem::Type::None;
    std::vector<MountPoint> mounts;

    int getFrequency() const { return frequency; }
    void setFrequency(int freq) { frequency = std::clamp(freq, 0, max_frequency); }
    ShipSystem::Type getSystemTarget() const { return system_target; }
    void setSystemTarget(ShipSystem::Type value) { this->system_target = value; }
    const std::vector<MountPoint>& getMounts() const { return mounts; }
    void setMounts(const std::vector<MountPoint>& value) { mounts = value; }
    int getMountsCount() const { return static_cast<int>(mounts.size()); }
    void resizeMounts(int new_size) { mounts.resize(std::max(0, new_size)); }
    MountPoint& getMount(int index) { return mounts[index]; }
    const MountPoint& getMount(int index) const { return mounts[index]; }
};

class BeamEffect
{
public:
    float lifetime = 1.0f;
    float fade_speed = 1.0f;
    sp::ecs::Entity source;
    sp::ecs::Entity target;
    glm::vec3 source_offset{};
    glm::vec3 target_offset{};
    glm::vec2 target_location{};
    glm::vec3 hit_normal{};
    bool fire_ring = true;
    string beam_texture;
    glm::u8vec4 beam_color{255, 200, 0, 255};

    float getLifetime() const { return lifetime; }
    void setLifetime(float value) { this->lifetime = std::max(0.0f, value); }
    float getFadeSpeed() const { return fade_speed; }
    void setFadeSpeed(float value) { this->fade_speed = std::max(0.0f, value); }
    sp::ecs::Entity getSource() const { return source; }
    void setSource(sp::ecs::Entity value) { if (value.hasComponent<sp::Transform>()) { this->source = value; } }
    sp::ecs::Entity getTarget() const { return target; }
    void setTarget(sp::ecs::Entity value) { if (value.hasComponent<sp::Transform>()) { this->target = value; } }
    glm::vec3 getSourceOffset() const { return source_offset; }
    void setSourceOffset(glm::vec3 value) { this->source_offset = value; }
    glm::vec3 getTargetOffset() const { return target_offset; }
    void setTargetOffset(glm::vec3 value) { this->target_offset = value; }
    glm::vec2 getTargetLocation() const { return target_location; }
    void setTargetLocation(glm::vec2 value) { this->target_location = value; }
    glm::vec3 getHitNormal() const { return hit_normal; }
    void setHitNormal(glm::vec3 value) { this->hit_normal = value; }
    bool getFireRing() const { return fire_ring; }
    void setFireRing(bool value) { this->fire_ring = value; }
    const string& getBeamTexture() const { return beam_texture; }
    void setBeamTexture(const string& value) { if (getResourceStream(value)) { this->beam_texture = value; } }
    glm::u8vec4 getBeamColor() const { return beam_color; }
    void setBeamColor(glm::u8vec4 value) { this->beam_color = value; }
};

float frequencyVsFrequencyDamageFactor(int beam_frequency, int shield_frequency);
string frequencyToString(int frequency);
