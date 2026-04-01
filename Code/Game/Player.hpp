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

	void				UpdateControllerFromInput();

	Camera&				GetCamera();
	Camera const&		GetCamera() const;

	Vec3				GetPlayerForward() const;
	Vec3				GetCameraForward() const;

	void				SetPlayerController(PlayerController controller);
	PlayerController	GetPlayerController() const;

	void				SetPlayerPosition(Vec3 position);
	Vec3				GetPlayerPosition() const;

	float				GetPhysicsHeight() const;
	float				GetPhysicsRadius() const;

	void				SetPhysicsHeight(float height);
	void				SetPhysicsRadius(float radius);
	

public:
	Vec3			m_cameraPosition;
	EulerAngles		m_cameraOrientation;

	Vec3			m_playerPosition;
	EulerAngles		m_playerOrientation;

	PlayerController m_controller = CAMERA;

	float m_physicsRadius = 0.1f;
	float m_physicsHeight = 0.35f;

private:
	void			ApplyMovementFromInput(float deltaSeconds); 

private:
	Camera m_camera;
	Game* m_game;
};