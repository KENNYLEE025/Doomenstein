#pragma once

#include "Game/GameCommon.hpp"
#include "Game/Actor.hpp"

#include "Engine/Core/Clock.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/BitmapFont.hpp"

//-----------------------------------------------------------------------------------------------
enum GameStates
{
	ATTRACT,
	GAME,
	NUM_STATES
};


struct LightConstantsObject
{
	Vec3 m_sunDirection;
	float m_sunIntensity;
	float m_ambientIntensity;
};

//-----------------------------------------------------------------------------------------------
class App;
class Entity;
class Player;
class Prop;
class Map;

//-----------------------------------------------------------------------------------------------
class Game
{
public:
	Game();
	~Game();

	void			Startup();
	void			Shutdown();

	void			CreateMap();

	void			StartGame();
	void			ShutdownGame();

	void			InitializeMap();

	void			AddPlayerToScene();
	void			DeletePlayerFromScene();
	void			DeleteMap();

	void			AddFakeProjectileToScene();
	void			DeleteFakeProjectileFromScene();
	void			RenderFakeProjectile() const;

	void			Update();
	void			Render() const;

	void			UpdateRaycastFromKeyboard();

	GameStates		GetGameState() const;

public:
	GameStates		m_gameState = ATTRACT;
	
	Camera*			m_playerViewCamera									= nullptr;
	Camera*			m_screenCamera										= nullptr;

	Game*			m_game												= nullptr;

	bool			m_tempPauseInput									= false;
	Clock			m_gameClock;

	Map*				m_currentMap = nullptr;
	Player*				m_player	= nullptr;
	Actor* m_projectileActor = nullptr;

protected:
	void			UpdateDebugFromKeyboard(float deltaSeconds);
	void			UpdateGameStateFromKeyboard();
	void			CreateDebugObjectFromKeyboard();

	void			RenderUI() const;
	void			RenderDebugScreens() const;
	void			RenderPlayer() const;
	void			RenderConsole() const;
	void			RenderAttractMode() const;

	void			RenderBasisLabels() const;

protected:

	std::vector<Prop*>	m_props;
	std::vector<Vertex> m_gridVerts;

	BitmapFont* m_bitmapFont = nullptr;

	LightConstantsObject m_lightConstantObject;

private:
	float			m_colorTimer = 0.f;

private:
	void			StartupCameras();
	void			ShutdownCameras();
};