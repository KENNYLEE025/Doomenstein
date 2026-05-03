#pragma once

#include "Game/GameCommon.hpp"
#include "Game/Actor.hpp"

#include "Engine/Core/Clock.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/BitmapFont.hpp"

#include <vector>

//-----------------------------------------------------------------------------------------------
enum GameStates
{
	ATTRACT,
	LOBBY,
	GAME,
	NUM_STATES
};

//-----------------------------------------------------------------------------------------------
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

	void			SetLightObjects();

	void			StartGame();
	void			ShutdownGame();

	void			ImportDataFromXML();
	void			LoadGameConfigXML(char const* xmlFilePath);

	void			AddPlayerToScene(int controllerIndex);
	Player*			CreatePlayer(int controllerIndex);
	void			SpawnPlayerIntoCurrentMap(Player& player);

	void			DeletePlayerFromScene();
	void			DeleteMap();

	void			Update();
	void			Update_DevConsole();
	void			Update_AttractState(float deltaSeconds);
	void			Update_LobbyState(float deltaSeconds);
	void			RemovePlayerFromLobby(Player* player);
	void			Update_GameState(float deltaSeconds);
	void			Update_DebugWorld(float deltaSeconds);
	void			Update_PlayerViewports();

	void			Render() const;

	int GetTotalJoinedPlayer() const;

	void RenderLobbyMode() const;

	std::string GetControllerText(Player const* player) const;

	Player const* GetFirstJoinedPlayer() const;

	void RenderLobbyPlayerBlock(std::vector<Vertex>& verts, Player const* player, int playerNumber, Vec2 const& titleMins) const;

	void RenderWeaponHUD(Player const* player) const;

	void RenderGameState() const;

	GameStates		GetGameState() const;

public:
	Game*					m_game												= nullptr;
	GameStates				m_gameState = ATTRACT;
	
	Camera*					m_playerViewCamera									= nullptr;
	Camera*					m_screenCamera										= nullptr;

	// Game clock and time variables
	bool					m_tempPauseInput = false;
	Clock					m_gameClock;

	// Map and Player main variables
	Map*					m_currentMap = nullptr;
	std::vector<Player*>	m_players;
	Actor*					m_projectileActor = nullptr;

	// Audio variables
	SoundPlaybackID m_musicPlayer = MISSING_SOUND_ID;

	SoundID			m_ingameBGM = MISSING_SOUND_ID;
	SoundID			m_lobbyBGM = MISSING_SOUND_ID;
	SoundID			m_buttonClickSFX = MISSING_SOUND_ID;
	
	float			m_ingameBGMVolume = 0.f;
	float			m_windowAspect = 2.f;
	bool			m_ignoreLobbyStartInputThisFrame = false;

public:
	mutable Player const* m_renderingPlayer = nullptr;

protected:
	void			UpdateGameStateFromKeyboard();
	void			OnEventQuitViaInput();
	void			OnPlayerJoinViaInput();
	void			OnEventExitToMenuViaInput();
	void			UpdateNewPlayerOnJoin();
	void			UpdatePlayerOnLeave();
	void			UpdateOnBack();

	void			RenderPlayerUI() const;
	void			RenderDebugScreens() const;
	void			RenderPlayer() const;
	void			RenderScreenUI(Player const* player) const;
	void			RenderDeathOverlay(Player const* player) const;
	void			RenderScreenUI_Old(Player const* player) const;
	void			RenderConsole() const;
	void			RenderAttractMode() const;

	void			RenderBasisLabels() const;

	Player* GetPlayerByControllerIndex(int controllerIndex) const;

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