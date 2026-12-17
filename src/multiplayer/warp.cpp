#include "multiplayer/warp.h"
#include "multiplayer.h"


BASIC_REPLICATION_IMPL(WarpDriveReplication, WarpDrive)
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

    BASIC_REPLICATION_FIELD(charge_time);
    BASIC_REPLICATION_FIELD(decharge_time);
    BASIC_REPLICATION_FIELD(heat_per_warp);
    BASIC_REPLICATION_FIELD(max_level);
    BASIC_REPLICATION_FIELD(speed_per_level);
    BASIC_REPLICATION_FIELD(energy_warp_per_second);
    BASIC_REPLICATION_FIELD(request);
    BASIC_REPLICATION_FIELD(current);
}

BASIC_REPLICATION_IMPL(WarpJammerReplication, WarpJammer)
    BASIC_REPLICATION_FIELD(range);
}
