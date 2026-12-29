#include "systems/selfdestruct.h"

#include "ecs/query.h"
#include "multiplayer_server.h"
#include "random.h"
#include "gameGlobalInfo.h"
#include "playerInfo.h"

#include "components/selfdestruct.h"
#include "components/collision.h"
#include "components/rendering.h"
#include "components/radar.h"

#include "systems/damage.h"

static CrewPosition pickCrewPosition(const std::vector<CrewPosition>& filled, const std::vector<CrewPosition>& avoid, const std::vector<CrewPosition>& fallback_avoid = {})
{
    std::vector<CrewPosition> candidates;
    for (auto position : filled)
    {
        if (!PlayerInfo::hasCrewPosition(avoid, position))
            candidates.push_back(position);
    }

    if (candidates.empty())
    {
        for (auto position : filled)
        {
            if (!PlayerInfo::hasCrewPosition(fallback_avoid, position))
                candidates.push_back(position);
        }
    }

    if (candidates.empty()) candidates = filled;

    return candidates[irandom(0, static_cast<int>(candidates.size()) - 1)];
}

void SelfDestructSystem::update(float delta)
{
    if (!game_server) return;

    for (auto [entity, self_destruct] : sp::ecs::Query<SelfDestruct>())
    {
        if (!self_destruct.active) continue;

        // Redistribute codes assigned to crew positions that are no longer filled.
        auto filled = PlayerInfo::getFilledCrewPositions(entity);
        if (!filled.empty())
        {
            for (int n = 0; n < SelfDestruct::max_codes; n++)
            {
                bool entry_filled = PlayerInfo::hasCrewPosition(filled, self_destruct.entry_position[n]);
                bool show_filled = PlayerInfo::hasCrewPosition(filled, self_destruct.show_position[n]);
                if (entry_filled && show_filled)
                    continue;

                std::vector<CrewPosition> used_entry;
                std::vector<CrewPosition> used_show;
                for (int i = 0; i < SelfDestruct::max_codes; i++)
                {
                    if (i == n) continue;

                    if (PlayerInfo::hasCrewPosition(filled, self_destruct.entry_position[i]))
                        used_entry.push_back(self_destruct.entry_position[i]);

                    if (PlayerInfo::hasCrewPosition(filled, self_destruct.show_position[i]))
                        used_show.push_back(self_destruct.show_position[i]);
                }

                if (!entry_filled)
                {
                    auto avoid = used_entry;

                    if (show_filled)
                        avoid.push_back(self_destruct.show_position[n]);

                    self_destruct.entry_position[n] = pickCrewPosition(filled, avoid, used_entry);
                }
                if (!show_filled)
                {
                    auto avoid = used_show;
                    avoid.push_back(self_destruct.entry_position[n]);
                    self_destruct.show_position[n] = pickCrewPosition(filled, avoid, {self_destruct.entry_position[n]});
                }
            }
        }

        // If self-destruct has been activated but not started ...
        if (self_destruct.countdown <= 0.0f)
        {
            bool do_self_destruct = true;
            // ... wait until the confirmation codes are entered.
            for(int n = 0; n < SelfDestruct::max_codes; n++)
                if (!self_destruct.confirmed[n])
                    do_self_destruct = false;

            // Then start and announce the countdown.
            if (do_self_destruct)
            {
                self_destruct.countdown = 10.0f; //TODO?: PreferencesManager::get("self_destruct_countdown", "10").toFloat();
                gameGlobalInfo->playSoundOnMainScreen(entity, "sfx/vocal_self_destruction.wav");
            }
        }else{
            // If the countdown has started, tick the clock.
            self_destruct.countdown -= delta;

            // When time runs out, blow up the ship and damage a
            // configurable radius.
            if (self_destruct.countdown <= 0.0f)
            {
                auto transform = entity.getComponent<sp::Transform>();
                if (transform) {
                    for(int n = 0; n < 5; n++)
                    {
                        auto e = sp::ecs::Entity::create();
                        auto& ee = e.addComponent<ExplosionEffect>();
                        ee.size = self_destruct.size * 0.67f;
                        ee.radar = true;
                        e.addComponent<sp::Transform>(*transform);
                        e.addComponent<RawRadarSignatureInfo>(0.0f, 0.6f, 0.6f);
                    }

                    DamageInfo info(entity, DamageType::Kinetic, transform->getPosition());
                    DamageSystem::damageArea(transform->getPosition(), self_destruct.size, self_destruct.damage - (self_destruct.damage / 3.0f), self_destruct.damage + (self_destruct.damage / 3.0f), info, 0.0);
                }

                //Finally, destroy the entity.
                entity.destroy();
            }
        }
    }
}

bool SelfDestructSystem::activate(sp::ecs::Entity entity)
{
    if (auto self_destruct = entity.getComponent<SelfDestruct>())
    {
        auto filled = PlayerInfo::getFilledCrewPositions(entity);
        if (filled.empty()) return false;

        self_destruct->active = true;
        std::vector<CrewPosition> used_entry;
        std::vector<CrewPosition> used_show;

        for (int n = 0; n < SelfDestruct::max_codes; n++)
        {
            self_destruct->code[n] = irandom(0, 99999);
            self_destruct->confirmed[n] = false;

            auto entry = pickCrewPosition(filled, used_entry);
            self_destruct->entry_position[n] = entry;
            used_entry.push_back(entry);

            auto show_avoid = used_show;
            show_avoid.push_back(entry);

            auto show = pickCrewPosition(filled, show_avoid, {entry});
            self_destruct->show_position[n] = show;

            used_show.push_back(show);
        }

        return true;
    }

    return false;
}
