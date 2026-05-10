#pragma once

#include "Game/Actor.hpp"
#include "Game/WeaponDefinition.hpp"
#include "Engine/Math/Vec3.hpp"

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
class Weapon
{
public:
	Weapon();
	~Weapon();

	void Update(float deltaSeconds);
	
	void FireWeapon();										// Checks if the weapon is ready to fire. If so, fires each of the ray casts, projectiles, and melee attacks defined in the definition. Needs to pass along its owning actor to be ignored in all raycast and collision checks.
	Vec3 GetRandomDirectionInCone(float coneDegrres) const;	// This, and other utility methods, will be helpful for randomizing weapons with a cone.

	WeaponAnimationData const* GetAnimationByState(WeaponAnimationStates state) const;
	AABB2 GetSpriteUVsForCurrentAnimation() const;
private:
	void FireRays(Map* map, Vec3 const& fireStart);
	void FireProjectiles(Map* map, Vec3 const& fireStart);
	void FireMelee(Map* map, Vec3 const& forward);

	Actor* FindRayHitActor(Map* map, Vec3 const& fireStart, Vec3 const& rayDirection, float rayRange, Vec3 const& impactPos) const;

public:
	WeaponDefinition* m_weaponDefinition = nullptr;			// Reference to our weapon definition.
	Actor* m_owner = nullptr;
	float m_fireCooldown = 0.f;

	WeaponAnimationStates m_currentState = WEAPON_IDLE;
	float m_animationTime = 0.f;

	float m_soundFXVolume = 0.5f;
};