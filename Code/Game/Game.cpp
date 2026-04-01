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
	MapDefinition::InitializeMapDefinitions("Data/Definitions/MapDefinitions.xml");

	m_lightConstantObject.m_sunDirection = Vec3(2.f, -1.f, -1.f);
	m_lightConstantObject.m_sunIntensity = 0.85f;
	m_lightConstantObject.m_ambientIntensity = 0.35f;	
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Shutdown()
{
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
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::ShutdownGame()
{
	DeletePlayerFromScene();
	DeleteMap();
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

	m_player->m_playerPosition = playerPosition;
	m_player->m_playerOrientation = playerOrientation;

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
void Game::UpdateDebugFromKeyboard([[maybe_unused]] float deltaSeconds)
{
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F2))
	{
		// Decrease the sun direction x-component by 1 and show a debug message with the current value.
		m_lightConstantObject.m_sunDirection.x -= 1.f;
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F3))
	{
		// Increase the sun direction x-component by 1 and show a debug message with the current value.
		m_lightConstantObject.m_sunDirection.x += 1.f;
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F4))
	{
		// Decrease the sun direction y-component by 1 and show a debug message with the current value.
		m_lightConstantObject.m_sunDirection.y -= 1.f;
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F5))
	{
		// Increase the sun direction y-component by 1 and show a debug message with the current value.
		m_lightConstantObject.m_sunDirection.y += 1.f;
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F6))
	{
		// Decrease the sun intensity by 0.05 and show a debug message with the current value.
		m_lightConstantObject.m_sunIntensity -= 0.05f;
		m_lightConstantObject.m_sunIntensity = GetClampedZeroToOne(m_lightConstantObject.m_sunIntensity);
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F7))
	{
		// Increase the sun intensity by 0.05 and show a debug message with the current value.
		m_lightConstantObject.m_sunIntensity += 0.05f;
		m_lightConstantObject.m_sunIntensity = GetClampedZeroToOne(m_lightConstantObject.m_sunIntensity);

	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F8))
	{
		m_lightConstantObject.m_ambientIntensity -= 0.05f;
		m_lightConstantObject.m_ambientIntensity = GetClampedZeroToOne(m_lightConstantObject.m_ambientIntensity);
	}
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F9))
	{
		m_lightConstantObject.m_ambientIntensity += 0.05f;
		m_lightConstantObject.m_ambientIntensity = GetClampedZeroToOne(m_lightConstantObject.m_ambientIntensity);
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
			FireEvent("DebugRenderToggle");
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
void Game::CreateDebugObjectFromKeyboard()
{
	// Spawn a line from the player along their forward direction 20 units in length. 
	// Duration 10 seconds, radius 0.0625, draw in x-ray mode, color yellow.
	if (g_engine->m_input->wasKeyJustPressed('1'))
	{
		Vec3 playerPositionStart = m_player->m_cameraPosition;
		Vec3 forward = m_player->GetForward();
		float length = 20.f;
		Vec3 playerPositionEnd = playerPositionStart + (forward * length);
		float radius = 0.0625f;
		float duration = 10.f;
		DebugRenderMode renderMode = DebugRenderMode::X_RAY;
		Rgba8 startColor = Rgba8::YELLOW;
		Rgba8 endColor = Rgba8::YELLOW;
		DebugAddWorldCylinder(playerPositionStart, playerPositionEnd, radius, duration, startColor, endColor, renderMode);
	}

	// Spawn a sphere directly below the player position on the world XY-plane at Z=0. 
	// Duration 60 seconds, draw with depth, color RGB values 150, 75, 0.
	if (g_engine->m_input->isKeyDown('2'))
	{
		Vec3 playerPositionStart = m_player->m_cameraPosition;
		Vec3 spherePosition = Vec3(playerPositionStart.x, playerPositionStart.y, 0.f);
		float radius = 1.f;
		float duration = 60.f;
		Rgba8 startColor = Rgba8(150, 75, 0, 255);
		Rgba8 endColor = Rgba8(150, 75, 0, 255);
		DebugRenderMode renderMode = DebugRenderMode::USE_DEPTH;
		DebugAddWorldSphere(spherePosition, radius, duration, startColor, endColor, renderMode);
	}

	// Spawn a wireframe sphere 2 units in front of the player. 
	// Duration 5 seconds, radius 1, draw with depth, color transitions from green to red.
	if (g_engine->m_input->wasKeyJustPressed('3'))
	{
		Vec3 playerPositionStart = m_player->m_cameraPosition;
		Vec3 offset = m_player->GetForward() * 2.f;
		Vec3 spherePosition = playerPositionStart + offset;
		float duration = 5.f;
		float radius = 1.f;
		Rgba8 startColor = Rgba8::GREEN;
		Rgba8 endColor = Rgba8::RED;
		DebugAddWorldWireSphere(spherePosition, radius, duration, startColor, endColor);
	}
	
	// Spawn a basis using the player current model matrix. 
	// Duration 20 seconds, draw with depth, color white.
	if (g_engine->m_input->wasKeyJustPressed('4'))
	{
		float duration = 20.f;
		Rgba8 color = Rgba8::WHITE;
		DebugRenderMode renderMode = DebugRenderMode::USE_DEPTH;
		Mat44 transform = m_player->GetCamera().GetCameraToWorldTransform();
		DebugAddWorldBasis(transform, duration, renderMode);
	}

	// Spawn a full opposing billboarded 3D text showing the player position and orientation. 
	// Duration 10 seconds, height 0.125, draw with depth, color transitions from white to red.
	if (g_engine->m_input->wasKeyJustPressed('5'))
	{
		std::string billboardText = "Position: " + Stringf("%.1f", m_player->m_cameraPosition.x) + ", " + Stringf("%.1f", m_player->m_cameraPosition.y) + ", " + Stringf("%.1f", m_player->m_cameraPosition.z)
			+ "   Orientation: " + Stringf("%.1f", m_player->m_cameraOrientation.m_yawDegrees) + ", " + Stringf("%.1f", m_player->m_cameraOrientation.m_pitchDegrees) + ", " + Stringf("%.1f", m_player->m_cameraOrientation.m_rollDegrees);

		Vec3 origin = m_player->m_cameraPosition + m_player->GetForward() * 0.75f;
		float textHeight = 0.125f;
		DebugRenderMode renderMode = DebugRenderMode::USE_DEPTH;
		Vec2 alignment = Vec2(0.5f, 0.5f);
		float duration = 10.f;
		Rgba8 startColor = Rgba8::WHITE;
		Rgba8 endColor = Rgba8::RED;
		DebugAddWorldBillboardText(billboardText, origin, textHeight, alignment, duration, startColor, endColor, renderMode);
	}

	// Spawn a wireframe cylinder at the player position. 
	// Duration 10 seconds, radius 0.5, height 1, draw with depth, color transitions from white to red.
	if (g_engine->m_input->wasKeyJustPressed('6'))
	{
		Vec3 playerPositionStart = m_player->m_cameraPosition;
		float radius = 0.5f;
		float duration = 10.f;
		DebugRenderMode renderMode = DebugRenderMode::USE_DEPTH;
		Rgba8 startColor = Rgba8::WHITE;
		Rgba8 endColor = Rgba8::RED;

		DebugAddWorldWireCylinder(playerPositionStart, playerPositionStart + Vec3(0.f, 0.f, 1.f), radius, duration, startColor, endColor, renderMode);
	}

	// Add a screen message with the current camera orientation. Duration 5 seconds.
	if (g_engine->m_input->wasKeyJustPressed('7'))
	{
		std::string text = "Test";
		float textHeight = 20.f;
		float duration = 5.f;
		Rgba8 startColor = Rgba8::WHITE;
		Rgba8 endColor = Rgba8::RED;
		Vec2 alignment = Vec2(0.5f, 0.5f);

		Vec2 boxMins = Vec2(50.f, 50.f);
		Vec2 boxMaxs = Vec2(400.f, 100.f);
		AABB2 box = AABB2(boxMins, boxMaxs);
		DebugAddScreenText(text, box, textHeight, alignment, duration, startColor, endColor);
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
			RenderPlayer();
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
		Vec3 rayForward = m_player->GetForward();
		float rayLength = 20.f;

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
		// ============================== Player Info -- Top Left ==============================
		std::vector<Vertex> cameraPositionVerts;
		std::vector<Vertex> cameraOrientationVerts;
		std::string cameraPosition = "Camera Position: " + Stringf("%.2f", m_player->m_cameraPosition.x) + ", " + Stringf("%.2f", m_player->m_cameraPosition.y) + ", " + Stringf("%.3f", m_player->m_cameraPosition.z);
		std::string cameraOrientation = "Camera Orientation: " + Stringf("%.2f", m_player->m_cameraOrientation.m_yawDegrees) + ", " + Stringf("%.2f", m_player->m_cameraOrientation.m_pitchDegrees) + ", " + Stringf("%.3f", m_player->m_cameraOrientation.m_rollDegrees);
		AABB2 cameraCoordsBox = AABB2(Vec2(10.f, m_screenCamera->GetOrthoTopRight().y - 40.f), Vec2(500.f, m_screenCamera->GetOrthoTopRight().y - 10.f));
		AABB2 cameraOrientationBox = AABB2(Vec2(10.f, m_screenCamera->GetOrthoTopRight().y - 70.f), Vec2(500.f, m_screenCamera->GetOrthoTopRight().y - 40.f));
		float textHeight = 20.f;

		m_bitmapFont->AddVertsForTextInBox2D(cameraPositionVerts, cameraPosition, cameraCoordsBox, textHeight);
		m_bitmapFont->AddVertsForTextInBox2D(cameraOrientationVerts, cameraOrientation, cameraOrientationBox, textHeight);

		g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
		g_engine->m_renderer->DrawVertexArray((int)cameraPositionVerts.size(), cameraPositionVerts.data());
		g_engine->m_renderer->DrawVertexArray((int)cameraOrientationVerts.size(), cameraOrientationVerts.data());

		std::vector<Vertex> playerPositionVerts;
		std::vector<Vertex> playerOrientationVerts;
		std::string playerPosition = "Player Position: " + Stringf("%.2f", m_player->m_playerPosition.x) + ", " + Stringf("%.2f", m_player->m_playerPosition.y) + ", " + Stringf("%.3f", m_player->m_playerPosition.z);
		std::string playerOrientation = "Player Orientation: " + Stringf("%.2f", m_player->m_playerOrientation.m_yawDegrees) + ", " + Stringf("%.2f", m_player->m_playerOrientation.m_pitchDegrees) + ", " + Stringf("%.3f", m_player->m_playerOrientation.m_rollDegrees);
		AABB2 playerCoordsBox = AABB2(Vec2(10.f, m_screenCamera->GetOrthoTopRight().y - 100.f), Vec2(500.f, m_screenCamera->GetOrthoTopRight().y - 80.f));
		AABB2 playerOrientationBox = AABB2(Vec2(10.f, m_screenCamera->GetOrthoTopRight().y - 150.f), Vec2(500.f, m_screenCamera->GetOrthoTopRight().y - 120.f));

		m_bitmapFont->AddVertsForTextInBox2D(playerPositionVerts, playerPosition, playerCoordsBox, textHeight);
		m_bitmapFont->AddVertsForTextInBox2D(playerOrientationVerts, playerOrientation, playerOrientationBox, textHeight);

		g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
		g_engine->m_renderer->DrawVertexArray((int)cameraPositionVerts.size(), playerPositionVerts.data());
		g_engine->m_renderer->DrawVertexArray((int)cameraOrientationVerts.size(), playerOrientationVerts.data());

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