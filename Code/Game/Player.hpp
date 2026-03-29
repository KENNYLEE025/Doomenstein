#pragma once

#include "Engine/Renderer/Camera.hpp"
#include "Game/Game.hpp"


//-------------------------------------------------------------------------
class Player
{
public:
	Player(Game* owner);
	~Player();

	void Update(float deltaSeconds);
	void Render() const;

	Camera& GetCamera();
	Camera const& GetCamera() const;

	Vec3 GetForward() const;

public:
	Vec3 m_cameraPosition;
	EulerAngles m_cameraOrientation;

	Vec3 m_playerPosition;
	EulerAngles m_playerOrientation;

private:
	void ApplyCameraMovementViaInput(float deltaSeconds);

private:
	Camera m_camera;
	Game* m_game;
};