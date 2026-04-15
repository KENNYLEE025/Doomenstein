#include "Game/Weapon.hpp"

#include "Game/App.hpp"
#include "Game/Actor.hpp"
#include "Game/WeaponDefinition.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/RaycastUtils.hpp"
#include "Engine/Renderer/DebugRenderer.hpp"
#include "Engine/Core/Time.hpp"

Weapon::Weapon()
{
}

Weapon::~Weapon()
{
}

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

	// Replace this with your game clock time if you already expose it directly.
	float currentTime = static_cast<float>(GetCurrentTimeSeconds());
	if (currentTime < m_fireCooldown)
	{
		return;
	}

	m_fireCooldown = currentTime + m_weaponDefinition->m_refireRate;

	Map* map = m_owner->m_map;

	Vec3 ownerPosition = m_owner->GetPosition();
	float eyeHeight = 0.f;
	if (m_owner->m_actorDefinition != nullptr)
	{
		eyeHeight = m_owner->m_actorDefinition->m_eyeHeight;
	}

	// Slightly below eye height so debug ray doesn't block view
	Vec3 rayStart = ownerPosition + Vec3(0.f, 0.f, eyeHeight * 0.85f);

	int rayCount = m_weaponDefinition->m_rayCount;
	float rayRange = m_weaponDefinition->m_rayRange;

	for (int rayIndex = 0; rayIndex < rayCount; rayIndex++)
	{
		Vec3 rayDir = GetRandomDirectionInCone().GetNormalized();

		RaycastResult3D result = map->RaycastAll(rayStart, rayDir, rayRange, m_owner);

		Vec3 rayEnd = rayStart + (rayDir * rayRange);
		if (result.m_didImpact)
		{
			rayEnd = result.m_impactPos;
		}

		DebugAddWorldCylinder(rayStart, rayEnd, 0.01f, -1.f, Rgba8::BLUE, Rgba8::BLUE, DebugRenderMode::USE_DEPTH);

		if (!result.m_didImpact)
		{
			continue;
		}

		Actor* hitActor = nullptr;
		float bestActorDist = rayRange;

		for (Actor* actor : map->m_actors)
		{
			if (actor == nullptr)								continue;
			if (actor == m_owner)								continue;
			if (!actor->m_isAlive || actor->m_isDestroyed)		continue;
			if (actor->m_actorDefinition == nullptr)			continue;
			if (!actor->m_actorDefinition->m_isVisible)			continue;

			RaycastResult3D actorHit = map->RaycastVsSingleActor(rayStart, rayDir, rayRange, actor);
			if (actorHit.m_didImpact)
			{
				float distDelta = fabsf(actorHit.m_impactDist - result.m_impactDist);
				if (distDelta < 0.001f && actorHit.m_impactDist < bestActorDist)
				{
					bestActorDist = actorHit.m_impactDist;
					hitActor = actor;
				}
			}
		}

		if (hitActor != nullptr)
		{
			float damage = g_rng->RollRandomFloatInRange(
				m_weaponDefinition->m_rayDamage.m_min,
				m_weaponDefinition->m_rayDamage.m_max);

			hitActor->TakeDamage(m_owner, damage);
			hitActor->AddImpulse(rayDir * m_weaponDefinition->m_rayImpulse);
		}
	}
	
}

Vec3 Weapon::GetRandomDirectionInCone() const
{
	if (m_owner == nullptr || m_weaponDefinition == nullptr)
	{
		return Vec3(1.f, 0.f, 0.f);
	}

	Vec3 forward = m_owner->GetOrientation().GetForwardDir_IFwd_JLeft_KUp();
	forward = forward.GetNormalized();

	float coneDegrees = m_weaponDefinition->m_rayCone;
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
	result += right * tanf(yawOffset);
	result += up * tanf(pitchOffset);

	return result.GetNormalized();
}
