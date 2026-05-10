#pragma once

#include "Game/GameCommon.hpp"
#include "Game/Actor.hpp"

#include "Engine/Core/EventSystem.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Core/NamedStrings.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/BitmapFont.hpp"

#include <string>
#include <vector>

//-----------------------------------------------------------------------------------------------
enum GameStates
{
	ATTRACT,
	LOBBY,
	GAME,
	LEADERBOARD,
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
// Skybox
struct RotatedUVs
{
	Vec2 m_bottomLeft;
	Vec2 m_bottomRight;
	Vec2 m_topRight;
	Vec2 m_topLeft;
};

//-----------------------------------------------------------------------------------------------
struct TopScoreEntry
{
	float	m_timeSeconds	= 0.f;
	int		m_kills			= 0;
	int		m_deaths		= 0;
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

	void					Startup();
	void					Shutdown();

	void					StartGame();
	void					StartupCameras();

	void					ShutdownGame();
	void					ShutdownCameras();

	void					SubscribeGameFunctions();
	void					SetLightObjects();
	void					LoadSkybox();
	void					LoadMainMenuImage();
	void					LoadEasterEggSounds();
	void					ImportDataFromXML();
	void					LoadGameConfigXML(char const* xmlFilePath);
	void					CreateDeathMessagesForPlayerDeath();

	void					CreateMap();
	void					DeletePlayerFromScene();
	void					DeleteMap();

	void					Update();
	void					Update_DevConsole();
	void					Update_AttractState(float deltaSeconds);
	void					Update_LobbyState(float deltaSeconds);
	void					Update_GameState(float deltaSeconds);
	void					Update_DebugWorld(float deltaSeconds);
	void					Update_PlayerViewports();
	void					Update_LeaderboardState(float deltaSeconds);
	void					Update_GameObjective(float deltaSeconds);
	void					UpdateNewPlayerOnJoin();
	void					UpdatePlayerOnLeave();
	void					UpdateGameStateFromKeyboard();
	void					UpdateOnBack();
	void					OnEventQuitViaInput();
	void					OnEventExitToMenuViaInput();
	void					RemovePlayerFromLobby(Player* player);

	void					AddPlayerToScene(int controllerIndex);
	Player*					CreatePlayer(int controllerIndex);
	void					SpawnPlayerIntoCurrentMap(Player& player);
	void					OnPlayerJoinViaInput();

	void					OnEventUnlockSecretMusic();
	void					OnEventAdjustBGMVolume(float volumeAmount);
	void					OnEventAdjustSFXVolume(float sfxAmount);
	void					OnEventKillPlayers();

	void					AddVertsForSkyboxQuad3D(std::vector<Vertex>& verts, Vec3 const& bottomLeft, Vec3 const& bottomRight, Vec3 const& topRight, Vec3 const& topLeft, RotatedUVs const& uvs) const;

	void					Render() const;
	void					RenderLobbyMode() const;
	void					RenderLobbyPlayerBlock(std::vector<Vertex>& verts, Player const* player, int playerNumber, AABB2 const& blockBox) const;
	void					RenderGameState() const;
	void					RenderWeaponHUD(Player const* player) const;
	void					RenderPlayerUI() const;
	void					RenderDebugScreens() const;
	void					RenderPlayer() const;
	void					RenderScreenUI(Player const* player) const;
	void					RenderDeathOverlay(Player const* player) const;
	void					RenderScreenUI_Old(Player const* player) const;
	void					RenderMainMenuBackgroundImage() const;
	void					RenderSkybox(Player const* player) const;
	void					RenderConsole() const;
	void					RenderAttractMode() const;
	void					RenderBasisLabels() const;
	void					RenderDeathMessageForPlayerDeath(Player const* player) const;
	void					RenderRedDamageTint(Player const* player) const;

	void					GenerateRandomDeathMessage();

	RotatedUVs				GetRotatedUVsFromAABB2(AABB2 const& uvs, int rotationDegrees) const;
	int						GetTotalJoinedPlayer() const;
	std::string				GetControllerText(Player const* player) const;
	Player const*			GetFirstJoinedPlayer() const;
	GameStates				GetGameState() const;
	Player*					GetPlayerByControllerIndex(int controllerIndex) const;
	AABB2					FlipUForSkybox(AABB2 const& uvs) const;
	AABB2					FlipVForSkybox(AABB2 const& uvs) const;

public:
	static bool				Command_GameCode(EventArgs& args);
	static bool				Command_ToggleMusicVolume(EventArgs& args);
	static bool				Command_ToggleSoundFXVolume(EventArgs& args);
	static bool				Command_KillPlayers(EventArgs& args);
	
	static AABB2			GetSkyboxTileUVs(int skyboxTileX, int skyBoxTileY);


public:
	Game*					m_game								= nullptr;
	GameStates				m_gameState							= ATTRACT;
	
	Camera*					m_playerViewCamera					= nullptr;
	Camera*					m_screenCamera						= nullptr;

	// Game clock and time variables
	bool					m_tempPauseInput					= false;
	Clock					m_gameClock;
	float					m_gameTimer							= 0.f;

	// Map and Player main variables
	Map*					m_currentMap						= nullptr;
	std::vector<Player*>	m_players;
	Actor*					m_projectileActor					= nullptr;

	// Audio variables
	SoundPlaybackID			m_musicPlayer						= MISSING_SOUND_ID;

	SoundID					m_ingameBGM							= MISSING_SOUND_ID;
	SoundID					m_lobbyBGM							= MISSING_SOUND_ID;
	SoundID					m_secretBGM							= MISSING_SOUND_ID;
	SoundID					m_buttonClickSFX					= MISSING_SOUND_ID;

	float					m_ingameBGMVolume					= 0.f;
	float					m_windowAspect						= 2.f;
	bool					m_ignoreLobbyStartInputThisFrame	= false;

	Texture*				m_skyboxTexture						= nullptr;
	Texture*				m_menuTexture						= nullptr;

	bool					m_isSFXVolumeModified				= false;
	bool					m_isBGMVolumeModified				= false;
	float					m_adjustedSFXVolume					= 1.0f;
	float					m_adjustedBGMVolume					= 1.0f;

	std::vector<std::string> m_deathMessages;
	std::string				m_randomDeathMessage;

public:
	mutable Player const* m_renderingPlayer						= nullptr;

protected:

	std::vector<Vertex> m_gridVerts;

	BitmapFont* m_bitmapFont									= nullptr;

	LightConstantsObject m_lightConstantObject;

private:
	float			m_colorTimer = 0.f;
};