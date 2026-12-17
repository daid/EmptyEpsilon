#include "multiplayer/missiletubes.h"
#include "multiplayer.h"


BASIC_REPLICATION_IMPL(MissileTubesReplication, MissileTubes)
    BASIC_REPLICATION_FIELD_GS(getHealth, setHealth);
    BASIC_REPLICATION_FIELD_GS(getHealthMax, setHealthMax);

    BASIC_REPLICATION_FIELD_GS(getPowerLevel, setPowerLevel);
    BASIC_REPLICATION_FIELD_GS(getPowerRequest, setPowerRequest);
    BASIC_REPLICATION_FIELD_GS(getHeatLevel, setHeatLevel);
    BASIC_REPLICATION_FIELD_GS(getCoolantLevel, setCoolantLevel);
    BASIC_REPLICATION_FIELD_GS(getCoolantRequest, setCoolantRequest);
    BASIC_REPLICATION_FIELD_GS(getCanBeHacked, setCanBeHacked);
    BASIC_REPLICATION_FIELD_GS(getHackedLevel, setHackedLevel);
    BASIC_REPLICATION_FIELD_GS(getPowerFactor, setPowerFactor);
    BASIC_REPLICATION_FIELD_GS(getCoolantChangeRatePerSecond, setCoolantChangeRatePerSecond);
    BASIC_REPLICATION_FIELD_GS(getHeatAddRatePerSecond, setHeatAddRatePerSecond);
    BASIC_REPLICATION_FIELD_GS(getPowerChangeRatePerSecond, setPowerChangeRatePerSecond);
    BASIC_REPLICATION_FIELD_GS(getAutoRepairPerSecond, setAutoRepairPerSecond);
    BASIC_REPLICATION_FIELD_GS(getDamagePerSecondOnOverheat, setDamagePerSecondOnOverheat);

    BASIC_REPLICATION_FIELD(storage[MW_Homing]);
    BASIC_REPLICATION_FIELD(storage[MW_Nuke]);
    BASIC_REPLICATION_FIELD(storage[MW_Mine]);
    BASIC_REPLICATION_FIELD(storage[MW_EMP]);
    BASIC_REPLICATION_FIELD(storage[MW_HVLI]);
    BASIC_REPLICATION_FIELD(storage_max[MW_Homing]);
    BASIC_REPLICATION_FIELD(storage_max[MW_Nuke]);
    BASIC_REPLICATION_FIELD(storage_max[MW_Mine]);
    BASIC_REPLICATION_FIELD(storage_max[MW_EMP]);
    BASIC_REPLICATION_FIELD(storage_max[MW_HVLI]);

    BASIC_REPLICATION_VECTOR(mounts)
        VECTOR_REPLICATION_FIELD(position);
        VECTOR_REPLICATION_FIELD(load_time);
        VECTOR_REPLICATION_FIELD(type_allowed_mask);
        VECTOR_REPLICATION_FIELD(direction);
        VECTOR_REPLICATION_FIELD(size);

        VECTOR_REPLICATION_FIELD(type_loaded);
        VECTOR_REPLICATION_FIELD(state);
        VECTOR_REPLICATION_FIELD(delay);
        VECTOR_REPLICATION_FIELD(fire_count);
    VECTOR_REPLICATION_END();
}
