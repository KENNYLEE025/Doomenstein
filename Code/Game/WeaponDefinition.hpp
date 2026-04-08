#pragma once

#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Math/FloatRange.hpp"

#include <string>
#include <vector>

// ------------------------------------------------------------------------------------------------------------------------------
class ActorDefinition;

// ------------------------------------------------------------------------------------------------------------------------------
class WeaponDefinition
{
public:
	WeaponDefinition() = default;
	~WeaponDefinition() = default;

	WeaponDefinition(XmlElement const& element);

	void ParseRayGun(XmlElement const& element);
	void ParseProjectile(XmlElement const& element);
	void ParseMelee(XmlElement const& element);

public:
	static void InitializeDefinitions(char const* xmlFilePath);
	static const WeaponDefinition* GetByName(const std::string& name);
	static void ResolveReferences();

public:
	std::string m_weaponName;
	float m_refireRate = 0.f;							// The time that must elapse between firing, in seconds.
	
	// ------------------------------------------------------------------------------------------------------------------------------
	// Ray Weapon 
	int m_rayCount = 0;									// The number of rays to cast each time the weapon is fired. Each ray can potentially hit an actor and do damage.
	float m_rayCone = 0.f;								// Maximum angle variation for each ray cast, in degrees. Each shot fired should be randomly distributed in a cone of this angle relative forward direction of the firing actor.
	float m_rayRange = 0.f;								// The distance of each ray cast, in world units. 
	FloatRange m_rayDamage = FloatRange::ZERO;			// Minimum and maximum damage expressed as a float range. Each shot fired should do a random amount of damage in this range.
	float m_rayImpulse = 0.f;							// The amount of impulse to impart to any actor hit by a ray. Impulse should be in the direction of the ray.
	
	// ------------------------------------------------------------------------------------------------------------------------------
	// Projectile Weapon 
	int m_projectileCount = 0;						// Number of projectiles to launch each time the weapon is fired.
	float m_projectileCone = 0.f;						// Maximum angle variation in degrees for each projectile launched cast. Each projectile launched should have its velocity randomly distributed in a cone of this angle relative to the forward direction of the firing actor.
	float m_projectileSpeed = 0.f;						// Magnitude of the velocity given to each projectile launched.
	std::string m_projectileActorName = "";
	ActorDefinition* m_projectileActor = nullptr;		// Definition name for the actor that should be spawned when a projectile is launched.
	
	// ------------------------------------------------------------------------------------------------------------------------------
	// Melee Weapon 
	int m_meleeCount = 0;								// Number of melee attacks that should occur each time the weapon is fired.
	float m_meleeRange = 0.f;							// Range of each melee attack, in world units.
	float m_meleeArc = 0.f;								// Arc in which melee attacks occur, in degrees.
	FloatRange  m_meleeDamage = FloatRange::ZERO;		// Minimum and maximum damage expressed as a float range. Each melee attack should do a random amount of damage in this range.
	float m_meleeImpulse = 0.f;							// The amount of impulse to impart to any actor hit by a melee attack. Impulse should be in the forward direction of the firing actor.

public:
	static std::vector<WeaponDefinition*> s_definitions;
};