#pragma once

#include "Engine/Audio/AudioSystem.hpp"
#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Math/FloatRange.hpp"
#include "Engine/Renderer/Texture.hpp"
#include "Engine/Renderer/Shader.hpp"
#include "Engine/Renderer/SpriteAnimDefinition.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"

#include <string>
#include <vector>

// ------------------------------------------------------------------------------------------------------------------------------
class ActorDefinition;

// ------------------------------------------------------------------------------------------------------------------------------
enum WeaponAnimationStates
{
	WEAPON_IDLE,
	WEAPON_ATTACK,
	NUM_WEAPON_ANIMATION_STATES
};

// ------------------------------------------------------------------------------------------------------------------------------
struct WeaponAnimationData
{
	std::string m_name;
	WeaponAnimationStates m_state = WEAPON_IDLE;
	Shader* m_shader = nullptr;
	Texture* m_texture = nullptr;
	SpriteSheet* m_spriteSheet = nullptr;
	IntVec2 m_cellCount = IntVec2(1, 1);
	float m_secondsPerFrame = 0.f;
	int m_startFrame = 0;
	int m_endFrame = 0;
	SpriteAnimDefinition* m_animationDefinition = nullptr;
};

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
	void ParseSounds(XmlElement const& element);
	void ParseHUD(XmlElement const& element);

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

	// ------------------------------------------------------------------------------------------------------------------------------
	// HUD Weapon 
	Shader* m_hudShader = nullptr;
	Texture* m_baseTexture = nullptr;
	Texture* m_reticleTexture = nullptr;
	Vec2 m_reticleSize = Vec2(1.f, 1.f);
	Vec2 m_spriteSize = Vec2(1.f, 1.f);
	Vec2 m_spritePivot = Vec2(0.5f, 0.f);

	// ------------------------------------------------------------------------------------------------------------------------------
	// Animation
	std::vector<WeaponAnimationData> m_animations;

	// ------------------------------------------------------------------------------------------------------------------------------
	// Sounds
	SoundID m_fireSound = MISSING_SOUND_ID;


public:
	static std::vector<WeaponDefinition*> s_definitions;
};