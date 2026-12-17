#pragma once

#include "ecs/entity.h"
#include "shipsystem.h"
#include "script/callback.h"

class Shields
{
public:
    // Whether shields are up.
    bool active = true;

    // Time in seconds it takes to recalibrate shields.
    float calibration_time = 25.0f;
    // Remaining time to finish an in-progress shield calibration.
    float calibration_delay = 0.0f;
    // Max shield frequency index. Same as BeamWeapon::max_frequency.
    constexpr static int max_frequency = 20;
    // Current frequency of the shield. -1 indicates that these shields have no frequency.
    int frequency = -1;

    // Additional energy consumed per second while shields are active.
    float energy_use_per_second = 1.5f;

    struct Shield
    {
    private:
        // This shield segment's level.
        float level = 1.0f;
        // This shield segment's maximum level.
        float max = 1.0f;
    public:
        // Seconds remaining on the shield hit effect.
        float hit_effect = 0.0f;

        // Returns shield level.
        float getLevel() const { return level; }
        // Returns shield level value as a ratio of max.
        float getRatio() { if (max <= 0.0f) return 0.0f; return level / max; }
        // Returns shield level value as a percentage of max.
        int getPercentage() { if (max <= 0.0f) return 0; return static_cast<int>(100.0f * getRatio()); }
        // Sets shield level up to the max.
        void setLevel(float value) { this->level = std::clamp(value, 0.0f, max); }
        // Returns max shield level.
        float getMax() const { return max; }
        // Sets max shield level. If the current level is greater than the new
        // max, drop it to the new max.
        void setMax(float value) { this->max = std::max(0.0f, value); if (level > value) level = value; }
        // Returns the seconds remaining on the shield hit effect.
        float getHitEffect() const { return hit_effect; }
        // Returns the seconds remaining on the shield hit effect.
        void setHitEffect(float value) { this->hit_effect = std::max(0.0f, value); }
    };
    // Vector of shield segments.
    std::vector<Shield> entries;
    // ShipSystem for shields if 1 segment, or front shields only if 2+
    // segments.
    ShipSystem front_system;
    // ShipSystem for rear shields if 2+ segments.
    ShipSystem rear_system;

    // Returns the damage factor for the given segment based on its system
    // effectiveness.
    float getDamageFactor(int index);

    // Lua callback run when the shield's level is reduced.
    sp::script::Callback on_taking_damage;

    // Returns the shields' active state.
    bool getActive() const { return active; }
    // Sets the shields' active state.
    void setActive(bool value) { this->active = value; }
    // Inverts the shields' current active state.
    void toggleActive() { this->active = !active; }
    // Returns the number of seconds required to complete shield calibration.
    float getCalibrationTime() const { return calibration_time; }
    // Sets the number of seconds required to complete shield calibration.
    // If a calibration is in progress, reduces its time to this new value.
    void setCalibrationTime(float value) { this->calibration_time = std::max(0.0f, value); if (getCalibrationDelay() > value) setCalibrationDelay(value); }
    float getCalibrationDelay() const { return calibration_delay; }
    // Sets remaining calibration delay to a value between 0 and the calibration
    // time.
    void setCalibrationDelay(float value) { this->calibration_delay = std::clamp(value, 0.0f, getCalibrationTime()); }
    // Returns the shield frequency as an integer index. -1 represents no
    // frequency. beamweapon.h defines frequencyToString(int frequency) to
    // convert this value to THz.
    int getFrequency() const { return frequency; }
    // Sets the shield frequency as an integer value between -1 and 20.
    // -1 represents no frequency, 0 represents 400THz, then +20THz per
    // increment.
    void setFrequency(int value) { this->frequency = std::clamp(value, -1, max_frequency); }
    float getEnergyUsePerSecond() const { return energy_use_per_second; }
    // Sets the energy consumed per second while shields are active.
    void setEnergyUsePerSecond(float value) { this->energy_use_per_second = std::max(0.0f, value); }
    // Returns the vector of all shield segments.
    const std::vector<Shield>& getEntries() const { return entries; }
    // Overwrites all shield segments with the given vector.
    void setEntries(const std::vector<Shield>& value) { entries = value; }
    // Returns the number of shield segments.
    int getEntriesCount() const { return static_cast<int>(entries.size()); }
    // Sets the number of shield segments.
    void resizeEntries(int new_size) { entries.resize(std::max(0, new_size)); }
    // Returns the shield segment at the given index.
    Shield& getEntry(int index) { return entries[index]; }
    // Returns the front shield ShipSystem.
    // Use this to access ShipSystem getter/setters.
    ShipSystem& getFrontSystem() { return front_system; }
    // Returns the rear shield ShipSystem.
    // Use this to access ShipSystem getter/setters.
    ShipSystem& getRearSystem() { return rear_system; }
    // Returns the front or rear shield ShipSystem for the given segment.
    ShipSystem& getSystemForIndex(int index);
};
