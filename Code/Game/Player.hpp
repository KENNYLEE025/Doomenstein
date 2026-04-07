#pragma once

#include "Engine/Renderer/Camera.hpp"
#include "Game/Game.hpp"

//-------------------------------------------------------------------------
enum PlayerController
{
	ACTOR,
	CAMERA
};

//-------------------------------------------------------------------------
class Player
{
public:
	Player(Game* owner);
	~Player();

	void				Update(float deltaSeconds);
	void				Render() const;

	void				UpdateControllerFromInput();	// Perform input processing for controlling actors and free-fly camera mode.
	void				UpdateCamera();					// Update our camera settings, taking in to account actor eye height and field of vision.

	Camera&				GetCamera();
	Camera const&		GetCamera() const;

	Vec3				GetCameraForward() const;

	void				SetPlayerController(PlayerController controller);
	PlayerController	GetPlayerController() const;

	float				GetPhysicsHeight() const;
	float				GetPhysicsRadius() const;

	void				SetPhysicsHeight(float height);
	void				SetPhysicsRadius(float radius);
	

public:
	PlayerController m_controller = CAMERA;	//TODO: Change ACTOR to PLAYER

	Vec3			m_cameraPosition;		// Our camera. Used as the world camera when rendering.
	EulerAngles		m_cameraOrientation;	// 3D position, separate from our actor so that we have a transform for the free-fly camera, as a Vec3, in world units.

	float m_physicsRadius = 0.1f;
	float m_physicsHeight = 0.35f;

private:
	void			ApplyMovementFromInput(float deltaSeconds); 

private:
	Camera m_camera;
	Game* m_game;
};