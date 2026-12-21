#include "beamweapon.h"
#include "tween.h"
#include "vectorUtils.h"

void BeamWeaponSys::MountPoint::setTurretDirection(float value)
{
    // A beam with no arc can't fire, so don't constrain its turret direction.
    // This also allows bulk component assignment to set turret_direction
    // before arc and direction are set.
    if (arc <= 0.0f)
    {
        turret_direction = value;
        return;
    }

    // The turret's center must stay within the beam's firing arc.
    const float half_arc = arc * 0.5f;
    const float diff = angleDifference(direction, value);

    if (diff > half_arc) value = direction + half_arc;
    else if (diff < -half_arc) value = direction - half_arc;

    turret_direction = value;
}

float frequencyVsFrequencyDamageFactor(int beam_frequency, int shield_frequency)
{
    if (beam_frequency < 0 || shield_frequency < 0)
        return 1.f;

    float diff = static_cast<float>(abs(beam_frequency - shield_frequency));
    float f1 = sinf(Tween<float>::linear(diff, 0, BeamWeaponSys::max_frequency, 0, float(M_PI) * (1.2f + shield_frequency * 0.05f)) + float(M_PI) / 2.0f);
    f1 = f1 * Tween<float>::easeInCubic(diff, 0, BeamWeaponSys::max_frequency, 1.f, 0.1f);
    f1 = Tween<float>::linear(f1, 1.f, -1.f, 0.5f, 1.5f);
    return f1;
}

string frequencyToString(int frequency)
{
    return string(400 + (frequency * 20)) + "THz";
}
