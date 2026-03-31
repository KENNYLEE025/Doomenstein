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

	Vec3				GetForward() const;

	void				SetPlayerController(PlayerController controller);
	PlayerController	GetPlayerController() const;

public:
	Vec3			m_cameraPosition;
	EulerAngles		m_cameraOrientation;

	Vec3			m_playerPosition;
	EulerAngles		m_playerOrientation;

	PlayerController m_controller = CAMERA;

private:
	void			ApplyMovementFromInput(float deltaSeconds); 

private:
	Camera m_camera;
	Game* m_game;
};