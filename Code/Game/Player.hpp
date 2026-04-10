#pragma once

#include "Engine/Renderer/Camera.hpp"
#include "Game/Game.hpp"

//-------------------------------------------------------------------------
enum PlayerMode
{
	PLAYER_MODE_ACTOR,
	PLAYER_MODE_CAMERA
};

//-------------------------------------------------------------------------
class Player : public Controller
{
public:
	Player(Game* owner);
	~Player();

	void				Update(float deltaSeconds) override;
	void				Render() const;

	void				UpdateInput(float deltaSeconds);	// Perform input processing for controlling actors and free-fly camera mode.
	void				UpdateCamera();					// Update our camera settings, taking in to account actor eye height and field of vision.

	Camera&				GetCamera();
	Camera const&		GetCamera() const;

	Vec3				GetCameraForward() const;

	void				SetPlayerMode(PlayerMode playerMode);
	PlayerMode			GetPlayerMode() const;

	float				GetPhysicsHeight() const;
	float				GetPhysicsRadius() const;

	void				SetPhysicsHeight(float height);
	void				SetPhysicsRadius(float radius);
	

public:
	PlayerMode m_playerMode = PLAYER_MODE_CAMERA;	//TODO: Change ACTOR to PLAYER

	Vec3			m_cameraPosition;		// Our camera. Used as the world camera when rendering.
	EulerAngles		m_cameraOrientation;	// 3D position, separate from our actor so that we have a transform for the free-fly camera, as a Vec3, in world units.

private:
	void			UpdateCameraInput(float deltaSeconds);
	void			UpdatePossessedActorInput(float deltaSeconds);
private:
	Camera m_camera;
	Game* m_game;
};