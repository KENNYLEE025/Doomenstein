	#include "Game/Weapon.hpp"

#include "Game/App.hpp"
#include "Game/Actor.hpp"
#include "Game/WeaponDefinition.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/RaycastUtils.hpp"
#include "Engine/Renderer/DebugRenderer.hpp"

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
Weapon::Weapon()
{
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
Weapon::~Weapon()
{
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Weapon::Update(float deltaSeconds)
{
	WeaponAnimationData const* anim = GetAnimationByState(m_currentState);

	if (anim == nullptr)
	{
		if (m_currentState == WEAPON_ATTACK)
		{
			m_currentState = WEAPON_IDLE;
			m_animationTime = 0.f;
		}
		return;
	}

	m_animationTime += deltaSeconds;

	float duration = (anim->m_endFrame - anim->m_startFrame + 1) * anim->m_secondsPerFrame;

	if (duration <= 0.f)
	{
		duration = anim->m_secondsPerFrame;
	}

	if (m_currentState == WEAPON_ATTACK && m_animationTime >= duration)
	{
		m_currentState = WEAPON_IDLE;
		m_animationTime = 0.f;
	}
	else if (m_currentState == WEAPON_IDLE && m_animationTime >= duration)
	{
		m_animationTime = 0.f;
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Weapon::FireWeapon()
{
	if (m_weaponDefinition == nullptr || m_owner == nullptr)
	{
		return;
	}

	if (!m_owner->m_isAlive || m_owner->m_map == nullptr)
	{
		return;
	}

	float currentTime = 0.f;
	if (m_owner->m_map != nullptr && m_owner->m_map->m_game != nullptr)
	{
		currentTime = (float)m_owner->m_map->m_game->m_gameClock.GetTotalSeconds();
	}

	if (currentTime < m_fireCooldown)
	{
		return;
	}
	
	if (m_currentState != WEAPON_ATTACK)
	{
		m_currentState = WEAPON_ATTACK;
		m_animationTime = 0.f;
	}

	Map* map = m_owner->m_map;

	Vec3 ownerPosition = m_owner->GetPosition();
	float eyeHeight = 0.f;
	if (m_owner->m_actorDefinition != nullptr)
	{
		eyeHeight = m_owner->m_actorDefinition->m_eyeHeight;
	}

	Vec3 forward = m_owner->GetOrientation().GetForwardDir_IFwd_JLeft_KUp().GetNormalized();
	Vec3 fireStart = ownerPosition + Vec3(0.f, 0.f, eyeHeight * 0.85f);

	m_fireCooldown = currentTime + m_weaponDefinition->m_refireRate;
	if (m_weaponDefinition->m_fireSound != MISSING_SOUND_ID)
	{
		g_engine->m_audio->StartSoundAt(m_weaponDefinition->m_fireSound, fireStart, false, m_soundFXVolume);
	}

	FireRays(map, fireStart);
	FireProjectiles(map, fireStart);
	FireMelee(map, forward);	
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
Vec3 Weapon::GetRandomDirectionInCone(float coneDegrees) const
{
	if (m_owner == nullptr || m_weaponDefinition == nullptr)
	{
		return Vec3(1.f, 0.f, 0.f);
	}
	Vec3 forward = m_owner->GetOrientation().GetForwardDir_IFwd_JLeft_KUp().GetNormalized();

	if (coneDegrees <= 0.f)
	{
		return forward;
	}

	Vec3 worldUp = Vec3(0.f, 0.f, 1.f);
	Vec3 right = CrossProduct3D(forward, worldUp);

	if (right.GetLengthSquared() < 0.0001f)
	{
		right = CrossProduct3D(forward, Vec3(0.f, 1.f, 0.f));
	}
	right = right.GetNormalized();

	Vec3 up = CrossProduct3D(right, forward).GetNormalized();

	float yawOffset = g_rng->RollRandomFloatInRange(-coneDegrees * 0.5f, coneDegrees * 0.5f);
	float pitchOffset = g_rng->RollRandomFloatInRange(-coneDegrees * 0.5f, coneDegrees * 0.5f);

	Vec3 result = forward;
	result += right * TanDegrees(yawOffset);
	result += up * TanDegrees(pitchOffset);

	return result.GetNormalized();
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Weapon::FireRays(Map* map, Vec3 const& fireStart)
{
	// ---------------- Rays ----------------
	for (int rayIndex = 0; rayIndex < m_weaponDefinition->m_rayCount; rayIndex++)
	{
		Vec3 rayDir = GetRandomDirectionInCone(m_weaponDefinition->m_rayCone).GetNormalized();
		float rayRange = m_weaponDefinition->m_rayRange;

		RaycastResult3D result = map->RaycastAll(fireStart, rayDir, rayRange, m_owner);

		Vec3 rayEnd = fireStart + (rayDir * rayRange);
		if (result.m_didImpact)
		{
			rayEnd = result.m_impactPos;
		}

		if (!result.m_didImpact)
		{
			continue;
		}
		Actor* hitActor = FindRayHitActor(map, fireStart, rayDir, rayRange, result.m_impactPos);
		if (hitActor != nullptr)
		{
			ActorDefinition* bloodHitDefinition = ActorDefinition::GetByName("BloodSplatter");
			if (bloodHitDefinition != nullptr)
			{
				SpawnInfo spawnInfo;
				spawnInfo.m_definition = bloodHitDefinition;
				spawnInfo.m_actorName = bloodHitDefinition->m_name;
				spawnInfo.m_position = result.m_impactPos + result.m_impactNormal * 0.03f;
				spawnInfo.m_orientation = EulerAngles();
				spawnInfo.m_velocity = Vec3::ZERO;
				spawnInfo.m_owner = m_owner;

				map->SpawnActor(spawnInfo);
			}

			FloatRange& damageRange = m_weaponDefinition->m_rayDamage;
			float damage = g_rng->RollRandomFloatInRange(damageRange.m_min, damageRange.m_max);

			hitActor->TakeDamage(m_owner, damage);
			hitActor->AddImpulse(rayDir * m_weaponDefinition->m_rayImpulse);
		}
		else
		{
			ActorDefinition* bulletHitDef = ActorDefinition::GetByName("BulletHit");
			if (bulletHitDef != nullptr)
			{
				SpawnInfo hitSpawnInfo;
				hitSpawnInfo.m_definition = bulletHitDef;
				hitSpawnInfo.m_actorName = bulletHitDef->m_name;
				hitSpawnInfo.m_position = result.m_impactPos + result.m_impactNormal * 0.03f;
				hitSpawnInfo.m_orientation = EulerAngles();
				hitSpawnInfo.m_velocity = Vec3::ZERO;
				hitSpawnInfo.m_owner = m_owner;

				map->SpawnActor(hitSpawnInfo);
			}
		}
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Weapon::FireProjectiles(Map* map, Vec3 const& fireStart)
{
	// ---------------- Projectiles ----------------
	for (int projectileIndex = 0; projectileIndex < m_weaponDefinition->m_projectileCount; projectileIndex++)
	{
		if (m_weaponDefinition->m_projectileActor == nullptr)
		{
			continue;
		}


		Vec3 projectileDir = GetRandomDirectionInCone(m_weaponDefinition->m_projectileCone).GetNormalized();
		float yawDegrees = Atan2Degrees(projectileDir.y, projectileDir.x);
		float pitchDegrees = -Atan2Degrees(projectileDir.z, Vec2(projectileDir.x, projectileDir.y).GetLength());

		float projectileRadius = m_weaponDefinition->m_projectileActor->m_physicsRadius;
		float spawnForwardOffset = m_owner->GetPhysicsRadius() + projectileRadius + 0.05f;

		SpawnInfo spawnInfo;
		spawnInfo.m_definition = m_weaponDefinition->m_projectileActor;
		spawnInfo.m_actorName = m_weaponDefinition->m_projectileActor->m_name;
		spawnInfo.m_position = fireStart + (projectileDir * spawnForwardOffset);
		spawnInfo.m_orientation = EulerAngles(yawDegrees, pitchDegrees, 0.f);
		spawnInfo.m_velocity = projectileDir * m_weaponDefinition->m_projectileSpeed;
		spawnInfo.m_owner = m_owner;
		

		Actor* projectile = map->SpawnActor(spawnInfo);
		GUARANTEE_OR_DIE(projectile == nullptr || projectile->m_owner == m_owner, "Projectile owner was not propagated through SpawnInfo");
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Weapon::FireMelee(Map* map, Vec3 const& forward)
{
	// ---------------- Melee ----------------
	for (int meleeIndex = 0; meleeIndex < m_weaponDefinition->m_meleeCount; meleeIndex++)
	{
		Actor* bestTarget = nullptr;
		float bestDistance = m_weaponDefinition->m_meleeRange;

		for (Actor* actor : map->m_actors)
		{
			if (actor == nullptr || actor == m_owner || !actor->m_isAlive || actor->m_isDestroyed)
			{
				continue;
			}

			if (actor->m_actorDefinition == nullptr || m_owner->m_actorDefinition == nullptr)
			{
				continue;
			}

			Faction ownerFaction = m_owner->m_actorDefinition->m_faction;
			Faction opposingFaction = actor->m_actorDefinition->m_faction;
			if (opposingFaction == NEUTRAL || opposingFaction == ownerFaction)
			{
				continue;
			}

			Vec3 toTarget = actor->GetPosition() - m_owner->GetPosition();
			float dist = toTarget.GetLength();
			if (dist > m_weaponDefinition->m_meleeRange || dist <= 0.f)
			{
				continue;
			}

			Vec3 dirToTarget = toTarget / dist;
			float angle = GetAngleDegreesBetweenVectors3D(forward, dirToTarget);
			if (angle > m_weaponDefinition->m_meleeArc * 0.5f)
			{
				continue;
			}

			if (dist < bestDistance)
			{
				bestDistance = dist;
				bestTarget = actor;
			}
		}

		if (bestTarget != nullptr)
		{
			FloatRange& meleeDamageRange = m_weaponDefinition->m_meleeDamage;
			float damage = g_rng->RollRandomFloatInRange(meleeDamageRange.m_min, meleeDamageRange.m_max);

			bestTarget->TakeDamage(m_owner, damage);
			bestTarget->AddImpulse(forward * m_weaponDefinition->m_meleeImpulse);
		}
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
Actor* Weapon::FindRayHitActor(Map* map, Vec3 const& fireStart, Vec3 const& rayDirection, float rayRange, Vec3 const& impactPos) const
{
	Actor* hitActor = nullptr;
	float bestActorDist = rayRange;

	for (Actor* actor : map->m_actors)
	{
		if (actor == nullptr || actor == m_owner)
		{
			continue;
		}

		RaycastResult3D actorHit = map->RaycastVsSingleActor(fireStart, rayDirection, rayRange, actor, m_owner);
		if (!actorHit.m_didImpact)
		{
			continue;
		}

		float impactDistance = (impactPos - fireStart).GetLength();
		float delta = fabsf(actorHit.m_impactDist - impactDistance);
		if (delta < 0.00001f && actorHit.m_impactDist < bestActorDist)
		{
			bestActorDist = actorHit.m_impactDist;
			hitActor = actor;
		}
	}

	return hitActor;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
WeaponAnimationData const* Weapon::GetAnimationByState(WeaponAnimationStates state) const
{
    if (m_weaponDefinition == nullptr)
    {
        return nullptr;
    }

    for (WeaponAnimationData const& anim : m_weaponDefinition->m_animations)
    {
        if (anim.m_state == state)
        {
            return &anim;
        }
    }

    return nullptr;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
AABB2 Weapon::GetSpriteUVsForCurrentAnimation() const
{
	WeaponAnimationData const* anim = GetAnimationByState(m_currentState);

	if (anim == nullptr)
	{
		anim = GetAnimationByState(WEAPON_IDLE);
	}

	if (anim == nullptr || anim->m_spriteSheet == nullptr)
	{
		return AABB2::ZERO_TO_ONE;
	}

	int frameCount = anim->m_endFrame - anim->m_startFrame + 1;
	if (frameCount <= 0)
	{
		return AABB2::ZERO_TO_ONE;
	}

	float secondsPerFrame = anim->m_secondsPerFrame;
	if (secondsPerFrame <= 0.f)
	{
		secondsPerFrame = 1.f;
	}

	int frameIndex = (int)(m_animationTime / secondsPerFrame);

	if (m_currentState == WEAPON_IDLE)
	{
		frameIndex %= frameCount;
	}
	else
	{
		frameIndex = GetClamped(frameIndex, 0, frameCount - 1);
	}

	int spriteIndex = anim->m_startFrame + frameIndex;
	return anim->m_spriteSheet->GetUVsForSprite(spriteIndex);
}