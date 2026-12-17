#include "multiplayer/maneuveringthrusters.h"
#include "multiplayer.h"


BASIC_REPLICATION_IMPL(ManeuveringThrustersReplication, ManeuveringThrusters)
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

    BASIC_REPLICATION_FIELD(speed);
    BASIC_REPLICATION_FIELD(target);
    BASIC_REPLICATION_FIELD(rotation_request);
}

BASIC_REPLICATION_IMPL(CombatManeuveringThrustersReplication, CombatManeuveringThrusters)
    BASIC_REPLICATION_FIELD(charge_time);
    BASIC_REPLICATION_FIELD(charge);
    BASIC_REPLICATION_FIELD(boost.request);
    BASIC_REPLICATION_FIELD(boost.active);
    BASIC_REPLICATION_FIELD(boost.speed);
    BASIC_REPLICATION_FIELD(boost.max_time);
    BASIC_REPLICATION_FIELD(boost.heat_per_second);
    BASIC_REPLICATION_FIELD(strafe.request);
    BASIC_REPLICATION_FIELD(strafe.active);
    BASIC_REPLICATION_FIELD(strafe.speed);
    BASIC_REPLICATION_FIELD(strafe.max_time);
    BASIC_REPLICATION_FIELD(strafe.heat_per_second);
}
