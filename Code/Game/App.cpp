#include "Game/App.hpp"

#include "Game/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Time.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/FileUtils.hpp"

#include <vector>
#include <string>

//-------------------------------------------------------------------------
App*					g_app = nullptr;
RandomNumberGenerator*	g_rng = new RandomNumberGenerator;
bool					g_debugDraw = false;

//-------------------------------------------------------------------------
App::App()
{
	EngineConfig config;
	config.m_windowConfig.m_clientAspect = 2.f;
	config.m_windowConfig.m_windowTitle = "Doomenstein";

	config.m_renderConfig.m_renderType = RenderingType::DIRECTX11;

	g_engine = new Engine(config);
	m_game = new Game();

	SubscribeEventCallbackFunction("quit", App::OnEventQuit);
	AddTextToDevConsole();
	FireEvent("DebugRenderToggle");
	g_engine->m_input->m_cursorState.m_cursorMode = CursorMode::FPS;
}

//-------------------------------------------------------------------------
App::~App()
{
	delete m_game;
	m_game = nullptr;

	delete g_engine;
	g_engine = nullptr;
}

//-------------------------------------------------------------------------
void App::AddTextToDevConsole()
{
	Rgba8 headerColor = g_engine->m_console->COLOR_INFO_MINOR;
	Rgba8 commandLineColor = g_engine->m_console->COLOR_INFO_MAJOR;
	g_engine->m_console->AddLine("Actor Mode Controls", headerColor);
	g_engine->m_console->AddLine("Mouse              - Move Player", commandLineColor);
	g_engine->m_console->AddLine("W/S                - Move forwards/backwards", commandLineColor);
	g_engine->m_console->AddLine("A/D                - Strafe left/right", commandLineColor);
	g_engine->m_console->AddLine("Shift              - Hold to sprint", commandLineColor);
	g_engine->m_console->AddLine("1	                 - Switch weapon to pistol", commandLineColor);
	g_engine->m_console->AddLine("2                  - Switch weapon to plasma rifle", commandLineColor);
	g_engine->m_console->AddLine("Camera Mode Controls", headerColor);
	g_engine->m_console->AddLine("Z/C                - Move up/down", commandLineColor);
	g_engine->m_console->AddLine("Q/E                - Roll", commandLineColor);
	g_engine->m_console->AddLine("Debug Controls", headerColor);
	g_engine->m_console->AddLine("P	                 - Pause Game", commandLineColor);
	g_engine->m_console->AddLine("F                  - Toggle actor/camera mode", commandLineColor);
	g_engine->m_console->AddLine("N	                 - Possess next actor (single-player only)", commandLineColor);
	g_engine->m_console->AddLine("F2/F3/F4/F5        - Move Sun Direction (F2/F3 for X-direction, F4/F5 for Y-direction", commandLineColor);
	g_engine->m_console->AddLine("F6/F7	             - Increase/Decrease Sun Intensity", commandLineColor);
	g_engine->m_console->AddLine("F8/F9	             - Increase/Decrease Ambient Intensity", commandLineColor);
	g_engine->m_console->AddLine("TILDE	             - Open Dev Console", commandLineColor);
	g_engine->m_console->AddLine("SPACE	             - Start Game", commandLineColor);
	g_engine->m_console->AddLine("ESC                - Exit Game / Quit Game", commandLineColor);

	EventArgs args;
	g_engine->m_console->AddLine("Type help for a list of commands", headerColor);
	g_engine->m_console->AddLine("gamecommands                    - Show controls and commands for this game", commandLineColor);
	g_engine->m_console->AddLine("gamecode code=<value>           - It's just there but who knows what you can do with it", commandLineColor);
	g_engine->m_console->AddLine("togglemusicvolume value=<value> - Adjust music volume [0,1]", commandLineColor);
	g_engine->m_console->AddLine("togglesfxvolume value=<value>   - Adjust sound effect volume from actors and weapons [0,1]", commandLineColor);
	g_engine->m_console->AddLine("setfov fov=<value>              - Sets the FOV for Player (Only works for Player 1", commandLineColor);
	g_engine->m_console->AddLine("killplayers                     - Kills all players if in the game", commandLineColor);
	g_engine->m_console->AddLine("killdemons                      - Kills all demons if in the game", commandLineColor);
}


//-------------------------------------------------------------------------
bool App::OnEventQuit(EventArgs& args)
{
	UNUSED(args);
	if (g_app != nullptr)
	{
		g_app->SetIsQuitting();
	}
	return true;
}

//-------------------------------------------------------------------------
void App::SetIsQuitting()
{
	m_isQuitting = true;
}

//-------------------------------------------------------------------------
void App::RunFrame()
{
	float timeNow = (float)GetCurrentTimeSeconds();
	float deltaSeconds = timeNow - m_timeLastFrame;
	deltaSeconds = GetClamped(deltaSeconds, timeNow - m_timeLastFrame, 0.1f);
	m_timeLastFrame = timeNow;

	g_engine->BeginFrame();
	Update();
	Render();
	g_engine->EndFrame();
}

//-------------------------------------------------------------------------
bool App::IsQuitting() const
{
	return m_isQuitting;
}

//-------------------------------------------------------------------------
void App::Update()
{
	if (g_engine->m_console->GetMode() != HIDDEN)
	{
		return;
	}

	UpdateInputFromKeyboard();
	m_game->Update();
}

//-------------------------------------------------------------------------
void App::Render() const
{
	Rgba8 clearColor{0, 0, 0, 255};				
	g_engine->m_renderer->ClearScreen(clearColor);
	m_game->Render();
}

//-------------------------------------------------------------------------
void App::UpdateInputFromKeyboard()
{
	if (g_engine->m_input->IsKeyDown('T'))
	{
		m_game->m_gameClock.SetTimeScale(0.1);
	}
	else
	{
		m_game->m_gameClock.SetTimeScale(1.0);
	}

	if (g_engine->m_input->WasKeyJustPressed('P'))
	{
		m_game->m_gameClock.TogglePause();
		if (m_game->m_gameClock.GetIsPaused() == false)
		{
			m_game->m_gameClock.SetTimeScale(1.0);
		}
		else
		{
			m_game->m_gameClock.SetTimeScale(0.0);
		}

	}
	if (g_engine->m_input->WasKeyJustPressed('O'))
	{
		m_game->m_gameClock.SingleStepFrame();
		
	}
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F12))			
	{
		delete m_game;
		m_game = nullptr;
		m_game = new Game();
	}
} 