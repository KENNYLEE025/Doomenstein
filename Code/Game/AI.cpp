#include "Game/AI.hpp"

#include "Game/Actor.hpp"
#include "Game/ActorHandle.hpp"
#include <Engine/Renderer/DebugRenderer.hpp>

//------------------------------------------------------------------------------------------------
void AI::Update(float deltaSeconds)
{
	Actor* self = GetActor();
	if (self == nullptr)
	{
		return;
	}

	if (!self->m_isAlive || self->m_isDestroyed)
	{
		return;
	}

	if (m_movementCooldownTimer > 0.f)
	{
		m_movementCooldownTimer -= deltaSeconds;
		if (m_movementCooldownTimer < 0.f)
		{
			m_movementCooldownTimer = 0.f;
		}
	}

	Actor* target = nullptr;

	// Keep current target as long as it still exists
	if (m_targetActorHandle.IsValid())
	{
		target = self->m_map->GetActorByHandle(m_targetActorHandle);
		if (target == nullptr || !target->m_isAlive || target->m_isDestroyed)
		{
			m_targetActorHandle = ActorHandle::INVALID;
			target = nullptr;
		}
	}

	// Acquire target if none
	if (target == nullptr)
	{
		target = self->m_map->GetClosestVisibleEnemy(*self);
		if (target != nullptr)
		{
			m_targetActorHandle = target->m_handle;
		}
	}

	if (target == nullptr)
	{
		return;
	}

	Vec3 toTarget = target->GetPosition() - self->GetPosition();
	float distanceToTarget = toTarget.GetLength();

	Vec3 desiredDir = toTarget;
	desiredDir.z = 0.f;

	if (desiredDir.GetLengthSquared() > 0.f)
	{
		desiredDir = desiredDir.GetNormalized();
	}

	float maxTurnThisFrame = self->m_actorDefinition->m_turnSpeed * deltaSeconds;
	self->TurnInDirection(desiredDir, maxTurnThisFrame);

	// Move using current facing direction, not desiredDir
	Vec3 forwardDir = self->GetOrientation().GetForwardDir_IFwd_JLeft_KUp();
	forwardDir.z = 0.f;

	if (forwardDir.GetLengthSquared() > 0.f)
	{
		forwardDir = forwardDir.GetNormalized();
	}

	Weapon* activeWeapon = self->m_activeWeapon;
	WeaponDefinition* weaponDef = (activeWeapon != nullptr) ? activeWeapon->m_weaponDefinition : nullptr;

	// Melee behavior
	if (weaponDef != nullptr && weaponDef->m_meleeCount > 0)
	{
		float attackRange = weaponDef->m_meleeRange;
		float stopDistance = attackRange * 0.8f;

		if (distanceToTarget <= attackRange)
		{
			self->Attack();
			m_movementCooldownTimer = 1.f;
			return;
		}

		if (m_movementCooldownTimer <= 0.f && distanceToTarget > stopDistance)
		{
			self->MoveInDirection(forwardDir, self->m_actorDefinition->m_walkSpeed);
		}
	}
	else
	{
		// Non-melee simple chase with slowdown zone so they don't plow through
		float slowRadius = 1.0f;
		if (distanceToTarget > slowRadius)
		{
			self->MoveInDirection(forwardDir, self->m_actorDefinition->m_walkSpeed);
		}
	}
}

//------------------------------------------------------------------------------------------------
void AI::DamagedBy(Actor* damagedBy, [[maybe_unused]] float amount)
{
	if (damagedBy == nullptr)	return;
	m_targetActorHandle = damagedBy->m_handle;
}
