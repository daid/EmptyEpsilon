#include "multiplayer/shields.h"
#include "multiplayer.h"

BASIC_REPLICATION_IMPL(ShieldsReplication, Shields)
    BASIC_REPLICATION_FIELD_GS(getActive, setActive);

    BASIC_REPLICATION_FIELD_GS(front_system.getHealth, front_system.setHealth);
    BASIC_REPLICATION_FIELD_GS(front_system.getHealthMax, front_system.setHealthMax);
    BASIC_REPLICATION_FIELD_GS(front_system.getPowerLevel, front_system.setPowerLevel);
    BASIC_REPLICATION_FIELD_GS(front_system.getPowerRequest, front_system.setPowerRequest);
    BASIC_REPLICATION_FIELD_GS(front_system.getHeatLevel, front_system.setHeatLevel);
    BASIC_REPLICATION_FIELD_GS(front_system.getCoolantLevel, front_system.setCoolantLevel);
    BASIC_REPLICATION_FIELD_GS(front_system.getCoolantRequest, front_system.setCoolantRequest);
    BASIC_REPLICATION_FIELD_GS(front_system.getCanBeHacked, front_system.setCanBeHacked);
    BASIC_REPLICATION_FIELD_GS(front_system.getHackedLevel, front_system.setHackedLevel);
    BASIC_REPLICATION_FIELD_GS(front_system.getPowerFactor, front_system.setPowerFactor);
    BASIC_REPLICATION_FIELD_GS(front_system.getCoolantChangeRatePerSecond, front_system.setCoolantChangeRatePerSecond);
    BASIC_REPLICATION_FIELD_GS(front_system.getHeatAddRatePerSecond, front_system.setHeatAddRatePerSecond);
    BASIC_REPLICATION_FIELD_GS(front_system.getPowerChangeRatePerSecond, front_system.setPowerChangeRatePerSecond);
    BASIC_REPLICATION_FIELD_GS(front_system.getAutoRepairPerSecond, front_system.setAutoRepairPerSecond);
    BASIC_REPLICATION_FIELD_GS(front_system.getDamagePerSecondOnOverheat, front_system.setDamagePerSecondOnOverheat);

    BASIC_REPLICATION_FIELD_GS(rear_system.getHealth, rear_system.setHealth);
    BASIC_REPLICATION_FIELD_GS(rear_system.getHealthMax, rear_system.setHealthMax);
    BASIC_REPLICATION_FIELD_GS(rear_system.getPowerLevel, rear_system.setPowerLevel);
    BASIC_REPLICATION_FIELD_GS(rear_system.getPowerRequest, rear_system.setPowerRequest);
    BASIC_REPLICATION_FIELD_GS(rear_system.getHeatLevel, rear_system.setHeatLevel);
    BASIC_REPLICATION_FIELD_GS(rear_system.getCoolantLevel, rear_system.setCoolantLevel);
    BASIC_REPLICATION_FIELD_GS(rear_system.getCoolantRequest, rear_system.setCoolantRequest);
    BASIC_REPLICATION_FIELD_GS(rear_system.getCanBeHacked, rear_system.setCanBeHacked);
    BASIC_REPLICATION_FIELD_GS(rear_system.getHackedLevel, rear_system.setHackedLevel);
    BASIC_REPLICATION_FIELD_GS(rear_system.getPowerFactor, rear_system.setPowerFactor);
    BASIC_REPLICATION_FIELD_GS(rear_system.getCoolantChangeRatePerSecond, rear_system.setCoolantChangeRatePerSecond);
    BASIC_REPLICATION_FIELD_GS(rear_system.getHeatAddRatePerSecond, rear_system.setHeatAddRatePerSecond);
    BASIC_REPLICATION_FIELD_GS(rear_system.getPowerChangeRatePerSecond, rear_system.setPowerChangeRatePerSecond);
    BASIC_REPLICATION_FIELD_GS(rear_system.getAutoRepairPerSecond, rear_system.setAutoRepairPerSecond);
    BASIC_REPLICATION_FIELD_GS(rear_system.getDamagePerSecondOnOverheat, rear_system.setDamagePerSecondOnOverheat);

    BASIC_REPLICATION_FIELD_GS(getCalibrationTime, setCalibrationTime);
    BASIC_REPLICATION_FIELD_GS(getCalibrationDelay, setCalibrationDelay);
    BASIC_REPLICATION_FIELD_GS(getFrequency, setFrequency);

    BASIC_REPLICATION_FIELD_GS(getEnergyUsePerSecond, setEnergyUsePerSecond);

    BASIC_REPLICATION_VECTOR(entries)
        // Replicate max before level so setLevel() does not clamp against the
        // stale/default max when receiving.
        VECTOR_REPLICATION_FIELD_GS(getMax, setMax);
        VECTOR_REPLICATION_FIELD_GS(getLevel, setLevel);
        VECTOR_REPLICATION_FIELD_GS(getHitEffect, setHitEffect);
    VECTOR_REPLICATION_END();
}
