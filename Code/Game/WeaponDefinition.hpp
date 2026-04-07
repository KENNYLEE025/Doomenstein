#pragma once

#include "Engine/Math/FloatRange.hpp"

class ActorDefinition;

class WeaponDefinition
{
public:
	WeaponDefinition() = default;
	~WeaponDefinition() = default;

public:
	float m_refireRate = 0.f;							// The time that must elapse between firing, in seconds.
	int m_rayCount = 0;									// The number of rays to cast each time the weapon is fired. Each ray can potentially hit an actor and do damage.
	float m_rayCone = 0.f;								// Maximum angle variation for each ray cast, in degrees. Each shot fired should be randomly distributed in a cone of this angle relative forward direction of the firing actor.
	float m_rayRange = 0.f;								// The distance of each ray cast, in world units. 
	
	FloatRange m_rayDamage = FloatRange::ZERO;			// Minimum and maximum damage expressed as a float range. Each shot fired should do a random amount of damage in this range.
	float m_rayImpulse = 0.f;							// The amount of impulse to impart to any actor hit by a ray. Impulse should be in the direction of the ray.
	float m_projectileCount = 0.f;						// Number of projectiles to launch each time the weapon is fired.
	float m_projectileCone = 0.f;						// Maximum angle variation in degrees for each projectile launched cast. Each projectile launched should have its velocity randomly distributed in a cone of this angle relative to the forward direction of the firing actor.
	float m_projectileSpeed = 0.f;						// Magnitude of the velocity given to each projectile launched.
	ActorDefinition* m_projectileActor = nullptr;		// Definition name for the actor that should be spawned when a projectile is launched.
	int m_meleeCount = 0;								// Number of melee attacks that should occur each time the weapon is fired.
	float m_meleeRange = 0.f;							// Range of each melee attack, in world units.
	float m_meleeArc = 0.f;								// Arc in which melee attacks occur, in degrees.
	FloatRange  m_meleeDamage = FloatRange::ZERO;		// Minimum and maximum damage expressed as a float range. Each melee attack should do a random amount of damage in this range.
	float m_meleeImpulse = 0.f;							// The amount of impulse to impart to any actor hit by a melee attack. Impulse should be in the forward direction of the firing actor.
};