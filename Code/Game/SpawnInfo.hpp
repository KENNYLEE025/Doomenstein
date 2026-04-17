#pragma once

#include "Engine/Math/Vec3.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Game/Actor.hpp"

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
class SpawnInfo
{
public:
	SpawnInfo() = default;
	~SpawnInfo();

	SpawnInfo(XmlElement const& element);

	void ResolveActorDefinition();

public:
	ActorDefinition* m_definition = nullptr;	
	Actor* m_owner = nullptr;
	std::string m_actorName = "";					// Name of the actor definition for the actor to spawn at this spawn point.
	
	Vec3 m_position = Vec3::ZERO;					// Initial 3D position of this actor, as a Vec3, in world units.
	Vec3 m_velocity = Vec3::ZERO;					// Initial 3D velocity to be imparted to this actor, as a Vec3, in world units per second. For use with projectile actors.
	EulerAngles m_orientation;						// Initial 3D orientation of this actor, as Euler angles, in degrees.
};