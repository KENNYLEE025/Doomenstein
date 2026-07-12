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

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
enum GameStates
{
	ATTRACT,
	LOBBY,
	GAME,
	LEADERBOARD,
	NUM_STATES
};

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
struct LightConstantsObject
{
	Vec3 m_sunDirection;
	float m_sunIntensity;
	float m_ambientIntensity;
};

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
// Skybox
struct RotatedUVs
{
	Vec2 m_bottomLeft;
	Vec2 m_bottomRight;
	Vec2 m_topRight;
	Vec2 m_topLeft;
};

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
struct TopScoreEntry
{
	float	m_timeSeconds	= 0.f;
	int		m_kills			= 0;
	int		m_deaths		= 0;
};

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
class App;
class Entity;
class Player;
class Prop;
class Map;

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
class Game
{
public:
	Game();
	~Game();

	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// Game Core Functions
	void					Startup();	
	void					Shutdown();

	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// Startup Functions
	void					SubscribeGameFunctions();
	void					SetLightObjects();
	void					LoadSkybox();
	void					LoadMainMenuImage();
	void					LoadVictoryImage();
	void					LoadEasterEggSounds();
	void					InitializeRun();
	void					ImportDataFromXML();
	void					LoadGameConfigXML(char const* xmlFilePath);
	void					CreateDeathMessagesForPlayerDeath();
	void					CreateMap();
	void					StartGame();
	void					StartupCameras();

	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// Shutdown Functions
	void					ShutdownGame();
	void					ShutdownCameras();
	void					DeletePlayerFromScene();
	void					DeleteMap();

	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// Update Functions
	void					Update();
	void					Update_CursorState();
	void					Update_DevConsole();
	void					Update_AttractState(float deltaSeconds);
	void					Update_LobbyState(float deltaSeconds);
	void					Update_GameState(float deltaSeconds);
	void					Update_DebugWorld(float deltaSeconds);
	void					Update_PlayerViewports();
	void					Update_Map(float deltaSeconds);
	void					Update_PlayerInGame(float deltaSeconds);
	void					Update_PlayerCamera(float deltaSeconds);
	void					Update_LeaderboardState(float deltaSeconds);
	void					Update_GameObjective(float deltaSeconds);
	void					Update_DemonCount(float deltaSeconds);
	void					UpdateNewPlayerOnJoin();
	void					UpdatePlayerOnLeave();
	void					UpdateGameStateFromKeyboard();
	void					UpdateOnBack();

	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// Lobby-Related + Helper Functions
	void					AddPlayerToScene(int controllerIndex);
	Player*					CreatePlayer(int controllerIndex);
	void					SpawnPlayerIntoCurrentMap(Player& player);
	void					OnPlayerJoinViaInput();
	void					RemovePlayerFromLobby(Player* player);
	int						GetTotalJoinedPlayer() const;
	Player const*			GetFirstJoinedPlayer() const;
	Player*					GetPlayerByControllerIndex(int controllerIndex) const;
	std::string				GetControllerText(Player const* player) const;

	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// "@EventHandler" Functions
	void					OnEventQuitViaInput();
	void					OnEventExitToMenuViaInput();
	void					OnEventUnlockSecretMusic();
	void					OnEventAdjustBGMVolume(float volumeAmount);
	void					OnEventAdjustSFXVolume(float sfxAmount);
	void					OnEventKillPlayers();
	void					OnEventKillDemons();
	void					OnEventSetFOV(float fov);

	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// Render Functions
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
	void					RenderLeaderboardMenu() const;
	void					RenderGameObjectiveUI(Player const* player) const;

	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// Skybox Functions
	void					AddVertsForSkyboxQuad3D(std::vector<Vertex>& verts, Vec3 const& bottomLeft, Vec3 const& bottomRight, Vec3 const& topRight, Vec3 const& topLeft, RotatedUVs const& uvs) const;
	RotatedUVs				GetRotatedUVsFromAABB2(AABB2 const& uvs, int rotationDegrees) const;
	AABB2					FlipUForSkybox(AABB2 const& uvs) const;
	AABB2					FlipVForSkybox(AABB2 const& uvs) const;
	
	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// Objective Functions
	void					CompleteGameObjective();
	void					AppendScoreToFile(TopScoreEntry const& score);
	void					SaveCurrentScoreToFile();
	void					LoadTopScoresFromFile();
	void					SortTopScores();
	int						GetTotalPlayerKills() const;
	int						GetTotalPlayerDeaths() const;
	bool					AreAllDemonsDead() const;

	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// GameState Helper Functions
	GameStates				GetGameState() const;
	void					GenerateRandomDeathMessage();

	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// Debug Player Functions
	float					GetPlayerFOV() const;

	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// Leaderboard Functions
	Rgba8					GetLeaderboardRowColor(int scoreIndex) const;
	bool					DoScoresMatch(TopScoreEntry const& scoreA, TopScoreEntry const& scoreB) const;
	void					CacheCurrentRunLeaderboardIndex();

public:
	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// Command Functions - DevConsole
	static bool				Command_GameCommands(EventArgs& args);
	static bool				Command_GameCode(EventArgs& args);
	static bool				Command_ToggleMusicVolume(EventArgs& args);
	static bool				Command_ToggleSoundFXVolume(EventArgs& args);
	static bool				Command_KillPlayers(EventArgs& args);
	static bool				Command_KillDemons(EventArgs& args);
	static bool				Command_SetFOV(EventArgs& args);
	
	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// Skybox Static Functions
	static AABB2			GetSkyboxTileUVs(int skyboxTileX, int skyBoxTileY);
	
	//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
	// Objective Static Functions
	static bool				CompareTopScores(TopScoreEntry const& a, TopScoreEntry const& b);

public:
	Game*							m_game								= nullptr;
	GameStates						m_gameState							= ATTRACT;
	
	Camera*							m_playerViewCamera					= nullptr;
	Camera*							m_screenCamera						= nullptr;

	// Game clock and time variables
	bool							m_tempPauseInput					= false;
	Clock							m_gameClock;
	float							m_gameTimer = 0.f;

	// Map and Player main variables
	Map*							m_currentMap						= nullptr;
	std::vector<Player*>			m_players;
	Actor*							m_projectileActor					= nullptr;

	// Audio variables
	SoundPlaybackID					m_musicPlayer						= MISSING_SOUND_ID;
	SoundID							m_ingameBGM							= MISSING_SOUND_ID;
	SoundID							m_lobbyBGM							= MISSING_SOUND_ID;
	SoundID							m_secretBGM							= MISSING_SOUND_ID;
	SoundID							m_buttonClickSFX					= MISSING_SOUND_ID;
	float							m_ingameBGMVolume					= 0.f;
	float							m_windowAspect						= 2.f;
	bool							m_ignoreLobbyStartInputThisFrame	= false;
	bool							m_isSFXVolumeModified = false;
	bool							m_isBGMVolumeModified = false;
	float							m_adjustedSFXVolume = 1.0f;
	float							m_adjustedBGMVolume = 1.0f;

	// Texture variables
	Texture*						m_skyboxTexture						= nullptr;
	Texture*						m_menuTexture						= nullptr;
	Texture*						m_victoryTexture					= nullptr;

	// Death messages variables
	std::vector<std::string>		m_deathMessages;
	std::string						m_randomDeathMessage;

	// Objective variables
	int								m_numDemons							= 0;
	bool							m_objectiveComplete					= false;
	bool							m_scoreSavedThisRun					= false;
	float							m_objectiveCompleteTimer			= 0.f;
	float							m_objectiveDelayBeforeLeaderboard	= 3.f;
	float							m_objectiveStartTimeSeconds			= 0.f;
	float							m_finalObjectiveTimeSeconds			= 0.f;

	// Score variables
	std::vector<TopScoreEntry>		m_topScores;
	TopScoreEntry					m_latestRunScoreEntry;
	bool							m_hasLatestRunScoreEntry			= false;
	int								m_latestRunLeaderboardIndex			= -1;

	bool							m_isCursorVisible = false;


public:
	mutable Player const*			m_renderingPlayer							= nullptr;

protected:
	std::vector<Vertex>				m_gridVerts;
	BitmapFont*						m_bitmapFont						= nullptr;

	LightConstantsObject			m_lightConstantObject;
};


