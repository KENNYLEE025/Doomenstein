#include "Game/AI.hpp"

#include "Game/Actor.hpp"
#include "Game/ActorHandle.hpp"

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
			self->Attack(deltaSeconds);
			m_movementCooldownTimer = 1.f;
			return;
		}

		if (m_movementCooldownTimer <= 0.f && distanceToTarget > stopDistance)
		{
			if (ShouldJumpOverStep(self, forwardDir))
			{
				self->RequestJump();
			}
			self->MoveInDirection(forwardDir, self->m_actorDefinition->m_runSpeed);
		}
	}
	else
	{
		// Non-melee simple chase with slowdown zone so they don't plow through
		float slowRadius = 1.0f;
		if (distanceToTarget > slowRadius)
		{
			if (ShouldJumpOverStep(self, forwardDir))
			{
				self->RequestJump();
			}
			self->MoveInDirection(forwardDir, self->m_actorDefinition->m_runSpeed);
		}
	}
}

//------------------------------------------------------------------------------------------------
void AI::DamagedBy(Actor* damagedBy, [[maybe_unused]] float amount)
{
	if (damagedBy == nullptr)	return;
	m_targetActorHandle = damagedBy->m_handle;
}

//------------------------------------------------------------------------------------------------
bool AI::ShouldJumpOverStep(Actor* self, Vec3 const& moveDirection) const
{
	if (self == nullptr || self->m_map == nullptr || self->m_actorDefinition == nullptr)
	{
		return false;
	}

	if (!self->m_isOnGround)
	{
		return false;
	}

	if (self->m_jumpCooldownSeconds > 0.f)
	{
		return false;
	}

	Vec3 moveDir = moveDirection;
	moveDir.z = 0.f;

	if (moveDir.GetLengthSquared() <= 0.f)
	{
		return false;
	}

	moveDir = moveDir.GetNormalized();

	float actorRadius = self->GetPhysicsRadius();
	Vec3 actorPosition = self->GetPosition();

	float currentFloorZ = self->m_map->GetFloorHeightForActor(*self);

	// Check slightly in front of the actor's collision cylinder.
	Vec3 aheadPosition = actorPosition + moveDir * (actorRadius + 0.35f);

	int aheadTileX = RoundDownToInt(aheadPosition.x);
	int aheadTileY = RoundDownToInt(aheadPosition.y);

	float aheadFloorZ = self->m_map->GetFloorHeightForTile(aheadTileX, aheadTileY);
	float heightDifference = aheadFloorZ - currentFloorZ;

	float const MIN_JUMP_STEP_HEIGHT = 0.05f;
	float const MAX_JUMP_STEP_HEIGHT = 1.25f;

	if (heightDifference <= MIN_JUMP_STEP_HEIGHT)
	{
		return false;
	}

	if (heightDifference > MAX_JUMP_STEP_HEIGHT)
	{
		return false;
	}

	return true;
}
