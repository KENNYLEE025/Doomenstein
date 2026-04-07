#pragma once

#include "Game/ActorHandle.hpp"
#include "Game/Controller.hpp"

class Actor;

class AI : public Controller
{
public:
	AI();

	void Update(float deltaSeconds) override;							// If we don't have a current target, try to find the nearest closest visible enemy and target them. If we have a target, move towards the target at maximum speed and turn towards them at maximum turn rate. If we have an equipped melee weapon, attack every frame we are in range of our melee weapon.
	void Possess(Actor* actor) override;
	Actor* GetActor() const override;
	bool IsPlayerController() const override;
	bool IsAIController() const override;
	ControllerType GetType() const override;

	ActorHandle DamagedBy(float damageAmount, Actor* actor) const;		// Notification that the AI actor was damaged so this AI can target them.

public:
	ActorHandle* m_targetActorHandle;									// Handle for our current target actor, if any.
};