#include "Game/Player.hpp"

#include "Game/Map.hpp"
#include "Game/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Window//Window.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Renderer/DebugRenderer.hpp"

//-------------------------------------------------------------------------
static float const MOVE_SPEED = 1.f;
static float const SPEED_FACTOR = 15.f;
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
}

//-------------------------------------------------------------------------
Player::~Player()
{

}

//-------------------------------------------------------------------------
void Player::Update(float deltaSeconds)
{
	UpdateControllerFromInput();
	ApplyMovementFromInput(deltaSeconds);
	m_camera.SetPositionAndOrientation(m_cameraPosition, m_cameraOrientation);

}

//-------------------------------------------------------------------------
void Player::Render() const
{
	
}

//-------------------------------------------------------------------------
void Player::UpdateControllerFromInput()
{
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F1))
	{
		if (m_controller == ACTOR)
		{
			m_controller = CAMERA;
		}
		else
		{
			m_controller = ACTOR;
		}
	}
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
Vec3 Player::GetCameraForward() const
{
	return m_cameraOrientation.GetForwardDir_IFwd_JLeft_KUp();
}

//-------------------------------------------------------------------------
void Player::SetPlayerController(PlayerController controller)
{
	m_controller = controller;
}

//-------------------------------------------------------------------------
PlayerController Player::GetPlayerController() const
{
	return m_controller;
}

//-------------------------------------------------------------------------
float Player::GetPhysicsHeight() const
{
	return m_physicsHeight;
}

//-------------------------------------------------------------------------
float Player::GetPhysicsRadius() const
{
	return m_physicsRadius;
}

//-------------------------------------------------------------------------
void Player::SetPhysicsHeight(float height)
{
	m_physicsHeight = height;
}

//-------------------------------------------------------------------------
void Player::SetPhysicsRadius(float radius)
{
	m_physicsRadius = radius;
}

//-------------------------------------------------------------------------
void Player::ApplyMovementFromInput(float deltaSeconds)
{
	if (m_game->m_gameState == ATTRACT)	return;

	XBoxController const& controller = g_engine->m_input->GetController(0);

	// H + Start button	
	if (g_engine->m_input->wasKeyJustPressed('H') || controller.GetButton(XBOX_BUTTON_START).m_isPressed)
	{
		m_cameraPosition = Vec3(2.5f, 8.5f, 0.5f);
		m_cameraOrientation = EulerAngles(0.f, 0.f, 0.f);
	}
	
	// ---------------- Modify speed boost ---------------- 
	// Shift | A button	| Increase speed by a factor of 10 while held
	bool isSpeedFactorActivated = g_engine->m_input->isKeyDown(KEYCODE_LSHIFT) || controller.GetButton(XBOX_BUTTON_A).m_isPressed;
	float currentSpeedFactor = 1.f;
	if (isSpeedFactorActivated)
	{
		currentSpeedFactor *= SPEED_FACTOR;
	}

	// ---------------- Modify rotation ---------------- 
	// Mouse x - axis	Right stick x - axis	Yaw
	// Mouse y - axis	Right stick y - axis	Pitch
	Vec2 mouseDelta = g_engine->m_input->GetCursorClientDelta();
	m_cameraOrientation.m_yawDegrees -= mouseDelta.x * MOUSE_DEGREES_PER_DELTA;
	m_cameraOrientation.m_pitchDegrees += mouseDelta.y * MOUSE_DEGREES_PER_DELTA;

	Vec2 rightStick = controller.GetRightJoystick().GetPosition();
	float const controllerRotationSpeedDeltaSeconds = 120.f;
	m_cameraOrientation.m_yawDegrees -= rightStick.x * controllerRotationSpeedDeltaSeconds * deltaSeconds;
	m_cameraOrientation.m_pitchDegrees -= rightStick.y * controllerRotationSpeedDeltaSeconds * deltaSeconds;
	
	m_cameraOrientation.m_pitchDegrees = GetClamped(m_cameraOrientation.m_pitchDegrees, MIN_PITCH, MAX_PITCH);

	// Q / E	Left trigger / right trigger	Roll
	float rollInput = 0.f;
	if (g_engine->m_input->isKeyDown('Q'))	rollInput -= 1.f;
	if (g_engine->m_input->isKeyDown('E'))	rollInput += 1.f;

	rollInput -= controller.GetLeftTrigger();
	rollInput += controller.GetRightTrigger();

	m_cameraOrientation.m_rollDegrees += rollInput * ROLL_DEGREES_PER_SECOND * deltaSeconds;
	m_cameraOrientation.m_rollDegrees = GetClamped(m_cameraOrientation.m_rollDegrees, MIN_ROLL, MAX_ROLL);

	// A / D	Left stick x - axis	Move left or right, relative to player orientation
	// W / S	Left stick y - axis	Move forward or back, relative to player orientation
	float moveForward = 0.f;
	float moveRight = 0.f;
	
	if (g_engine->m_input->isKeyDown('W'))	moveForward += 1.f;	
	if (g_engine->m_input->isKeyDown('S'))	moveForward -= 1.f;
	if (g_engine->m_input->isKeyDown('D'))	moveRight	+= 1.f;
	if (g_engine->m_input->isKeyDown('A'))	moveRight	-= 1.f;

	Vec2 leftStick = controller.GetLeftJoystick().GetPosition();
	moveRight += leftStick.x;
	moveForward += leftStick.y;

	// Z / C	Left shoulder / right shoulder	Move down or up, relative to the world
	float moveUpWorld = 0.f;
	if (g_engine->m_input->isKeyDown('C'))	moveUpWorld -= 1.f;
	if (g_engine->m_input->isKeyDown('Z'))	moveUpWorld += 1.f;

	moveUpWorld -= controller.GetButton(XBOX_BUTTON_LB).m_isPressed ? 1.f : 0.f;
	moveUpWorld += controller.GetButton(XBOX_BUTTON_RB).m_isPressed ? 1.f : 0.f;

	
	Mat44 orientation = m_cameraOrientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 forward = orientation.GetIBasis3D();
	Vec3 left = orientation.GetJBasis3D();
	Vec3 right = -left;

	Vec3 velocity = (forward * moveForward + right * moveRight) * currentSpeedFactor;
	velocity += Vec3(0.f, 0.f, 1.f) * (moveUpWorld * currentSpeedFactor);
	
	if (m_controller == CAMERA)
	{
		m_cameraPosition += velocity * deltaSeconds;
	}
	else if (m_game->m_projectileActor)
	{ 
		Vec3 projectilePosition = m_game->m_projectileActor->GetPosition() + (velocity * deltaSeconds);
		projectilePosition.z = 0.f;
		m_game->m_projectileActor->SetPosition(projectilePosition);
	}

	if (m_cameraOrientation.m_yawDegrees >= 360.f)
	{
		m_cameraOrientation.m_yawDegrees -= 360.f;
	}
	if (m_cameraOrientation.m_yawDegrees <= -360.f)
	{
		m_cameraOrientation.m_yawDegrees += 360.f;
	}
}