#include "Game/Player.hpp"

#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Game/Map.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Window/Window.hpp"

//-------------------------------------------------------------------------
static float const MOVE_SPEED = 1.f;
static float const SPEED_FACTOR = 15.f;
static float const CONTROLLER_TURN_SPEED = 120.f;
static float const MOUSE_DEGREES_PER_DELTA = 0.075f;
static float const ROLL_DEGREES_PER_SECOND = 90.f;
static float const MIN_PITCH = -85.f;
static float const MAX_PITCH = 85.f;
static float const MIN_ROLL = -45.f;
static float const MAX_ROLL = 45.f;

//-------------------------------------------------------------------------
Player::Player(Game* owner)
	: m_game(owner)
{
	m_cameraPosition = Vec3::ZERO;
	m_cameraOrientation = EulerAngles(0.f, 0.f, 0.f);

	float const fov = 60.f;
	float zNear = 0.1f;
	float zFar = 100.f;

	m_camera.SetCameraMode(eMode_Perspective);
	float clientX = (float)g_engine->m_window->GetClientDimensions().x;
	float clientY = (float)g_engine->m_window->GetClientDimensions().y;
	float clientAspect = clientX / clientY;
	m_camera.SetPerspectiveView(clientAspect, fov, zNear, zFar);

	Mat44 cameraToRender;
	cameraToRender.SetIJKT3D(
		Vec3(0.f, 0.f, 1.f),
		Vec3(-1.f, 0.f, 0.f),
		Vec3(0.f, 1.f, 0.f),
		Vec3(0.f, 0.f, 0.f)
	);
	m_camera.SetCameraToRenderTransform(cameraToRender);
	m_camera.SetPositionAndOrientation(m_cameraPosition, m_cameraOrientation);

	if (m_game != nullptr)
	{
		m_map = m_game->m_currentMap;
	}
}

//-------------------------------------------------------------------------
Player::~Player()
{

}

//-------------------------------------------------------------------------
void Player::Update(float deltaSeconds)
{
	if (m_game != nullptr)
	{
		m_map = m_game->m_currentMap;
	}

	UpdateInput(deltaSeconds);
	UpdateCamera();		
	UpdateScreenCamera();
	UpdateDebugRaycasts();
	UpdateDamagePulse(deltaSeconds);
}

//-------------------------------------------------------------------------
void Player::Render() const
{
}

//-------------------------------------------------------------------------
void Player::UpdateInput(float deltaSeconds)
{
	// Disable Free-Fly Mode and  if 2P mode is set
	if (m_game != nullptr && m_game->m_players.size() > 1)
	{
		m_playerMode = PLAYER_MODE_ACTOR;
	}
	else
	{
		UpdateActorInput_Debug();
	}
	

	bool isKeyboardPlayer = (m_controllerIndex == -1);
	if (m_playerMode == PLAYER_MODE_CAMERA)
	{
		if (isKeyboardPlayer)
		{
			UpdateCameraInput_Keyboard(deltaSeconds);
		}
		else
		{
			UpdateCameraInput_Controller(deltaSeconds);
		}
	}
	else
	{
		if (isKeyboardPlayer)
		{
			UpdateActorInput_Keyboard(GetActor(), deltaSeconds);
		}
		else
		{
			UpdateActorInput_Controller(GetActor(), deltaSeconds);
		}
	}
}

//-------------------------------------------------------------------------
void Player::UpdateActorInput_Debug()
{
	if (g_engine->m_input->wasKeyJustPressed('N'))
	{
		DebugPossessNextActor();
	}
	if (g_engine->m_input->wasKeyJustPressed('F'))
	{
		SwitchPlayerMode();
	}
}

//-------------------------------------------------------------------------
void Player::UpdateDamagePulse(float deltaSeconds)
{
	Actor* actor = GetActor();

	if (actor == nullptr || actor->m_actorDefinition == nullptr)
	{
		m_lastObservedActor = nullptr;
		m_lastKnownHealth = -1;
		m_damageTintPulseTimer = 0.f;
		return;
	}

	// New possessed actor, respawned actor, or first frame observing this actor.
	// Reset baseline so respawning does not trigger a fake damage pulse.
	if (actor != m_lastObservedActor)
	{
		m_lastObservedActor = actor;
		m_lastKnownHealth = actor->m_health;
		m_damageTintPulseTimer = 0.f;
		return;
	}

	if (actor->m_isAlive && actor->m_health < m_lastKnownHealth)
	{
		m_damageTintPulseTimer = m_damageTintPulseDuration;
	}

	m_lastKnownHealth = actor->m_health;

	if (m_damageTintPulseTimer > 0.f)
	{
		m_damageTintPulseTimer -= deltaSeconds;
		if (m_damageTintPulseTimer < 0.f)
		{
			m_damageTintPulseTimer = 0.f;
		}
	}
}

//-------------------------------------------------------------------------
void Player::SwitchPlayerMode()
{
	if (m_playerMode == PLAYER_MODE_ACTOR)
	{
		m_playerMode = PLAYER_MODE_CAMERA;
	}
	else
	{
		m_playerMode = PLAYER_MODE_ACTOR;
	}
}

//-------------------------------------------------------------------------
void Player::ClearFOVOverride()
{
	m_canOverrideFOV = false;
}

//-------------------------------------------------------------------------
void Player::UpdateCamera()
{
	IntVec2 clientSide = g_engine->m_window->GetClientDimensions();
	float viewportWidth = (m_viewport.m_maxs.x - m_viewport.m_mins.x) * (float)clientSide.x;
	float viewportHeight = (m_viewport.m_maxs.y - m_viewport.m_mins.y) * (float)clientSide.y;
	float viewportAspect = viewportWidth / viewportHeight;

	float fovDegrees = m_fovDegrees;
	float zNear = 0.1f;
	float zFar = 100.f;

	if (m_playerMode == PLAYER_MODE_CAMERA)
	{
		m_camera.SetPerspectiveView(viewportAspect, m_fovDegrees, zNear, zFar);
		m_camera.SetPositionAndOrientation(m_cameraPosition, m_cameraOrientation);
		return;
	}

	Actor* actor = GetActor();
	if (actor == nullptr || actor->m_actorDefinition == nullptr)
	{
		m_camera.SetPerspectiveView(viewportAspect, fovDegrees, zNear, zFar);
		m_camera.SetPositionAndOrientation(m_cameraPosition, m_cameraOrientation);
		return;
	}

	float eyeHeight = actor->m_actorDefinition->m_eyeHeight;

	if (m_canOverrideFOV)
	{
		fovDegrees = m_fovDegrees;
	}
	else
	{
		fovDegrees = actor->m_actorDefinition->m_cameraFOVDegrees;
		m_fovDegrees = fovDegrees;
	}

	Vec3 actorPosition = actor->GetPosition();
	EulerAngles actorOrientation = actor->GetOrientation();

	float cameraZ = actorPosition.z + eyeHeight;
	if (!actor->m_isAlive)
	{
		float deathDropDuration = 1.f;
		float parametricTime = GetClamped(actor->m_corpseTimer / deathDropDuration, 0.f, 1.f);

		float startZ = actorPosition.z + eyeHeight;
		float endZ = actorPosition.z;

		cameraZ = Interpolate(startZ, endZ, parametricTime);
	}

	Vec3 cameraPosition(actorPosition.x, actorPosition.y, cameraZ);

	m_camera.SetPerspectiveView(viewportAspect, fovDegrees, 0.1f, 100.f);
	m_camera.SetPositionAndOrientation(cameraPosition, actorOrientation);

	m_cameraPosition = cameraPosition;
	m_cameraOrientation = actorOrientation;
}

//-------------------------------------------------------------------------
void Player::UpdateScreenCamera()
{
	m_screenCamera.SetViewport(m_viewport);

	m_screenCamera.SetOrthoView(Vec2(0.f, 0.f), Vec2(SCREEN_SIZE_X, SCREEN_SIZE_Y));
}

//-------------------------------------------------------------------------
Camera& Player::GetCamera()
{
	return m_camera;
}

//-------------------------------------------------------------------------
Camera const& Player::GetCamera() const
{
	return m_camera;
}

//-------------------------------------------------------------------------
Camera& Player::GetScreenCamera()
{
	return m_screenCamera;
}

//-------------------------------------------------------------------------
Camera const& Player::GetScreenCamera() const
{
	return m_screenCamera;
}

//-------------------------------------------------------------------------
Vec3 Player::GetCameraForward() const
{
	if (m_playerMode == PLAYER_MODE_ACTOR)
	{
		Actor* actor = GetActor();
		if (actor != nullptr)
		{
			return actor->GetOrientation().GetForwardDir_IFwd_JLeft_KUp();
		}
	}

	return m_cameraOrientation.GetForwardDir_IFwd_JLeft_KUp();
}

//-------------------------------------------------------------------------
void Player::SetPlayerMode(PlayerMode playerMode)
{
	m_playerMode = playerMode;
}

//-------------------------------------------------------------------------
PlayerMode Player::GetPlayerMode() const
{
	return m_playerMode;
}

//-------------------------------------------------------------------------
float Player::GetFOV() const
{
	return m_fovDegrees;
}

//-------------------------------------------------------------------------
void Player::SetViewport(AABB2 const& viewport)
{
	m_viewport = viewport;
	m_camera.SetViewport(viewport);
	m_screenCamera.SetViewport(viewport);
}

//-------------------------------------------------------------------------
void Player::SetFOV(float fovDegrees)
{
	m_fovDegrees = GetClamped(fovDegrees, 30.f, 110.f);
	m_canOverrideFOV = true;
}

//-------------------------------------------------------------------------
void Player::UpdateDebugRaycasts()
{
	if (m_map == nullptr)
	{
		return;
	}
	
	if (m_playerMode == PLAYER_MODE_CAMERA && g_engine->m_input->wasKeyJustPressed(KEYCODE_LEFT_MOUSE_BUTTON))
	{
		Vec3 rayStart = m_cameraPosition;
		Vec3 rayForward = GetCameraForward();
		float rayLength = 10.f;

		RaycastResult3D result = m_map->RaycastAll(rayStart, rayForward, rayLength, nullptr);
		m_map->DebugRenderRaycastResult(rayStart, rayForward, rayLength, result);
	}

	if (m_playerMode == PLAYER_MODE_CAMERA && g_engine->m_input->wasKeyJustPressed(KEYCODE_RIGHT_MOUSE_BUTTON))
	{
		Vec3 rayStart = m_cameraPosition;
		Vec3 rayForward = GetCameraForward();
		float rayLength = 0.25f;

		RaycastResult3D result = m_map->RaycastAll(rayStart, rayForward, rayLength, nullptr);
		m_map->DebugRenderRaycastResult(rayStart, rayForward, rayLength, result);
	}
}

//-------------------------------------------------------------------------
void Player::UpdateCameraInput(float deltaSeconds)
{
	XBoxController const& controller = g_engine->m_input->GetController(0);

	// Reset camera transform
	if (g_engine->m_input->wasKeyJustPressed('H') || controller.GetButton(XBOX_BUTTON_START).m_isPressed)
	{
		m_cameraPosition = Vec3(2.5f, 8.5f, 0.5f);
		m_cameraOrientation = EulerAngles(0.f, 0.f, 0.f);
	}

	// Speed boost
	bool isSpeedFactorActivated = g_engine->m_input->isKeyDown(KEYCODE_LSHIFT) || controller.GetButton(XBOX_BUTTON_A).m_isPressed;
	float currentSpeedFactor = MOVE_SPEED;
	if (isSpeedFactorActivated)
	{
		currentSpeedFactor *= SPEED_FACTOR;
	}

	// Mouse / right-stick rotation
	Vec2 mouseDelta = g_engine->m_input->GetCursorClientDelta();
	m_cameraOrientation.m_yawDegrees -= mouseDelta.x * MOUSE_DEGREES_PER_DELTA;
	m_cameraOrientation.m_pitchDegrees += mouseDelta.y * MOUSE_DEGREES_PER_DELTA;

	Vec2 rightStick = controller.GetRightJoystick().GetPosition();
	m_cameraOrientation.m_yawDegrees -= rightStick.x * CONTROLLER_TURN_SPEED * deltaSeconds;
	m_cameraOrientation.m_pitchDegrees -= rightStick.y * CONTROLLER_TURN_SPEED * deltaSeconds;
	m_cameraOrientation.m_pitchDegrees = GetClamped(m_cameraOrientation.m_pitchDegrees, MIN_PITCH, MAX_PITCH);

	// Roll
	float rollInput = 0.f;
	if (g_engine->m_input->isKeyDown('Q')) rollInput -= 1.f;
	if (g_engine->m_input->isKeyDown('E')) rollInput += 1.f;
	rollInput -= controller.GetLeftTrigger();
	rollInput += controller.GetRightTrigger();

	m_cameraOrientation.m_rollDegrees += rollInput * ROLL_DEGREES_PER_SECOND * deltaSeconds;
	m_cameraOrientation.m_rollDegrees = GetClamped(m_cameraOrientation.m_rollDegrees, MIN_ROLL, MAX_ROLL);

	// Movement
	float moveForward = 0.f;
	float moveRight = 0.f;

	if (g_engine->m_input->isKeyDown('W')) moveForward += 1.f;
	if (g_engine->m_input->isKeyDown('S')) moveForward -= 1.f;
	if (g_engine->m_input->isKeyDown('D')) moveRight += 1.f;
	if (g_engine->m_input->isKeyDown('A')) moveRight -= 1.f;

	Vec2 leftStick = controller.GetLeftJoystick().GetPosition();
	moveRight += leftStick.x;
	moveForward += leftStick.y;

	float moveUpWorld = 0.f;
	if (g_engine->m_input->isKeyDown('Z')) moveUpWorld += 1.f;
	if (g_engine->m_input->isKeyDown('C')) moveUpWorld -= 1.f;
	moveUpWorld -= controller.GetButton(XBOX_BUTTON_LB).m_isPressed ? 1.f : 0.f;
	moveUpWorld += controller.GetButton(XBOX_BUTTON_RB).m_isPressed ? 1.f : 0.f;

	Mat44 orientation = m_cameraOrientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 forward = orientation.GetIBasis3D();
	Vec3 left = orientation.GetJBasis3D();
	Vec3 right = -left;

	Vec3 velocity = (forward * moveForward + right * moveRight) * currentSpeedFactor;
	velocity += Vec3(0.f, 0.f, 1.f) * (moveUpWorld * currentSpeedFactor);

	m_cameraPosition += velocity * deltaSeconds;

	if (m_cameraOrientation.m_yawDegrees >= 360.f)
	{
		m_cameraOrientation.m_yawDegrees -= 360.f;
	}
	if (m_cameraOrientation.m_yawDegrees <= -360.f)
	{
		m_cameraOrientation.m_yawDegrees += 360.f;
	}
}

//-------------------------------------------------------------------------
void Player::UpdateCameraInput_Keyboard(float deltaSeconds)
{
	// Reset position
	if (g_engine->m_input->wasKeyJustPressed('H'))
	{
		m_cameraPosition = Vec3(2.5f, 8.5f, 0.5f);
		m_cameraOrientation = EulerAngles(0.f, 0.f, 0.f);
	}

	// Speed factor
	bool isSpeedFactorActivated = g_engine->m_input->isKeyDown(KEYCODE_LSHIFT);
	float currentSpeedFactor = MOVE_SPEED;
	if (isSpeedFactorActivated)
	{
		currentSpeedFactor *= SPEED_FACTOR;
	}

	// Mouse camera orientation
	Vec2 mouseDelta = g_engine->m_input->GetCursorClientDelta();
	m_cameraOrientation.m_yawDegrees -= mouseDelta.x * MOUSE_DEGREES_PER_DELTA;
	m_cameraOrientation.m_pitchDegrees += mouseDelta.y * MOUSE_DEGREES_PER_DELTA;
	
	float rollInput = 0.f;
	if (g_engine->m_input->isKeyDown('Q')) rollInput -= 1.f;
	if (g_engine->m_input->isKeyDown('E')) rollInput += 1.f;
	m_cameraOrientation.m_rollDegrees += rollInput * ROLL_DEGREES_PER_SECOND * deltaSeconds;
	m_cameraOrientation.m_rollDegrees = GetClamped(m_cameraOrientation.m_rollDegrees, MIN_ROLL, MAX_ROLL);

	// Movement XY
	float moveForward = 0.f;
	float moveRight = 0.f;

	if (g_engine->m_input->isKeyDown('W')) moveForward += 1.f;
	if (g_engine->m_input->isKeyDown('S')) moveForward -= 1.f;
	if (g_engine->m_input->isKeyDown('D')) moveRight += 1.f;
	if (g_engine->m_input->isKeyDown('A')) moveRight -= 1.f;

	// Movement Z
	float moveUpWorld = 0.f;
	if (g_engine->m_input->isKeyDown('Z')) moveUpWorld += 1.f;
	if (g_engine->m_input->isKeyDown('C')) moveUpWorld -= 1.f;

	Mat44 orientation = m_cameraOrientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 forward = orientation.GetIBasis3D();
	Vec3 left = orientation.GetJBasis3D();
	Vec3 right = -left;

	Vec3 velocity = (forward * moveForward + right * moveRight) * currentSpeedFactor;
	velocity += Vec3(0.f, 0.f, 1.f) * (moveUpWorld * currentSpeedFactor);

	m_cameraPosition += velocity * deltaSeconds;

	if (m_cameraOrientation.m_yawDegrees >= 360.f)
	{
		m_cameraOrientation.m_yawDegrees -= 360.f;
	}
	if (m_cameraOrientation.m_yawDegrees <= -360.f)
	{
		m_cameraOrientation.m_yawDegrees += 360.f;
	}
}

//-------------------------------------------------------------------------
void Player::UpdateCameraInput_Controller(float deltaSeconds)
{
	XBoxController const& controller = g_engine->m_input->GetController(m_controllerIndex);

	// Reset camera transform
	if (controller.GetButton(XBOX_BUTTON_START).m_isPressed)
	{
		m_cameraPosition = Vec3(2.5f, 8.5f, 0.5f);
		m_cameraOrientation = EulerAngles(0.f, 0.f, 0.f);
	}

	// Speed boost
	bool isSpeedFactorActivated = controller.GetButton(XBOX_BUTTON_A).m_isPressed;
	float currentSpeedFactor = MOVE_SPEED;
	if (isSpeedFactorActivated)
	{
		currentSpeedFactor *= SPEED_FACTOR;
	}

	// Mouse / right-stick rotation
	Vec2 rightStick = controller.GetRightJoystick().GetPosition();
	m_cameraOrientation.m_yawDegrees -= rightStick.x * CONTROLLER_TURN_SPEED * deltaSeconds;
	m_cameraOrientation.m_pitchDegrees -= rightStick.y * CONTROLLER_TURN_SPEED * deltaSeconds;
	m_cameraOrientation.m_pitchDegrees = GetClamped(m_cameraOrientation.m_pitchDegrees, MIN_PITCH, MAX_PITCH);

	// Roll
	float rollInput = 0.f;
	rollInput -= controller.GetLeftTrigger();
	rollInput += controller.GetRightTrigger();

	m_cameraOrientation.m_rollDegrees += rollInput * ROLL_DEGREES_PER_SECOND * deltaSeconds;
	m_cameraOrientation.m_rollDegrees = GetClamped(m_cameraOrientation.m_rollDegrees, MIN_ROLL, MAX_ROLL);

	// Movement
	float moveForward = 0.f;
	float moveRight = 0.f;

	Vec2 leftStick = controller.GetLeftJoystick().GetPosition();
	moveRight += leftStick.x;
	moveForward += leftStick.y;

	float moveUpWorld = 0.f;
	moveUpWorld -= controller.GetButton(XBOX_BUTTON_LB).m_isPressed ? 1.f : 0.f;
	moveUpWorld += controller.GetButton(XBOX_BUTTON_RB).m_isPressed ? 1.f : 0.f;

	Mat44 orientation = m_cameraOrientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 forward = orientation.GetIBasis3D();
	Vec3 left = orientation.GetJBasis3D();
	Vec3 right = -left;

	Vec3 velocity = (forward * moveForward + right * moveRight) * currentSpeedFactor;
	velocity += Vec3(0.f, 0.f, 1.f) * (moveUpWorld * currentSpeedFactor);

	m_cameraPosition += velocity * deltaSeconds;

	if (m_cameraOrientation.m_yawDegrees >= 360.f)
	{
		m_cameraOrientation.m_yawDegrees -= 360.f;
	}
	if (m_cameraOrientation.m_yawDegrees <= -360.f)
	{
		m_cameraOrientation.m_yawDegrees += 360.f;
	}
}

//-------------------------------------------------------------------------
void Player::UpdateActorInput_Keyboard(Actor* actor, float deltaSeconds)
{
	UNUSED(deltaSeconds);
	
	if (actor == nullptr)
	{
		return;
	}

	if (!actor->m_isAlive || m_game == nullptr || m_game->m_gameState == ATTRACT)
	{
		return;
	}

	// ---------------- Rotation / aiming ----------------
	// Mouse aims directly.
	EulerAngles actorOrientation = actor->GetOrientation();

	Vec2 mouseDelta = g_engine->m_input->GetCursorClientDelta();
	actorOrientation.m_yawDegrees -= mouseDelta.x * MOUSE_DEGREES_PER_DELTA;
	actorOrientation.m_pitchDegrees += mouseDelta.y * MOUSE_DEGREES_PER_DELTA;

	actorOrientation.m_pitchDegrees = GetClamped(actorOrientation.m_pitchDegrees, MIN_PITCH, MAX_PITCH);
	actorOrientation.m_rollDegrees = 0.f;

	if (actorOrientation.m_yawDegrees >= 360.f)
	{
		actorOrientation.m_yawDegrees -= 360.f;
	}
	if (actorOrientation.m_yawDegrees <= -360.f)
	{
		actorOrientation.m_yawDegrees += 360.f;
	}
	actor->SetOrientation(actorOrientation);

	// ---------------- Movement ----------------
	float moveForward = 0.f;
	float moveRight = 0.f;

	if (g_engine->m_input->isKeyDown('W')) moveForward += 1.f;
	if (g_engine->m_input->isKeyDown('S')) moveForward -= 1.f;
	if (g_engine->m_input->isKeyDown('D')) moveRight += 1.f;
	if (g_engine->m_input->isKeyDown('A')) moveRight -= 1.f;

	// Sprint uses runSpeed, otherwise walkSpeed.
	bool isSprinting = g_engine->m_input->isKeyDown(KEYCODE_LSHIFT);
	float moveSpeed = isSprinting ? actor->m_actorDefinition->m_runSpeed : actor->m_actorDefinition->m_walkSpeed;

	// XY movement (ignore z)
	float yawDegrees = actor->m_orientation.m_yawDegrees;
	Vec3 forwardXY = Vec3(CosDegrees(yawDegrees), SinDegrees(yawDegrees), 0.f);
	Vec3 leftXY = Vec3(-SinDegrees(yawDegrees), CosDegrees(yawDegrees), 0.f);
	Vec3 rightXY = -leftXY;

	Vec3 moveDirection = (forwardXY * moveForward) + (rightXY * moveRight);
	if (moveDirection.GetLengthSquared() > 1.f)
	{
		moveDirection = moveDirection.GetNormalized();
	}

	if (moveDirection.GetLengthSquared() > 0.f)
	{
		actor->MoveInDirection(moveDirection, moveSpeed);
	}

	if (g_engine->m_input->isKeyDown(KEYCODE_SPACE))
	{
		actor->RequestJump();
	}

	if (g_engine->m_input->isKeyDown(KEYCODE_LEFT_MOUSE_BUTTON))
	{
		actor->Attack(deltaSeconds);
	}

	UpdateWeaponSwitching_Keyboard(actor);
}

//-------------------------------------------------------------------------
void Player::UpdateWeaponSwitching_Keyboard(Actor* actor)
{
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_LEFTARROW))
	{
		actor->EquipPreviousWeapon();
	}

	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_RIGHTARROW))
	{
		actor->EquipNextWeapon();
	}

	if (g_engine->m_input->wasKeyJustPressed('1'))
	{
		actor->EquipWeapon(0);
	}

	if (g_engine->m_input->wasKeyJustPressed('2'))
	{
		actor->EquipWeapon(1);
	}
}

//-------------------------------------------------------------------------
void Player::UpdateActorInput_Controller(Actor* actor, float deltaSeconds)
{
	if (actor == nullptr)
	{
		UpdateCameraInput_Controller(deltaSeconds);
		return;
	}

	if (!actor->m_isAlive || m_game == nullptr || m_game->m_gameState == ATTRACT)
	{
		return;
	}

	XBoxController controller = g_engine->m_input->GetController(m_controllerIndex);
	EulerAngles actorOrientation = actor->GetOrientation();

	Vec2 rightStick = controller.GetRightJoystick().GetPosition();
	actorOrientation.m_yawDegrees -= rightStick.x * CONTROLLER_TURN_SPEED * deltaSeconds;
	actorOrientation.m_pitchDegrees -= rightStick.y * CONTROLLER_TURN_SPEED * deltaSeconds;

	actorOrientation.m_pitchDegrees = GetClamped(actorOrientation.m_pitchDegrees, MIN_PITCH, MAX_PITCH);
	actorOrientation.m_rollDegrees = 0.f;

	if (actorOrientation.m_yawDegrees >= 360.f) actorOrientation.m_yawDegrees -= 360.f;
	if (actorOrientation.m_yawDegrees <= -360.f) actorOrientation.m_yawDegrees += 360.f;

	actor->SetOrientation(actorOrientation);

	Vec2 leftStick = controller.GetLeftJoystick().GetPosition();

	float moveForward = leftStick.y;
	float moveRight = leftStick.x;

	bool isSprinting = controller.GetButton(XBOX_BUTTON_A).m_isPressed;
	float moveSpeed = isSprinting
		? actor->m_actorDefinition->m_runSpeed
		: actor->m_actorDefinition->m_walkSpeed;

	float yawDegrees = actor->m_orientation.m_yawDegrees;
	Vec3 forwardXY(CosDegrees(yawDegrees), SinDegrees(yawDegrees), 0.f);
	Vec3 leftXY(-SinDegrees(yawDegrees), CosDegrees(yawDegrees), 0.f);
	Vec3 rightXY = -leftXY;

	Vec3 moveDirection = (forwardXY * moveForward) + (rightXY * moveRight);
	if (moveDirection.GetLengthSquared() > 1.f)
	{
		moveDirection = moveDirection.GetNormalized();
	}

	if (moveDirection.GetLengthSquared() > 0.f)
	{
		actor->MoveInDirection(moveDirection, moveSpeed);
	}

	if (controller.GetRightTrigger() > 0.1f)
	{
		actor->Attack(deltaSeconds);
	}

	UpdateWeaponSwitching_Controller(actor, controller);
}

//-------------------------------------------------------------------------
void Player::UpdateWeaponSwitching_Controller(Actor* actor, XBoxController controller)
{
	if (controller.WasButtonJustPressed(XBOX_BUTTON_LEFT))
	{
		actor->EquipPreviousWeapon();
	}

	if (controller.WasButtonJustPressed(XBOX_BUTTON_RIGHT))
	{
		actor->EquipNextWeapon();
	}

	if (controller.WasButtonJustPressed(XBOX_BUTTON_X))
	{
		actor->EquipWeapon(0);
	}

	if (controller.WasButtonJustPressed(XBOX_BUTTON_Y))
	{
		actor->EquipWeapon(1);
	}
}

//-------------------------------------------------------------------------
void Player::DebugPossessNextActor()
{
	if (m_map == nullptr) return;

	int numActors = (int)m_map->m_actors.size();
	if (numActors <= 0) return;

	Actor* currentActor = GetActor();
	int currentIndex = -1;
	std::vector<Actor*>& actors = m_map->m_actors;
	for (int actorIndex = 0; actorIndex < (int)actors.size(); actorIndex++)
	{
		if (actors[actorIndex] == currentActor)
		{
			currentIndex = actorIndex;
			break;
		}
	}

	for (int indexOffset = 1; indexOffset <= numActors; indexOffset++)
	{
		int nextActorIndex = (currentIndex + indexOffset + numActors) % numActors;
		Actor* nextPossessableActor = actors[nextActorIndex];

		if (nextPossessableActor == nullptr) continue;
		if (nextPossessableActor == currentActor) continue;
		if (nextPossessableActor->m_isDestroyed || !nextPossessableActor->m_isAlive)	continue;
		if (nextPossessableActor->m_actorDefinition == nullptr) continue;
		if (!nextPossessableActor->m_actorDefinition->m_canBePossessed) continue;

		Possess(nextPossessableActor);
		m_playerMode = PLAYER_MODE_ACTOR;
		return;
	}
}