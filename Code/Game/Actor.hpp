#pragma once

#include "Game/ActorDefinition.hpp"
#include "Game/AI.hpp"
#include "Game/Map.hpp"
#include "Game/SpawnInfo.hpp"
#include "Game/Weapon.hpp"

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Math/Vec3.hpp"

#include <vector>

//-------------------------------------------------------------------------
class Controller;
class Weapon;

//-------------------------------------------------------------------------
class Actor
{
public:
	Actor() = default;
	Actor(Map* owner, const SpawnInfo& spawnInfo);										// Create all weapons in our actor definition, add them to our inventory, and set our equipped weapon to be the first one in the list. Create an AI controller if we are AI enabled. Create geometry if we are visible.
	~Actor();
	
	//-------------------------------------------------------------------------
	// Actor Initialization Functions
	void					AssignActorDebugColor();
	void					AssignWeaponsToActor();
	void					AssignActorSpawnState();
	void					SetActorLiveState();
	void					AssignAIIfEnabled();
	void					SetActorSFXVolume();

	//-------------------------------------------------------------------------
	// Actor Update Functionss
	void					Update(float deltaSeconds);
	void					UpdateActor_AI(float deltaSeconds);
	void					UpdateActor_Weapon(float deltaSeconds);
	void					UpdateActor_Physics(float deltaSeconds);					// Perform physics processing if the actor is simulated. Set velocity Z-components to zero for non-flying actors. Add a drag force equal to our drag times our negative current velocity. Integrate acceleration, velocity, and position then clear out acceleration for next frame.				
	void					UpdateActor_Animations(float deltaSeconds);
	void					UpdateActor_AttackAnimation(float deltaSeconds);
	void					UpdateActor_OnDeath(float deltaSeconds);
	void					UpdateActor_OnVoidLevelZ();
	void					UpdateActor_Lifetime(float deltaSeconds);

	//-------------------------------------------------------------------------
	// Actor Utility Functions
	void					Attack(float deltaSeconds);									// Fire our currently equipped weapon.
	void					TakeDamage(Actor* damagedBy, float amount);					// Take damage, handle dying due to health dropping below zero, and notify our controller of the source.
	void					UpdateKillDeathCountersFromOtherPlayers(Actor* damagedBy);
	void					SetActorDeathStates();
	void					AddForce(Vec3 const& force);								// Add a force to our acceleration to be used next frame. Must be called every frame to apply continual force over time.
	void					AddImpulse(Vec3 const& impulse);							// Add an impulse force by changing our current velocity by the specified amount.

	//-------------------------------------------------------------------------
	// Actor "@EventHandler" Functions 
	void					OnCollide(Actor* collidedActor);							// Callback for actors to die, do damage, and impart impulse on collision.
	void					OnPossessed();												// Callback for actors when possessed by a controller.
	void					OnUnpossessed();											// Callback for actors when unpossessed by a controller.

	//-------------------------------------------------------------------------
	// Actor Direction Functions
	void					MoveInDirection(Vec3 direction, float moveSpeed);			// Move in a specified direction at a specified speed. Movement will be done by physics simulation so add a force to make the actor move. Force should be equal in magnitude to the speed times our drag, to give us enough acceleration to overcome drag. Caller is trusted to set a speed within our limits.
	void					TurnInDirection(Vec3 direction, float turnSpeed);			// Turn in the shortest possible path in the supplied direction, up to a maximum that must also be provided. Set the actor orientation directly rather than using angular velocity or other physics simulation. The caller is trusted to determine the maximum amount to turn based on turn rate and delta seconds. 

	//-------------------------------------------------------------------------
	// Actor Weapons Functions
	int						GetActiveWeaponIndex() const;
	void					EquipWeapon(Weapon* weapon);
	void					EquipWeapon(int weaponIndex);
	void					EquipNextWeapon();
	void					EquipPreviousWeapon();

	//-------------------------------------------------------------------------
	// Render + Debug Render Functions
	void					Render() const;
	void					RenderDebugActor() const;
	void					Render_ActorBillboard() const;
	Mat44					GetModelMatrix() const;
	AABB2					GetSpriteUVsForCurrentAnimation() const;
	void					AddVertsForHitbox3D(std::vector<Vertex>& verts, Vec3 const& start, Vec3 const& end, float radius, Rgba8 const& color, AABB2 const& UVs = AABB2::ZERO_TO_ONE, int numSlices = 16, float angularOffsetDegrees = 0.f) const;
	void					AddVertsForBeak3D(std::vector<Vertex>& verts, Vec3 const& start, Vec3 const& end, float radius, Rgba8 const& color, AABB2 const& UVs = AABB2::ZERO_TO_ONE, int numSlices = 16, float angularOffsetDegrees = 0.f) const;

	//-------------------------------------------------------------------------
	// Mutator Functions
	void					SetPosition(Vec3 position);
	void					SetOrientation(EulerAngles orientation);
	void					SetColor(Rgba8 color);

	//-------------------------------------------------------------------------
	// Accessor Functions
	Vec3					GetPosition() const;
	EulerAngles				GetOrientation() const;
	Rgba8					GetColor() const;
	bool					IsStatic() const;
	float					GetPhysicsRadius() const;
	float					GetPhysicsHeight() const;

	//-------------------------------------------------------------------------
	// Actor Jump Functions
	void					RequestJump();
	void					Jump();
	void					UpdateVerticalPhysics(float deltaSeconds);
	void					MoveVerticallyAndCollide(float deltaZ);

	//-------------------------------------------------------------------------
	// Helper Functions
	bool					IsActorOutOfWorld() const;				// Z-level bounds check

public:
	ActorHandle				m_handle;								// This actor's handle, assigned by the map when this actor was spawned.
	ActorDefinition*		m_actorDefinition			= nullptr;	// A reference to our actor definition.
	Map*					m_map						= nullptr;	// Reference to the map that spawned us.
	
	Controller*				m_controller				= nullptr;	// A reference to the controller currently possessing us, if any.
	AI*						m_aiController				= nullptr;	// A reference to our default AI controller, if any. Used to keep track of our AI controller if the player possesses this actor, in which case he pushes the AI out of the way until he releases possession.
#pragma region actor timer variables
	float					m_corpseTimer				= 0.f;	
	float					m_fireCooldownTimer			= 0.f;
	float					m_animationTime				= 0.f;
	float					m_jumpCooldownSeconds		= 0.f;
#pragma region actor timer variables

#pragma region actor stats variables
	int						m_health					= 1;		// Current health.
	Vec3					m_position;								// 3D position, as a Vec3, in world units.
	EulerAngles				m_orientation;							// 3D orientation, as EulerAngles, in degrees.
	Vec3					m_velocity;								// 3D velocity, as a Vec3, in world units per second.
	Vec3					m_previousVelocity			= Vec3::ZERO;
	Vec3					m_acceleration;							// 3D acceleration, as a Vec3, in world units per second squared.
	std::vector<Vertex>		m_vertex;								// If visible, we will need vertexes and any other information necessary for rendering.
	std::vector <Weapon*>	m_weapons;								// Any data needed to keep track of the current weapons in our inventory, as well as our currently selected weapon.
	Weapon*					m_activeWeapon				= nullptr;	
	Actor*					m_owner						= nullptr;	// Only applies to projectile actors. Actor that fired this projectile, for purposes of collision filtering.
	
	ActorState				m_currentState				= IDLE;
	float					m_stateTimer				= 0.f;

	bool					m_isAlive					= false;
	bool					m_isDestroyed				= false;
	Rgba8					m_debugActorColor			= Rgba8::WHITE;
	bool					m_isStatic					= false;

#pragma endregion actor stats variables
	
#pragma region gold variables
public:
	float					m_verticalVelocity			= 0.f;
	bool					m_isOnGround				= false;
	bool					m_wantsToJump				= false;
	
	float					m_soundFXVolume				= 0.5f;
	
	float					m_lifetimeTimer = 0.f;
public:
	static constexpr float	JUMP_INITIAL_VELOCITY_PER_TICK	= 0.42f;
	static constexpr float	GRAVITY_PER_TICK				= 0.08f;
	static constexpr float	VERTICAL_DRAG					= 0.98f;
	static constexpr float	VERTICAL_STOP_EPSILON			= 0.005f;
	static constexpr float	JUMP_COOLDOWN_SECONDS			= 0.10f;

#pragma endregion gold variables
};