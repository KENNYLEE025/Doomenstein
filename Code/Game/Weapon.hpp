#pragma once

#include "Game/Actor.hpp"
#include "Game/WeaponDefinition.hpp"
#include "Engine/Math/Vec3.hpp"

class Weapon
{
public:
	Weapon();
	~Weapon();

	void FireWeapon();									// Checks if the weapon is ready to fire. If so, fires each of the ray casts, projectiles, and melee attacks defined in the definition. Needs to pass along its owning actor to be ignored in all raycast and collision checks.
	Vec3 GetRandomDirectionInCone() const;				// This, and other utility methods, will be helpful for randomizing weapons with a cone.

public:
	WeaponDefinition* m_weaponDefinition = nullptr;		// Reference to our weapon definition.
	Actor* m_owner = nullptr;
	float m_fireCooldown = 0.f;
};