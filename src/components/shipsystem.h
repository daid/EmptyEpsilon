#pragma once

#include "ecs/entity.h"
#include <cmath>

// Base class for ship systems. Never created directly. Use as the base class
// for other components.
class ShipSystem
{
public:
    // System health, factored into effectiveness when system damage is enabled.
    // Ranges from -1.0 (fully broken) to health_max (default 1.0, fully repaired),
    // with 0.0 or less as fully ineffective.
    float health = 1.0f;
    // Maximum system health, from -1.0 to 1.0 (default 1.0).
    float health_max = 1.0f;

    enum class Type
    {
        None = -1,
        Reactor = 0,
        BeamWeapons,
        MissileSystem,
        Maneuver,
        Impulse,
        Warp,
        JumpDrive,
        FrontShield,
        RearShield,
        COUNT
    };
    static constexpr int COUNT = static_cast<int>(Type::COUNT);

    // Used to convert the power factor into a rate.
    static constexpr float power_factor_rate = 0.08f;
    // Default factor scaling passive heat gain/cooling per second.
    static constexpr float default_add_heat_rate_per_second = 0.05f;
    // Default rate per second at which power level approaches the power request.
    static constexpr float default_power_rate_per_second = 0.3f;
    // Default rate per second at which coolant level approaches the coolant
    // request.
    static constexpr float default_coolant_rate_per_second = 1.2f;

    // Actual power provided to the system. Ranges 0-3, with 1.0 = 100%
    // (nominal, default) power, 0.0 = 0% (unpowered), and any value over
    // 1 = overpowered.
    float power_level = 1.0f;
    // Requested power, which can exceed the actual power. Ranges 0-3, with
    // 1.0 = 100% (nominal, default) power, 0.0 = 0% (unpowered), and any value
    // over 1 = overpowered.
    float power_request = 1.0f;
    // Factor used to determine this system's passive energy consumption per
    // second, independent of other forms of energy consumption like beam fire
    // or active shields. Positive values drain energy, negative values generate
    // energy using the system's effectiveness instead of power_level.
    // See EnergySystem::update(). For positive values,
    // power_factor * power_factor_rate * power_level = energy drained/sec.
    float power_factor = 1.0f;
    // System heat, ranging 0.0 to 1.0. Adding heat when the system is already at
    // 1.0 results in the system taking damage when system damage is enabled.
    // See addHeat().
    float heat_level = 0.0f;
    // Actual coolant provided to the system. Ranges from 0.0 to Coolant's
    // max_coolant_per_system.
    float coolant_level = 0.0f;
    // Requested coolant, which can exceed the actual level. Ranges from 0.0 to
    // Coolant's max_coolant_per_system.
    float coolant_request = 0.0f;
    // Determines whether this system can be targeted by hacking.
    bool can_be_hacked = true;
    // Hacked factor from 0.0 (not hacked) to 1.0 (fully hacked). Subtracts
    // hacked_level * 0.75 from power level in getSystemEffectiveness().
    float hacked_level = 0.0f;
    // Maximum rate at which coolant_level approaches coolant_request, per second.
    float coolant_change_rate_per_second = default_coolant_rate_per_second;
    // Scales passive heat gain/cooling per second. Actual heat_level change is
    // getHeatingDelta() * heat_add_rate_per_second per second. Also converts
    // excess heat into overheat damage in addHeat().
    float heat_add_rate_per_second = default_add_heat_rate_per_second;
    // Maximum rate at which power_level changes, per second.
    float power_change_rate_per_second = default_power_rate_per_second;
    // Rate at which health is automatically repaired, per second. 0.0 disables.
    float auto_repair_per_second = 0.0f;
    // Overheat damage rate in health per second, assuming heat accumulates at
    // heat_add_rate_per_second. Actual damage scales with heat gain rate.
    float damage_per_second_on_overheat = 0.08f;

    float getHeatingDelta() const
    {
        return std::pow(1.7f, power_level - 1.0f) - (1.01f + coolant_level * 0.1f);
    }

    static ShipSystem* get(sp::ecs::Entity entity, Type type);

    // Returns the system's current health, between -1.0 (fully damaged) and
    // health_max (default 1.0, fully repaired).
    float getHealth() const { return health; }
    // Sets a system's current health between -1.0 (fully damaged) and the
    // system's maximum health.
    void setHealth(float value) { this->health = std::clamp(value, -1.0f, health_max); }
    // Returns the system's maximum health, between -1.0 (fully damaged) and 1.0
    // (fully repaired).
    float getHealthMax() const { return health_max; }
    // Sets a system's max health between -1.0 (fully damaged) and 1.0 (fully
    // repaired). If the new maximum is less than the current health, reduce the
    // current health to the new maximum.
    void setHealthMax(float value) { this->health_max = std::clamp(value, -1.0f, 1.0f); if (health > health_max) setHealth(health_max); }
    // Returns this system's power level, between 0.0 (unpowered) and 3.0 (300%
    // power, i.e. 200% over nominal). 1.0 (100%) is nominal.
    float getPowerLevel() const { return power_level; }
    // Sets this system's power level, between 0.0 (unpowered) and 3.0 (300%
    // power, i.e. 200% over nominal). 1.0 (100%) is nominal.
    void setPowerLevel(float value) { this->power_level = std::clamp(value, 0.0f, 3.0f); }
    // Returns this system's power request, between 0.0 (unpowered) and 3.0 (300%
    // power, i.e. 200% over nominal). 1.0 (100%) is nominal. Power level
    // approaches power request at a rate set by power_change_rate_per_second.
    float getPowerRequest() const { return power_request; }
    // Sets this system's power request, between 0.0 (unpowered) and 3.0 (300%
    // power, i.e. 200% over nominal). 1.0 (100%) is nominal. Power level
    // approaches power request at a rate set by power_change_rate_per_second.
    void setPowerRequest(float value) { this->power_request = std::clamp(value, 0.0f, 3.0f); }
    // Returns the system's effectiveness rating, as power level reduced by
    // 75% of hacked_level, then multiplied by health if system damage is
    // enabled, otherwise by 1.0 - heat_level.
    float getSystemEffectiveness();
    // Returns the system's current heat level, between 0.0 (no heat) and 1.0
    // (overheating). Overheating systems don't report more than 1.0; excess
    // heat is instead converted to system damage when system damage is enabled.
    float getHeatLevel() const { return heat_level; }
    // Sets the heat level between 0.0 (no heat) and 1.0 (overheating). Values
    // above 1.0 set heat_level to 1.0 and pass the remaining amount to addHeat()
    // to incur overheat damage.
    void setHeatLevel(float value);
    // Adds heat to the system. If this increases the heat over 1.0, this also
    // applies overheating damage to the system when system damage is enabled.
    // Despite the name, this can also remove heat with a negative value.
    void addHeat(float amount);
    // Returns the system's coolant level, between 0.0 (no coolant) and the
    // Coolant component's max_coolant_per_system (full coolant).
    float getCoolantLevel() const { return coolant_level; }
    // Sets the system's coolant level, between 0.0 (no coolant) and the Coolant
    // component's max_coolant_per_system (full coolant).
    void setCoolantLevel(float value);
    // Returns the system's coolant request, between 0.0 (no coolant) and the
    // Coolant component's max_coolant_per_system (full coolant). Coolant level
    // approaches coolant request at a rate set by
    // coolant_change_rate_per_second.
    float getCoolantRequest() const { return coolant_request; }
    // Sets the system's coolant request, between 0.0 (no coolant) and the
    // Coolant component's max_coolant_per_system (full coolant). Coolant level
    // approaches coolant request at a rate set by
    // coolant_change_rate_per_second.
    void setCoolantRequest(float value);
    // Returns whether the system can be targeted by hacking.
    bool getCanBeHacked() const { return can_be_hacked; }
    // Sets whether the system can be targeted by hacking.
    void setCanBeHacked(bool value) { this->can_be_hacked = value; }
    // Returns the hacked factor, between 0.0 (not hacked) and 1.0 (fully
    // hacked), which reduces power level by up to 75% in
    // getSystemEffectiveness().
    float getHackedLevel() const { return hacked_level; }
    // Sets the hacked factor, between 0.0 (not hacked) and 1.0 (fully hacked),
    // which reduces power level by up to 75% in getSystemEffectiveness().
    void setHackedLevel(float value) { this->hacked_level = std::clamp(value, 0.0f, 1.0f); }
    // Returns the factor used to determine the system's passive energy
    // consumption per second; negative values mean energy generation.
    float getPowerFactor() const { return power_factor; }
    // Sets the factor used to determine the system's passive energy consumption
    // per second. Negative values mean energy generation.
    void setPowerFactor(float value) { this->power_factor = value; }
    // Returns the maximum rate per second at which coolant level approaches the
    // coolant request.
    float getCoolantChangeRatePerSecond() const { return coolant_change_rate_per_second; }
    // Sets the maximum rate per second at which coolant level approaches the
    // coolant request.
    void setCoolantChangeRatePerSecond(float value) { this->coolant_change_rate_per_second = std::max(0.0f, value); }
    // Returns the factor scaling passive heat gain/cooling per second; actual
    // heat change is getHeatingDelta() * heat_add_rate_per_second.
    float getHeatAddRatePerSecond() const { return heat_add_rate_per_second; }
    // Sets the factor scaling passive heat gain/cooling per second; actual heat
    // change is getHeatingDelta() * heat_add_rate_per_second.
    void setHeatAddRatePerSecond(float value) { this->heat_add_rate_per_second = std::max(0.0f, value); }
    // Returns the maximum rate per second at which power level approaches the
    // power request.
    float getPowerChangeRatePerSecond() const { return power_change_rate_per_second; }
    // Sets the maximum rate per second at which power level approaches the
    // power request.
    void setPowerChangeRatePerSecond(float value) { this->power_change_rate_per_second = std::max(0.0f, value); }
    // Returns the health repair rate per second. 0.0 disables autorepair.
    float getAutoRepairPerSecond() const { return auto_repair_per_second; }
    // Sets the health repair rate per second. 0.0 disables autorepair.
    void setAutoRepairPerSecond(float value) { this->auto_repair_per_second = std::max(0.0f, value); }
    // Returns the overheat damage rate in health per second, assuming heat
    // accumulates at heat_add_rate_per_second; actual damage scales with heat
    // gain rate.
    float getDamagePerSecondOnOverheat() const { return damage_per_second_on_overheat; }
    // Sets the overheat damage rate in health per second, assuming heat
    // accumulates at heat_add_rate_per_second; actual damage scales with heat
    // gain rate.
    void setDamagePerSecondOnOverheat(float value) { this->damage_per_second_on_overheat = std::max(0.0f, value); }
};

// Returns the Lua system name string for the given ShipSystem.
string getSystemName(ShipSystem::Type system);
// Returns the locale name string for the given ShipSystem.
string getLocaleSystemName(ShipSystem::Type system);
