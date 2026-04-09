#pragma once

#include "Game/ActorDefinition.hpp"
#include "Game/AI.hpp"
#include "Game/Controller.hpp"
#include "Game/Map.hpp"
#include "Game/SpawnInfo.hpp"
#include "Game/Weapon.hpp"

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Math/Vec3.hpp"

#include <vector>

struct ActorState
{
	bool m_isAlive = false;
	bool m_isDestroyed = false;
};

class Controller;

//-------------------------------------------------------------------------
class Actor
{
public:
	Actor();	// Create all weapons in our actor definition, add them to our inventory, and set our equipped weapon to be the first one in the list. Create an AI controller if we are AI enabled. Create geometry if we are visible.
	Actor(Map* owner);
	Actor(Map* owner, const SpawnInfo& spawnInfo);
	//Actor(Map* owner, float radius, float height, Vec3 position, EulerAngles orientation = EulerAngles(0.f, 0.f, 0.f), Rgba8 color = Rgba8::WHITE, bool isStatic = true);
	~Actor();
	
	void AssignActorDebugColor();

	void Update(float deltaSeconds);
	void UpdatePhysics(float deltaSeconds);						// Perform physics processing if the actor is simulated. Set velocity Z-components to zero for non-flying actors. Add a drag force equal to our drag times our negative current velocity. Integrate acceleration, velocity, and position then clear out acceleration for next frame.
	void Attack(float deltaSeconds, float damangeAmount);		// Fire our currently equipped weapon.
	void TakeDamage(float deltaSeconds, float amount);			// Take damage, handle dying due to health dropping below zero, and notify our controller of the source.
	void AddForce(float deltaSeconds, float force);				// Add a force to our acceleration to be used next frame. Must be called every frame to apply continual force over time.
	void AddInpulse(float deltaSeconds, float impulse);			// Add an impulse force by changing our current velocity by the specified amount.
	
	void OnCollide(float deltaSeconds);							// Callback for actors to die, do damage, and impart impulse on collision.
	void OnPossessed();											// Callback for actors when possessed by a controller.
	void OnUnpossessed();										// Callback for actors when unpossessed by a controller.

	void MoveInDirection(Vec3 direction, float moveSpeed);		// Move in a specified direction at a specified speed. Movement will be done by physics simulation so add a force to make the actor move. Force should be equal in magnitude to the speed times our drag, to give us enough acceleration to overcome drag. Caller is trusted to set a speed within our limits.
	void TurnInDirection(Vec3 direction, float turnSpeed);		// Turn in the shortest possible path in the supplied direction, up to a maximum that must also be provided. Set the actor orientation directly rather than using angular velocity or other physics simulation. The caller is trusted to determine the maximum amount to turn based on turn rate and delta seconds. 

	void EquipWeapon(Weapon* weapon);							// Need this and other functions to handle equipping and firing different weapons in our inventory.

	void Render() const;
	Mat44 GetModelMatrix() const;

	void SetPosition(Vec3 position);
	void SetOrientation(EulerAngles orientation);
	void SetColor(Rgba8 color);
	void SetIsStatic(bool isStatic);

	Vec3 GetPosition() const;
	EulerAngles GetOrientation() const;
	Rgba8 GetColor() const;
	bool IsStatic() const;

	float getPhysicsRadius() const;
	float getPhysicsHeight() const;

public:
	ActorHandle*			m_handle			= nullptr;		// This actor's handle, assigned by the map when this actor was spawned.
	ActorDefinition*		m_actorDefinition	= nullptr;		// A reference to our actor definition.
	Map*					m_map				= nullptr;		// Reference to the map that spawned us.
		
protected:
	Vec3					m_position;							// 3D position, as a Vec3, in world units.
	EulerAngles				m_orientation;						// 3D orientation, as EulerAngles, in degrees.
	Vec3					m_velocity;							// 3D velocity, as a Vec3, in world units per second.
	Vec3					m_acceleration;						// 3D acceleration, as a Vec3, in world units per second squared.
	std::vector<Vertex>		m_vertex;							// If visible, we will need vertexes and any other information necessary for rendering.
	std::vector < Weapon*>  m_weapons;							// Any data needed to keep track of the current weapons in our inventory, as well as our currently selected weapon.
	Weapon*					m_activeWeapon = nullptr;
	Actor*					m_owner = nullptr;					// Only applies to projectile actors. Actor that fired this projectile, for purposes of collision filtering.
	
	ActorState				m_actorState = ActorState();		// Any data needed to track if and how long we have been dead.
	int						m_health = 1;						// Current health.
	Controller*				m_controller = nullptr;				// A reference to the controller currently possessing us, if any.
	AI*						m_aiController = nullptr;			// A reference to our default AI controller, if any. Used to keep track of our AI controller if the player possesses this actor, in which case he pushes the AI out of the way until he releases possession.

private:	// TODO: Delete as these may be unused
	Rgba8					m_debugActorColor			= Rgba8::WHITE;
	bool					m_isStatic				= false;
};