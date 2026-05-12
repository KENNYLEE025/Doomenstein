#pragma once

#include "Game/Game.hpp"
#include "Engine/Input/XBoxController.hpp"
#include "Engine/Renderer/Camera.hpp"

#include <string>
#include <vector>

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
	void				UpdateInput(float deltaSeconds);	// Perform input processing for controlling actors and free-fly camera mode.
	void				UpdateActorInput_Debug();
	void				UpdateDamagePulse(float deltaSeconds);
	void				UpdateDebugRaycasts();
	void				UpdateCamera();					// Update our camera settings, taking in to account actor eye height and field of vision.
	void				UpdateScreenCamera();
	
	void				Render() const;
	
	void				SwitchPlayerMode();
	void				ClearFOVOverride();

	Camera&				GetCamera();
	Camera const&		GetCamera() const;
	Camera&				GetScreenCamera();
	Camera const&		GetScreenCamera() const;
	Vec3				GetCameraForward() const;
	PlayerMode			GetPlayerMode() const;	
	float				GetFOV() const;

	void				SetPlayerMode(PlayerMode playerMode);
	void				SetViewport(AABB2 const& viewport);
	void				SetFOV(float fovDegrees);

public:
	PlayerMode			m_playerMode = PLAYER_MODE_CAMERA;
	Vec3				m_cameraPosition;		// Our camera. Used as the world camera when rendering.
	EulerAngles			m_cameraOrientation;	// 3D position, separate from our actor so that we have a transform for the free-fly camera, as a Vec3, in world units.

	float				m_fovDegrees = 60.f;
	bool				m_canOverrideFOV = false;

	int					m_playerIndex = -1;
	int					m_controllerIndex = 1;

	float				m_damageTintPulseTimer = 0.f;
	float				m_damageTintPulseDuration = 0.35f;
	int					m_lastKnownHealth = -1;
	Actor*				m_lastObservedActor = nullptr;

	int					m_numKills = 0;
	int					m_numDeaths = 0;

	AABB2				m_viewport;

private:
	// Keyboard updates
	void				UpdateCameraInput_Keyboard(float deltaSeconds);
	void				UpdateCameraInput(float deltaSeconds);
	void				UpdateWeaponSwitching_Keyboard(Actor* actor);
	void				UpdateActorInput_Keyboard(Actor* actor, float deltaSeconds);

	// Controller updates
	void				UpdateCameraInput_Controller(float deltaSeconds);
	void				UpdateActorInput_Controller (Actor* actor, float deltaSeconds);
	void				UpdateWeaponSwitching_Controller(Actor* actor, XBoxController controller);

	void				DebugPossessNextActor();

private:
	Camera m_camera;
	Camera m_screenCamera;
	Game* m_game;
};