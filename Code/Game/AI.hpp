#pragma once

#include "Game/ActorHandle.hpp"
#include "Game/Controller.hpp"

#include "Engine/Math/Vec3.hpp"

//-------------------------------------------------------------------------
class Actor;

class AI : public Controller
{
public:
	AI() = default;
	virtual ~AI() = default;

	void		Update(float deltaSeconds) override;					// If we don't have a current target, try to find the nearest closest visible enemy and target them. If we have a target, move towards the target at maximum speed and turn towards them at maximum turn rate. If we have an equipped melee weapon, attack every frame we are in range of our melee weapon.
	void		DamagedBy(Actor* damagedBy, float amount) override;		// Notification that the AI actor was damaged so this AI can target them.

public:
	ActorHandle m_targetActorHandle = ActorHandle::INVALID;				// Handle for our current target actor, if any.

private:
	bool		ShouldJumpOverStep(Actor* self, Vec3 const& moveDirection) const;

private:
	float m_movementCooldownTimer = 0.f;

};