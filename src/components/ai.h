#pragma once

#include <memory>
#include <glm/vec2.hpp>
#include <ecs/entity.h>
#include <i18n.h>

enum class AIOrder
{
    Idle,            //Don't do anything, don't even attack.
    Roaming,         //Fly around and engage at will, without a clear target
    Retreat,         //Dock on [order_target] that can restore our weapons. Find one if neccessary. Continue roaming after our missiles are restocked, or no target is found.
    StandGround,     //Keep current position, do not fly away, but attack nearby targets.
    DefendLocation,  //Defend against enemies getting close to [order_target_location]
    DefendTarget,    //Defend against enemies getting close to [order_target] (falls back to Roaming if the target is destroyed)
    FlyFormation,    //Fly [order_target_location] offset from [order_target]. Allows for nicely flying in formation.
    FlyTowards,      //Fly towards [order_target_location], attacking enemies that get too close, but disengage and continue when enemy is too far.
    FlyTowardsBlind, //Fly towards [order_target_location], not attacking anything
    Dock,            //Dock with target
    Attack,          //Attack [order_target] very specificly.
};

class ShipAI;
class AIController
{
public:
    AIOrder orders = AIOrder::Idle;
    glm::vec2 order_target_location{};
    sp::ecs::Entity order_target;

    std::unique_ptr<ShipAI> ai;
    string new_name = "default";

    // Convert AI orders to string.
    static string getAIOrderString(AIOrder order)
    {
        switch (order)
        {
            case AIOrder::Idle:            return tr("ai_order", "Idle");
            case AIOrder::Roaming:         return tr("ai_order", "Roaming");
            case AIOrder::Retreat:         return tr("ai_order", "Retreat");
            case AIOrder::StandGround:     return tr("ai_order", "Stand ground");
            case AIOrder::DefendLocation:  return tr("ai_order", "Defend location");
            case AIOrder::DefendTarget:    return tr("ai_order", "Defend target");
            case AIOrder::FlyFormation:    return tr("ai_order", "Fly in formation");
            case AIOrder::FlyTowards:      return tr("ai_order", "Fly towards");
            case AIOrder::FlyTowardsBlind: return tr("ai_order", "Fly towards (ignore all)");
            case AIOrder::Dock:            return tr("ai_order", "Dock");
            case AIOrder::Attack:          return tr("ai_order", "Attack");
        }

        return tr("Unknown");
    }
};
