#pragma once

#include "Game/WeaponDefinition.hpp"
#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Math/FloatRange.hpp"

#include <string>
#include <vector>

// ------------------------------------------------------------------------------------------------------------------------------
enum Faction
{
	MARINE,
	DEMON,
	NEUTRAL,
	NUM_FACTIONS
};

// ------------------------------------------------------------------------------------------------------------------------------
class ActorDefinition
{
public:
	ActorDefinition() = default;
	~ActorDefinition();

	ActorDefinition(XmlElement const& element);

	Faction AssignFaction(XmlElement const& element);

	void ParseCollision(XmlElement const& element);
	void ParsePhysics(XmlElement const& element);
	void ParseCamera(XmlElement const& element);
	void ParseAI(XmlElement const& element);
	void ParseInventory(XmlElement const& element);

public:
	static void InitializeDefinitions(char const* xmlFilePath);
	static ActorDefinition* GetByName(const std::string& name);

public:
	// ---------------------------------------------------------------------------------------------------------------------------------------
	// Base stats
	std::string m_name;
	bool m_isVisible = true;							// Specifies whether the actor should render.
	int m_health = 1;									// Starting health for the actor.
	float m_corpseLifetime = 0.f;						// Time that the actor should linger after death, in seconds. For purposes of playing death animations and effects.
	Faction m_faction = NEUTRAL;						// Faction for the actor. Determines which actors are enemies for purposes of AI target selection.
	bool m_canBePossessed = false;						// Determines whether this actor can be possessed, by either the player or an AI.

	// ---------------------------------------------------------------------------------------------------------------------------------------
	// Collision										
	float m_physicsRadius = 0.5f;						// The XY-radius of the actor collision cylinder, in world units.
	float m_physicsHeight = 0.75f;						// The Z-height of the actor collision cylinder, in world units.
	bool m_canCollideWithWorld = false;					// Specifies whether the actor should collide with the world walls, floor, and ceiling.
	bool m_canCollideWithActors = false;				// Specifies whether the actor should collide with other actors.
	bool m_canDieOnCollision = false;					// If true the actor should die upon collision with anything.
	FloatRange m_damageOnCollision = FloatRange::ZERO;	// The amount of damage the actor should do to anything it collides with, as a float range. Damage should be a random number in this range. 
	float m_impulseOnCollision = 0.f;					// The amount of impulse the actor should impart to another actor upon collision. Impulse should be imparted in the forward direction of this actor.

	// ---------------------------------------------------------------------------------------------------------------------------------------
	// Physics
	bool m_isPhysicsSimulated = false;					// Specifies whether this actor should use physics to control position and orientation.
	bool m_isFlying = false;							// Specifies whether the actor can come off the ground or not. Non-flying actors should have their z-coordinate set to zero each frame.
	float m_walkSpeed = 0.f;							// Maximum speed at which the actor moves normally.
	float m_runSpeed = 0.f;								// Maximum speed at which the actor moves when sprinting.
	float m_drag = 0.f;									// Scalar value used to determine how much to slow down actor movement each frame. Will be negated and multiplied by velocity during physics simulation.
	float m_turnSpeed = 0.f;							// Maximum rate at which the actor can turn, in degrees per second.

	// ---------------------------------------------------------------------------------------------------------------------------------------
	// Camera Stats
	float m_eyeHeight = 0.75f;
	float m_cameraFOVDegrees = 60.0f;

	// ---------------------------------------------------------------------------------------------------------------------------------------
	// AI
	bool m_isAIEnabled = false;							// If true, this actor should have an AI controller created and possess it when spawned.
	float m_sightRadius = 0.f;							// Maximum range at which this actor can see potential targets.
	float m_sightAngle = 0.f;							// Angle relative to the actor forward direction within which this actor can see potential targets, in degrees. 

	// ---------------------------------------------------------------------------------------------------------------------------------------
	// Weapon
	std::vector<WeaponDefinition*> m_weaponName;			// Definition name of the weapon to add to this actor when it is spawned.
	std::vector<std::string> m_weaponNames;

public:
	static std::vector<ActorDefinition*> s_definitions;
};