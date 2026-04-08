#include "Game/Game.hpp"

#include "Game/App.hpp"
#include "Game/Map.hpp"
#include "Game/MapDefinition.hpp"
#include "Game/Player.hpp"
#include "Game/TileDefinition.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Math/Vec2.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/SimpleTriangleFont.hpp"
#include "Engine/Core/EngineCommon.cpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
Game::Game()
	: m_gameClock(Clock::GetSystemClock())
{
	Startup();
}

//-------------------------------------------------------------------------------------------------------------------------------------------------- 
Game::~Game()
{
	Shutdown();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Startup()
{
	m_gameState = ATTRACT;
	
	m_bitmapFont = g_engine->m_renderer->CreateOrGetBitmapFont("Data/Fonts/SquirrelFixedFont");
	StartupCameras();
	
	TileDefinition::InitializeTileDefinitions("Data/Definitions/TileDefinitions.xml");

	ActorDefinition::InitializeDefinitions("Data/Definitions/ProjectileActorDefinitions.xml");
	WeaponDefinition::InitializeDefinitions("Data/Definitions/WeaponDefinitions.xml");
	ActorDefinition::InitializeDefinitions("Data/Definitions/ActorDefinitions.xml");

	WeaponDefinition::ResolveReferences();

	MapDefinition::InitializeMapDefinitions("Data/Definitions/MapDefinitions.xml");

	m_lightConstantObject.m_sunDirection = Vec3(2.f, -1.f, -1.f);
	m_lightConstantObject.m_sunIntensity = 0.85f;
	m_lightConstantObject.m_ambientIntensity = 0.35f;	
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Shutdown()
{
	DeleteFakeProjectileFromScene();
	DeletePlayerFromScene();
	ShutdownCameras();
	DeleteMap();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::CreateMap()
{
	std::string mapName = g_gameConfigBlackboard.GetValue("defaultMapName", "TestMap");

	MapDefinition* mapDefinition = MapDefinition::GetByName(mapName);
	GUARANTEE_OR_DIE(mapDefinition != nullptr, Stringf("Could not find map definition '%s'", mapName.c_str()));

	m_currentMap = new Map(this, mapDefinition);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::StartGame()
{
	CreateMap();
	AddPlayerToScene();
	AddFakeProjectileToScene();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::ShutdownGame()
{
	DeletePlayerFromScene();
	DeleteMap();
	DeleteFakeProjectileFromScene();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::InitializeMap()
{
	TileDefinition::InitializeTileDefinitions("Data/Definitions/TileDefinitions.xml");
	MapDefinition::InitializeMapDefinitions("Data/Definitions/MapDefinitions.xml");

	MapDefinition* mapDefinition = MapDefinition::GetByName("TestMap");
	GUARANTEE_OR_DIE(mapDefinition != nullptr, "Could not find TestMap definition");

 	m_currentMap = new Map(this, mapDefinition);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::AddPlayerToScene()
{
	m_player = new Player(this);
	
	Vec3 playerPosition = Vec3(2.5f, 8.5f, 0.5f);
	EulerAngles playerOrientation = EulerAngles(0.f, 0.f, 0.f);

	Vec3 cameraPosition = Vec3(1.75f, 8.5f, 0.6f);
	EulerAngles cameraOrientation = EulerAngles(0.f, 0.f, 0.f);

	m_player->m_cameraPosition = cameraPosition;
	m_player->m_cameraOrientation = cameraOrientation;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::DeletePlayerFromScene()
{
	delete m_player;
	m_player = nullptr;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::DeleteMap()
{
	delete m_currentMap;
	m_currentMap = nullptr;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::StartupCameras()
{
	m_screenCamera = new Camera();
	m_screenCamera->SetOrthoView(Vec2(0.f, 0.f), Vec2(SCREEN_SIZE_X, SCREEN_SIZE_Y));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::ShutdownCameras()
{
	delete m_screenCamera;
	m_screenCamera = nullptr;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update()
{
	float deltaSeconds = (float)m_gameClock.GetDeltaSeconds();
	UpdateGameStateFromKeyboard();
	UpdateRaycastFromKeyboard();
	if (m_gameState == GAME)
	{
		if (m_player)
		{
			m_player->Update(deltaSeconds);
			UpdateDebugFromKeyboard(deltaSeconds);
		}

		if (m_currentMap)
		{
			m_currentMap->Update(deltaSeconds);
		}
	}

	if (g_engine->m_console->GetMode() == OPEN_FULL)
	{
		g_engine->m_input->m_cursorState.m_cursorMode = CursorMode::POINTER;
	}
	else
	{
		g_engine->m_input->m_cursorState.m_cursorMode = CursorMode::FPS;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::AddFakeProjectileToScene()
{
	float radius = 0.0625f;
	float height = 0.125f;
	Vec3 position = Vec3(5.5f, 8.5f, 0.f);
	EulerAngles orientation = EulerAngles(0.f, 0.f, 0.f);
	Rgba8 color = Rgba8::BLUE;
	bool isStatic = false;
	// m_projectileActor = new Actor(m_currentMap, radius, height, position, orientation, color, isStatic);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::DeleteFakeProjectileFromScene()
{
	delete m_projectileActor;
	m_projectileActor = nullptr;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderFakeProjectile() const
{
	if (m_projectileActor)
	{
		m_projectileActor->Render();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::UpdateDebugFromKeyboard([[maybe_unused]] float deltaSeconds)
{
	float debugDuration = 2.f;
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F2))
	{
		// Decrease the sun direction x-component by 1 and show a debug message with the current value.
		m_lightConstantObject.m_sunDirection.x -= 1.f;
		DebugAddMessage(Stringf("Sun Direction X: %.2f", m_lightConstantObject.m_sunDirection.x), debugDuration, Rgba8::WHITE, Rgba8::WHITE);
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F3))
	{
		// Increase the sun direction x-component by 1 and show a debug message with the current value.
		m_lightConstantObject.m_sunDirection.x += 1.f;
		DebugAddMessage(Stringf("Sun Direction X: %.2f", m_lightConstantObject.m_sunDirection.x), debugDuration, Rgba8::WHITE, Rgba8::WHITE);
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F4))
	{
		// Decrease the sun direction y-component by 1 and show a debug message with the current value.
		m_lightConstantObject.m_sunDirection.y -= 1.f;
		DebugAddMessage(Stringf("Sun Direction Y: %.2f", m_lightConstantObject.m_sunDirection.y), debugDuration, Rgba8::WHITE, Rgba8::WHITE);
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F5))
	{
		// Increase the sun direction y-component by 1 and show a debug message with the current value.
		m_lightConstantObject.m_sunDirection.y += 1.f;
		DebugAddMessage(Stringf("Sun Direction Y: %.2f", m_lightConstantObject.m_sunDirection.y), debugDuration, Rgba8::WHITE, Rgba8::WHITE);
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F6))
	{
		// Decrease the sun intensity by 0.05 and show a debug message with the current value.
		m_lightConstantObject.m_sunIntensity -= 0.05f;
		m_lightConstantObject.m_sunIntensity = GetClampedZeroToOne(m_lightConstantObject.m_sunIntensity);
		DebugAddMessage(Stringf("Sun Intensity: %.2f", m_lightConstantObject.m_sunIntensity), debugDuration, Rgba8::WHITE, Rgba8::WHITE);
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F7))
	{
		// Increase the sun intensity by 0.05 and show a debug message with the current value.
		m_lightConstantObject.m_sunIntensity += 0.05f;
		m_lightConstantObject.m_sunIntensity = GetClampedZeroToOne(m_lightConstantObject.m_sunIntensity);
		DebugAddMessage(Stringf("Sun Intensity: %.2f", m_lightConstantObject.m_sunIntensity), debugDuration, Rgba8::WHITE, Rgba8::WHITE);
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F8))
	{
		// Decrease the ambient intensity by 0.05 and show a debug message with the current value.
		m_lightConstantObject.m_ambientIntensity -= 0.05f;
		m_lightConstantObject.m_ambientIntensity = GetClampedZeroToOne(m_lightConstantObject.m_ambientIntensity);
		DebugAddMessage(Stringf("Ambient Intensity: %.2f", m_lightConstantObject.m_ambientIntensity), debugDuration, Rgba8::WHITE, Rgba8::WHITE);
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F9))
	{
		// Increase the ambient intensity by 0.05 and show a debug message with the current value.
		m_lightConstantObject.m_ambientIntensity += 0.05f;
		m_lightConstantObject.m_ambientIntensity = GetClampedZeroToOne(m_lightConstantObject.m_ambientIntensity);
		DebugAddMessage(Stringf("Ambient Intensity: %.2f", m_lightConstantObject.m_ambientIntensity), debugDuration, Rgba8::WHITE, Rgba8::WHITE);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::UpdateGameStateFromKeyboard()
{
	if (m_gameState == ATTRACT)
	{
		if (g_engine->m_input->wasKeyJustPressed(' '))
		{
			g_engine->m_input->HandleKeyReleased(' ');
			m_gameState = GAME;
			StartGame();
			return;
		}
	}
	else if (m_gameState == GAME)
	{
		if (g_engine->m_input->wasKeyJustPressed(KEYCODE_ESC))
		{
			g_engine->m_input->HandleKeyReleased(KEYCODE_ESC);
			ShutdownGame();
			m_gameState = ATTRACT;
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render() const
{
	if (m_gameState == ATTRACT)
	{
		g_engine->m_renderer->BeginCamera(*m_screenCamera);
		RenderAttractMode();
		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	else if (m_gameState == GAME)
	{
		if (m_player)
		{
			g_engine->m_renderer->BeginCamera(m_player->GetCamera());
			
			g_engine->m_renderer->SetBlendMode(BlendMode::OPAQUE);
			g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
			g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);

			g_engine->m_renderer->SetLightConstants(
				m_lightConstantObject.m_sunDirection,
				m_lightConstantObject.m_sunIntensity,
				m_lightConstantObject.m_ambientIntensity
			);
			g_engine->m_renderer->BindConstantBuffer(1, g_engine->m_renderer->m_lightCBO);

			if (m_currentMap)
			{
				m_currentMap->Render();
			}
			RenderFakeProjectile();
			RenderBasisLabels();
			g_engine->m_renderer->EndCamera(m_player->GetCamera());
		}
	}

	RenderDebugScreens();

	g_engine->m_renderer->BeginCamera(*m_screenCamera);
	RenderUI();
	RenderConsole();
	g_engine->m_renderer->EndCamera(*m_screenCamera);	
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::UpdateRaycastFromKeyboard()
{
	if (!m_player || !m_currentMap)
	{
		return;
	}

	// Example: cast when left mouse or key 'R' is pressed
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_LEFT_MOUSE_BUTTON))
	{
		Vec3 rayStart = m_player->m_cameraPosition;
		Vec3 rayForward = m_player->GetCameraForward();
		float rayLength = 10.f;

		RaycastResult3D result = m_currentMap->RaycastAll(rayStart, rayForward, rayLength);
		m_currentMap->DebugRenderRaycastResult(rayStart, rayForward, rayLength, result);
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_RIGHT_MOUSE_BUTTON))
	{
		Vec3 rayStart = m_player->m_cameraPosition;
		Vec3 rayForward = m_player->GetCameraForward();
		float rayLength = 0.25f;

		RaycastResult3D result = m_currentMap->RaycastAll(rayStart, rayForward, rayLength);
		m_currentMap->DebugRenderRaycastResult(rayStart, rayForward, rayLength, result);
	}

}

//--------------------------------------------------------------------------------------------------------------------------------------------------
GameStates Game::GetGameState() const
{
	return m_gameState;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderPlayer() const
{
	if (m_player)
	{
		m_player->Render();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderUI() const
{
	if (m_player && m_gameState == GAME)
	{
		// ============================== Player Info -- Bottom Left ==============================
		std::vector<Vertex> cameraPositionVerts;
		std::vector<Vertex> cameraOrientationVerts;
		std::string cameraPosition = "Camera Position: " + Stringf("%.2f", m_player->m_cameraPosition.x) + ", " + Stringf("%.2f", m_player->m_cameraPosition.y) + ", " + Stringf("%.3f", m_player->m_cameraPosition.z);
		std::string cameraOrientation = "Camera Orientation: " + Stringf("%.2f", m_player->m_cameraOrientation.m_yawDegrees) + ", " + Stringf("%.2f", m_player->m_cameraOrientation.m_pitchDegrees) + ", " + Stringf("%.3f", m_player->m_cameraOrientation.m_rollDegrees);
		AABB2 cameraCoordsBox = AABB2(Vec2(210.f, 10.f), Vec2(700.f, 70.f));
		AABB2 cameraOrientationBox = AABB2(Vec2(800.f, 10.f), Vec2(1400.f, 70.f));
		float textHeight = 20.f;
		float cameraTextHeight = 40.f;

		m_bitmapFont->AddVertsForTextInBox2D(cameraPositionVerts, cameraPosition, cameraCoordsBox, cameraTextHeight);
		m_bitmapFont->AddVertsForTextInBox2D(cameraOrientationVerts, cameraOrientation, cameraOrientationBox, cameraTextHeight);

		g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
		g_engine->m_renderer->DrawVertexArray((int)cameraPositionVerts.size(), cameraPositionVerts.data());
		g_engine->m_renderer->DrawVertexArray((int)cameraOrientationVerts.size(), cameraOrientationVerts.data());

		// ============================== System Info - Top Right ==============================
		std::vector<Vertex> systemInfoVerts;
		std::string systemInfo = "[GAME CLOCK] Time: " + Stringf("%.2f", m_gameClock.GetTotalSeconds()) + " FPS: " + Stringf("%.1f", g_engine->m_systemClock.GetFrameRate()) + " Time Scale: " + Stringf("%.1f", m_gameClock.GetIsPaused() ? 0.0 : m_gameClock.GetTimeScale());
		AABB2 systemDebugBox = AABB2(Vec2(m_screenCamera->GetOrthoTopRight().x - 800.f, m_screenCamera->GetOrthoTopRight().y - 60.f), Vec2(m_screenCamera->GetOrthoTopRight().x - 10.f, m_screenCamera->GetOrthoTopRight().y - 10.f));
		m_bitmapFont->AddVertsForTextInBox2D(systemInfoVerts, systemInfo, systemDebugBox, textHeight);

		std::vector<Vertex> lightConstantsVerts;
		std::string lightConstantsInfo = "Sun Direction X:     " + Stringf("%.2f", m_lightConstantObject.m_sunDirection.x)   + " [F2 / F3 to change]\n"
									   + "Sun Direction Y:     " + Stringf("%.2f", m_lightConstantObject.m_sunDirection.y)   + " [F4 / F5 to change]\n"
									   + "Sun Intensity:       " + Stringf("%.2f", m_lightConstantObject.m_sunIntensity)     + " [F6 / F7 to change]\n"
									   + "Ambient Intensity:   " + Stringf("%.2f", m_lightConstantObject.m_ambientIntensity) + " [F8 / F9 to change]\n";
		AABB2 lightsConstantDebugBox = AABB2(Vec2(m_screenCamera->GetOrthoTopRight().x - 800.f, m_screenCamera->GetOrthoTopRight().y - 220.f), Vec2(m_screenCamera->GetOrthoTopRight().x - 10.f, m_screenCamera->GetOrthoTopRight().y - 70.f));
		m_bitmapFont->AddVertsForTextInBox2D(lightConstantsVerts, lightConstantsInfo, lightsConstantDebugBox, textHeight);

		g_engine->m_renderer->BindShader(nullptr);
		g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
		g_engine->m_renderer->DrawVertexArray((int)systemInfoVerts.size(), systemInfoVerts.data());
		g_engine->m_renderer->DrawVertexArray((int)lightConstantsVerts.size(), lightConstantsVerts.data());

		std::vector<Vertex> controlModeVerts;
		std::string controlModeText = "[F1] Control Target: ";
		controlModeText += (m_player->GetPlayerController() == CAMERA) ? "CAMERA" : "PROJECTILE";

		AABB2 controlModeBox = AABB2(Vec2(500.f, 80.f), Vec2(1000.f, 110.f));

		Rgba8 color = (m_player->GetPlayerController() == CAMERA) ? Rgba8::WHITE : Rgba8::BLUE;
		m_bitmapFont->AddVertsForTextInBox2D(controlModeVerts, controlModeText, controlModeBox, textHeight, color);
		g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
		g_engine->m_renderer->DrawVertexArray((int)controlModeVerts.size(), controlModeVerts.data());

		g_engine->m_renderer->BindTexture(nullptr);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderDebugScreens() const
{
	if (m_gameState == GAME)
	{
		DebugRenderWorld(m_player->GetCamera());
		DebugRenderScreen(*m_screenCamera);
	}

	g_engine->m_renderer->SetBlendMode(BlendMode::OPAQUE);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderConsole() const
{
	if (g_engine->m_console->GetMode() == OPEN_FULL)
	{
		AABB2 screenBounds(Vec2(0.f, 0.f), Vec2(SCREEN_SIZE_X, SCREEN_SIZE_Y));
		g_engine->m_console->Render(screenBounds);
		g_engine->m_renderer->BindTexture(nullptr);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderAttractMode() const
{
	BlendMode prevBlend = g_engine->m_renderer->m_desiredBlendMode;
	DepthMode prevDepth = g_engine->m_renderer->m_desiredDepthMode;

	if (m_gameState != ATTRACT)		return;
	
	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->m_desiredDepthMode = DepthMode::DISABLED;
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);

	std::vector<Vertex> textVerts;
	AddVertsForTextTriangles2D(textVerts, "Doomenstein attraction screen", (Vec2(10.f, 10.f)), 50.f, Rgba8::WHITE);
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray((int)textVerts.size(), textVerts.data());

	g_engine->m_renderer->SetBlendMode(prevBlend);
	g_engine->m_renderer->m_desiredDepthMode = prevDepth;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderBasisLabels() const
{
	if (!m_bitmapFont) return;

	std::vector<Vertex> textVerts;
	float textHeight = 0.15f;

	// X label
	std::vector<Vertex> labelXVerts;
	m_bitmapFont->AddVertsForText3DAtOriginXForward(labelXVerts, textHeight, "x - forward", Rgba8::RED);
	Mat44 transformXLabel;
	transformXLabel.SetTranslation3D(Vec3(1.15f, 0.f, 0.2f));
	TransformVertexArray3D(labelXVerts, transformXLabel);
	textVerts.insert(textVerts.end(), labelXVerts.begin(), labelXVerts.end());

	// Y label
	std::vector<Vertex> labelYVerts;
	m_bitmapFont->AddVertsForText3DAtOriginXForward(labelYVerts, textHeight, "y - left", Rgba8::LIME);
	Mat44 transformYLabel;
	transformYLabel.AppendZRotation(-90.f);
	transformYLabel.SetTranslation3D(Vec3(.2f, .75f, 0.2f));
	TransformVertexArray3D(labelYVerts, transformYLabel);
	textVerts.insert(textVerts.end(), labelYVerts.begin(), labelYVerts.end());

	// Z label
	std::vector<Vertex> labelZVerts;
	m_bitmapFont->AddVertsForText3DAtOriginXForward(labelZVerts, textHeight, "z - up", Rgba8::BLUE);
	Mat44 transformZLabel;
	transformZLabel.SetTranslation3D(Vec3(0.f, -.2f, 0.75f));
	transformZLabel.AppendYRotation(-90.f);
	transformZLabel.AppendXRotation(-90.f);
	TransformVertexArray3D(labelZVerts, transformZLabel);
	textVerts.insert(textVerts.end(), labelZVerts.begin(), labelZVerts.end());
	
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)textVerts.size(), textVerts.data());
	g_engine->m_renderer->BindTexture(nullptr);
}