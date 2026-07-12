#include "Game/Game.hpp"

#include "Game/App.hpp"
#include "Game/Map.hpp"
#include "Game/MapDefinition.hpp"
#include "Game/Player.hpp"
#include "Game/TileDefinition.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Math/Vec2.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/DebugRenderer.hpp"
#include "Engine/Renderer/SimpleTriangleFont.hpp"

#include <fstream>
#include <algorithm>

//--------------------------------------------------------------------------------------------------------------------------------------------------
// Will be utilized for command line related functions (especially for static and non-static)
extern Game* g_game = nullptr;

//--------------------------------------------------------------------------------------------------------------------------------------------------
Game::Game()
	: m_gameClock(Clock::GetSystemClock())
{
	g_game = this;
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
	ImportDataFromXML();
	LoadSkybox();
	LoadMainMenuImage();
	LoadVictoryImage();
	SetLightObjects();
	LoadEasterEggSounds();
	SubscribeGameFunctions();
	CreateDeathMessagesForPlayerDeath();

	m_musicPlayer = g_engine->m_audio->StartSound(m_lobbyBGM, false, 0.1f);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Shutdown()
{
	DeletePlayerFromScene();
	ShutdownCameras();
	DeleteMap();
	delete m_game;
	m_game = nullptr;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::CreateMap()
{
	//std::string mapName = g_gameConfigBlackboard.GetValue("defaultMapName", "TestMap");
	std::string mapName = g_gameConfigBlackboard.GetValue("defaultMapName", "GoldMap");

	MapDefinition* mapDefinition = MapDefinition::GetByName(mapName);
	GUARANTEE_OR_DIE(mapDefinition != nullptr, Stringf("Could not find map definition '%s'", mapName.c_str()));

	m_currentMap = new Map(this, mapDefinition);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::SubscribeGameFunctions()
{
	g_engine->m_events->SubscribeEventCallbackFunction("gamecommands", Game::Command_GameCommands);
	g_engine->m_events->SubscribeEventCallbackFunction("gamecode", Game::Command_GameCode);
	g_engine->m_events->SubscribeEventCallbackFunction("togglemusicvolume", Game::Command_ToggleMusicVolume);
	g_engine->m_events->SubscribeEventCallbackFunction("togglesfxvolume", Game::Command_ToggleSoundFXVolume);
	g_engine->m_events->SubscribeEventCallbackFunction("killplayers", Game::Command_KillPlayers);
	g_engine->m_events->SubscribeEventCallbackFunction("killdemons", Game::Command_KillDemons);
	g_engine->m_events->SubscribeEventCallbackFunction("setfov", Game::Command_SetFOV);

}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::SetLightObjects()
{
	m_lightConstantObject.m_sunDirection = Vec3(2.f, -1.f, -1.f);
	m_lightConstantObject.m_sunIntensity = 0.3f;
	m_lightConstantObject.m_ambientIntensity = 0.20f;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::LoadSkybox()
{
	m_skyboxTexture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/GalaxySkybox.png");
	GUARANTEE_RECOVERABLE(m_skyboxTexture, "Unable to load skybox texture");
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::LoadMainMenuImage()
{
	m_menuTexture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/MenuImage.png");
	GUARANTEE_RECOVERABLE(m_menuTexture, "Unable to load main menu texture");
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::LoadVictoryImage()
{
	m_victoryTexture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/VictoryImage.png");
	GUARANTEE_RECOVERABLE(m_menuTexture, "Unable to load victory texture");
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::LoadEasterEggSounds()
{
	m_secretBGM = g_engine->m_audio->CreateOrGetSound("Data/Audio/Gold/Portals.wav", TWO_DIMENSIONAL);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::StartGame()
{
	CreateMap();
	InitializeRun();
	for (Player* player : m_players)
	{
		if (player != nullptr)
		{
			SpawnPlayerIntoCurrentMap(*player);
			player->SetPlayerMode(PLAYER_MODE_ACTOR);
		}
	}

	g_engine->m_audio->StopSound(m_musicPlayer);
	m_musicPlayer = g_engine->m_audio->StartSound(m_ingameBGM, true, m_ingameBGMVolume);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::ShutdownGame()
{
	DeletePlayerFromScene();
	g_engine->m_audio->StopSound(m_musicPlayer);
	m_musicPlayer = g_engine->m_audio->StartSound(m_lobbyBGM, true, m_ingameBGMVolume);
	DeleteMap();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::InitializeRun()
{
	m_objectiveComplete = false;
	m_scoreSavedThisRun = false;
	m_objectiveCompleteTimer = 0.f;
	m_finalObjectiveTimeSeconds = 0.f;
	m_objectiveStartTimeSeconds = (float)m_gameClock.GetTotalSeconds();

	m_hasLatestRunScoreEntry = false;
	m_latestRunLeaderboardIndex = -1;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::ImportDataFromXML()
{
	// LoadGameConfigXML("Data/GameConfig.xml");											
	LoadGameConfigXML("Data/GoldGameConfig.xml");	

	// TileDefinition::InitializeTileDefinitions("Data/Definitions/TileDefinitions.xml");	// Old
	TileDefinition::InitializeTileDefinitions("Data/Definitions/GoldTileDefinitions.xml");

	ActorDefinition::InitializeDefinitions("Data/Definitions/ProjectileActorDefinitions.xml");
	
	// ActorDefinition::InitializeDefinitions("Data/Definitions/ActorDefinitions.xml");
	ActorDefinition::InitializeDefinitions("Data/Definitions/GoldActorDefinitions.xml");

	// WeaponDefinition::InitializeDefinitions("Data/Definitions/WeaponDefinitions.xml");
	WeaponDefinition::InitializeDefinitions("Data/Definitions/GoldWeaponDefinitions.xml");
	WeaponDefinition::ResolveReferences();

	MapDefinition::InitializeMapDefinitions("Data/Definitions/MapDefinitions.xml");

	//MapDefinition* mapDefinition = MapDefinition::GetByName("TestMap");
	MapDefinition* mapDefinition = MapDefinition::GetByName("GoldMap");
	GUARANTEE_OR_DIE(mapDefinition != nullptr, "Could not find TestMap definition");
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::LoadGameConfigXML(char const* xmlFilePath)
{
	XmlDocument doc;
	doc.LoadFile(xmlFilePath);

	XmlElement const* root = doc.RootElement();

	GUARANTEE_OR_DIE(root != nullptr, "Unable to load GameConfig.xml");
	m_ingameBGMVolume = ParseXmlAttribute(*root, "musicVolume", m_ingameBGMVolume);

	std::string inGameMusicFilePath = ParseXmlAttribute(*root, "gameMusic", "");
	m_ingameBGM = g_engine->m_audio->CreateOrGetSound(inGameMusicFilePath);
	GUARANTEE_RECOVERABLE(m_ingameBGM != MISSING_SOUND_ID, "No ingame music file path exists" + inGameMusicFilePath);

	std::string lobbyMusicFilePath = ParseXmlAttribute(*root, "mainMenuMusic", "");
	m_lobbyBGM = g_engine->m_audio->CreateOrGetSound(lobbyMusicFilePath);
	GUARANTEE_RECOVERABLE(m_lobbyBGM != MISSING_SOUND_ID, "No lobby music file path exists: " + lobbyMusicFilePath);

	std::string buttonClickFilePath = ParseXmlAttribute(*root, "buttonClickSound", "");
	m_buttonClickSFX = g_engine->m_audio->CreateOrGetSound(buttonClickFilePath);
	GUARANTEE_RECOVERABLE(m_buttonClickSFX!= MISSING_SOUND_ID, "No button click file path exists: " + buttonClickFilePath);

	m_windowAspect = ParseXmlAttribute(*root, "windowAspect", m_windowAspect);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::AddPlayerToScene(int controllerIndex)
{
	Player* newPlayer = new Player(this);
	newPlayer->m_playerIndex = (int)m_players.size();
	newPlayer->m_controllerIndex = controllerIndex;

	m_players.push_back(newPlayer);
	Update_PlayerViewports();

	m_currentMap->SpawnPlayer(*newPlayer);
	newPlayer->SetPlayerMode(PLAYER_MODE_ACTOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Player* Game::CreatePlayer(int controllerIndex)
{
	if (GetTotalJoinedPlayer() >= 2)
	{
		return nullptr;
	}

	int playerSlot = 0;

	bool playerOneExists = false;
	bool playerTwoExists = false;

	for (Player* player : m_players)
	{
		if (player == nullptr) continue;

		if (player->m_playerIndex == 0) playerOneExists = true;
		if (player->m_playerIndex == 1) playerTwoExists = true;
	}

	if (!playerOneExists)
	{
		playerSlot = 0;
	}
	else if (!playerTwoExists)
	{
		playerSlot = 1;
	}
	else
	{
		return nullptr;
	}

	Player* newPlayer = new Player(this);
	newPlayer->m_playerIndex = playerSlot;
	newPlayer->m_controllerIndex = controllerIndex;

	m_players.push_back(newPlayer);
	Update_PlayerViewports();

	return newPlayer;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::SpawnPlayerIntoCurrentMap(Player& player)
{
	GUARANTEE_OR_DIE(m_currentMap != nullptr, "Current map was null");
	m_currentMap->SpawnPlayer(player);
	player.UpdateCamera();
	player.UpdateScreenCamera();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::DeletePlayerFromScene()
{
	for (Player* player : m_players)
	{
		delete player;
		player = nullptr;
	}
	m_players.clear();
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
	m_screenCamera->SetViewport(AABB2(Vec2(0.f, 0.f), Vec2(1.f, 1.f)));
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

	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_F2))
	{
		m_isCursorVisible = !m_isCursorVisible;
	}

	Update_CursorState();

	GameStates gamestateBeforeInput = m_gameState;
	UpdateGameStateFromKeyboard();
	if (m_gameState != gamestateBeforeInput)
	{
		Update_DevConsole();
		return;
	}

	if (m_gameState == GAME)
	{
		Update_GameState(deltaSeconds);
	}
	else if (m_gameState == LOBBY)
	{
		Update_LobbyState(deltaSeconds);
	}
	else if (m_gameState == ATTRACT)
	{
		Update_AttractState(deltaSeconds);
	}
	else if (m_gameState == LEADERBOARD)
	{
		Update_LeaderboardState(deltaSeconds);
	}

	Update_DevConsole();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_CursorState()
{
	if (g_engine->IsDevConsoleTakingInput())
	{
		g_engine->m_input->SetCursorMode(CursorMode::POINTER);
		g_engine->m_input->Cursor_ForceCursorVisible(true);
		return;
	}

	if (m_isCursorVisible)
	{
		g_engine->m_input->SetCursorMode(CursorMode::POINTER);
		g_engine->m_input->Cursor_ForceCursorVisible(true);
		return;
	}

	if (m_gameState == ATTRACT)
	{
		g_engine->m_input->SetCursorMode(CursorMode::POINTER);
		g_engine->m_input->Cursor_ForceCursorVisible(true);
		return;
	}

	g_engine->m_input->SetCursorMode(CursorMode::FPS);
	g_engine->m_input->Cursor_ForceCursorVisible(false);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_AttractState([[maybe_unused]] float deltaSeconds)
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_DevConsole()
{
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
void Game::Update_LobbyState([[maybe_unused]] float deltaSeconds)
{
	UNUSED(deltaSeconds);

	if (m_ignoreLobbyStartInputThisFrame)
	{
		m_ignoreLobbyStartInputThisFrame = false;
		return;
	}

	bool keyboardStart = g_engine->m_input->wasKeyJustPressed(' ');
	bool keyboardBack = g_engine->m_input->wasKeyJustPressed(KEYCODE_ESC);

	XBoxController const& controller = g_engine->m_input->GetController(0);
	bool controllerStart = controller.WasButtonJustPressed(XBOX_BUTTON_START);
	bool controllerBack = controller.WasButtonJustPressed(XBOX_BUTTON_BACK);

	if (keyboardStart)
	{
		g_engine->m_input->HandleKeyReleased(' ');
		g_engine->m_audio->StartSound(m_buttonClickSFX);

		Player* keyboardPlayer = GetPlayerByControllerIndex(-1);

		if (keyboardPlayer == nullptr && GetTotalJoinedPlayer() < 2)
		{
			CreatePlayer(-1);
		}
		else if (keyboardPlayer != nullptr && GetTotalJoinedPlayer() >= 1)
		{
			m_gameState = GAME;
			StartGame();
		}

		return;
	}

	if (controllerStart)
	{
		g_engine->m_audio->StartSound(m_buttonClickSFX);

		Player* controllerPlayer = GetPlayerByControllerIndex(0);

		if (controllerPlayer == nullptr && GetTotalJoinedPlayer() < 2)
		{
			CreatePlayer(0);
		}
		else if (controllerPlayer != nullptr && GetTotalJoinedPlayer() >= 1)
		{
			m_gameState = GAME;
			StartGame();
		}

		return;
	}

	if (keyboardBack)
	{
		g_engine->m_input->HandleKeyReleased(KEYCODE_ESC);

		Player* keyboardPlayer = GetPlayerByControllerIndex(-1);
		if (keyboardPlayer != nullptr)
		{
			g_engine->m_audio->StartSound(m_buttonClickSFX);
			RemovePlayerFromLobby(keyboardPlayer);
		}

		if (GetTotalJoinedPlayer() == 0)
		{
			m_gameState = ATTRACT;
		}

		return;
	}

	if (controllerBack)
	{
		Player* controllerPlayer = GetPlayerByControllerIndex(0);
		if (controllerPlayer != nullptr)
		{
			g_engine->m_audio->StartSound(m_buttonClickSFX);
			RemovePlayerFromLobby(controllerPlayer);
		}

		if (GetTotalJoinedPlayer() == 0)
		{
			m_gameState = ATTRACT;
		}

		return;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RemovePlayerFromLobby(Player* player)
{
	if (!player) return;

	m_players.erase(std::remove(m_players.begin(), m_players.end(), player), m_players.end());
	delete player;

	Update_PlayerViewports();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_GameState(float deltaSeconds)
{
	Update_PlayerInGame(deltaSeconds);
	Update_PlayerCamera(deltaSeconds);
	Update_DemonCount(deltaSeconds);	
	Update_DebugWorld(deltaSeconds);
	Update_Map(deltaSeconds);
	Update_GameObjective(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_PlayerViewports()
{
	int playerCount = GetTotalJoinedPlayer();
	if (playerCount < 1)
	{
		return;
	}
	if (playerCount == 1)
	{
		for (Player* player : m_players)
		{
			if (player)
			{
				player->SetViewport(AABB2::ZERO_TO_ONE);
				player->UpdateCamera();
				player->UpdateScreenCamera();
				return;
			}
		}
	}
	if (playerCount == 2)
	{
		AABB2 topHalf = AABB2(Vec2(0.f, 0.5f), Vec2(1.f, 1.f));
		AABB2 bottomHalf = AABB2(Vec2(0.f, 0.f), Vec2(1.f, 0.5f));

		for (Player* player : m_players)
		{
			if (!player) continue;

			if (player->m_playerIndex == 0)
			{
				player->SetViewport(topHalf);
			}
			else if (player->m_playerIndex == 1)
			{
				player->SetViewport(bottomHalf);
			}

			player->UpdateCamera();
			player->UpdateScreenCamera();
		}
	}
	else
	{
		ERROR_AND_DIE("Player count can only be 1 or 2! playerCount = " + playerCount);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_Map(float deltaSeconds)
{
	if (m_currentMap)
	{
		m_currentMap->Update(deltaSeconds);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_PlayerInGame(float deltaSeconds)
{
	for (Player* player : m_players)
	{
		if (player != nullptr)
		{
			player->Update(deltaSeconds);
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_PlayerCamera([[maybe_unused]] float deltaSeconds)
{
	int actualPlayerCount = (int)m_players.size();
	if (actualPlayerCount > 0)
	{
		int numListeners = GetClamped(actualPlayerCount, 1, 8);
		g_engine->m_audio->SetNumListeners(numListeners);

		for (int listenerIndex = 0; listenerIndex < actualPlayerCount; ++listenerIndex)
		{
			Player* player = m_players[listenerIndex];
			if (player == nullptr || player->GetActor() == nullptr)
			{
				continue;
			}

			Camera const& camera = player->GetCamera();

			Vec3 listenerPosition = camera.GetPosition();
			Vec3 listenerForward = player->GetCameraForward().GetNormalized();
			Vec3 listenerUp = Vec3(0.f, 0.f, 1.f);

			g_engine->m_audio->UpdateListener(listenerIndex, listenerPosition, listenerForward, listenerUp);
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_LeaderboardState(float deltaSeconds)
{
	UNUSED(deltaSeconds);

	XBoxController const& controller = g_engine->m_input->GetController(0);

	bool keyboardBack = g_engine->m_input->wasKeyJustPressed(KEYCODE_ESC);
	bool controllerBack = controller.WasButtonJustPressed(XBOX_BUTTON_BACK);

	if (keyboardBack || controllerBack)
	{
		g_engine->m_input->HandleKeyReleased(KEYCODE_ESC);
		g_engine->m_audio->StartSound(m_buttonClickSFX);

		ShutdownGame();
		m_gameState = ATTRACT;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_DebugWorld([[maybe_unused]] float deltaSeconds)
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
Player* Game::GetPlayerByControllerIndex(int controllerIndex) const
{
	for (Player* player : m_players)
	{
		if (player != nullptr && player->m_controllerIndex == controllerIndex)
		{
			return player;
		}
	}
	return nullptr;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
AABB2 Game::FlipUForSkybox(AABB2 const& uvs) const
{
	return AABB2(Vec2(uvs.m_maxs.x, uvs.m_mins.y), Vec2(uvs.m_mins.x, uvs.m_maxs.y));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
AABB2 Game::FlipVForSkybox(AABB2 const& uvs) const
{
	return AABB2(Vec2(uvs.m_mins.x, uvs.m_maxs.y), Vec2(uvs.m_maxs.x, uvs.m_mins.y));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Game::AreAllDemonsDead() const
{
	if (m_currentMap == nullptr)
	{
		return false;
	}

	bool isDemonFound = false;

	for (Actor* actor : m_currentMap->m_actors)
	{
		if (actor == nullptr || actor->m_actorDefinition == nullptr)
		{
			continue;
		}

		if (actor->m_actorDefinition->m_faction != DEMON)
		{
			continue;
		}

		isDemonFound = true;

		if (actor->m_isAlive && !actor->m_isDestroyed)
		{
			return false;
		}
	}

	return isDemonFound;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::CompleteGameObjective()
{
	if (!m_scoreSavedThisRun)
	{
		SaveCurrentScoreToFile();
		LoadTopScoresFromFile();
		SortTopScores();
		CacheCurrentRunLeaderboardIndex();
		m_scoreSavedThisRun = true;
	}

	m_gameState = LEADERBOARD;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::AppendScoreToFile(TopScoreEntry const& score)
{
	const char* filePath = "Data/topscores.txt";
	std::ofstream file(filePath, std::ios::app);

	if (!file.is_open())
	{
		return;
	}

	file << score.m_timeSeconds << " " << score.m_kills << " " << score.m_deaths << "\n";
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::SaveCurrentScoreToFile()
{
	TopScoreEntry newScore;
	newScore.m_timeSeconds		= m_finalObjectiveTimeSeconds;
	newScore.m_kills			= GetTotalPlayerKills();
	newScore.m_deaths			= GetTotalPlayerDeaths();
	
	m_latestRunScoreEntry = newScore;
	m_hasLatestRunScoreEntry = true;
	m_latestRunLeaderboardIndex = -1;

	AppendScoreToFile(newScore);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::LoadTopScoresFromFile()
{
	m_topScores.clear();

	std::ifstream file("Data/topscores.txt");
	if (!file.is_open())
	{
		return;
	}

	while (!file.eof())
	{
		TopScoreEntry score;
		file >> score.m_timeSeconds;
		file >> score.m_kills;
		file >> score.m_deaths;

		if (file.fail())
		{
			break;
		}

		m_topScores.push_back(score);
	}

	file.close();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::SortTopScores()
{
	std::sort(m_topScores.begin(), m_topScores.end(), CompareTopScores);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool CompareTopScores(TopScoreEntry const& a, TopScoreEntry const& b)
{
	if (a.m_kills != b.m_kills)
	{
		return a.m_kills > b.m_kills;
	}

	if (a.m_deaths != b.m_deaths)
	{
		return a.m_deaths < b.m_deaths;
	}

	return a.m_timeSeconds < b.m_timeSeconds;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
int Game::GetTotalPlayerKills() const
{
	int totalKills = 0;

	for (Player const* player : m_players)
	{
		if (player == nullptr)
		{
			continue;
		}

		totalKills += player->m_numKills;
	}

	return totalKills;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
int Game::GetTotalPlayerDeaths() const
{
	int totalDeaths = 0;

	for (Player const* player : m_players)
	{
		if (player == nullptr)
		{
			continue;
		}

		totalDeaths += player->m_numDeaths;
	}

	return totalDeaths;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Game::Command_GameCommands(EventArgs& args)
{
	UNUSED(args);
	if (!g_app)	return true;

	g_app->AddTextToDevConsole();
	return true;
}

//-----------------------------------------------------------------------------------------------
bool Game::Command_GameCode(EventArgs& args)
{
	if (!args.HasKey("code"))
	{
		g_engine->m_console->AddLine("Incorrect usage: gamecode code=<number>", DevConsole::COLOR_ERROR);
	}

	unsigned int gameCode = args.GetValue("code", 0);
	if (gameCode != UNLOCK_MUSIC_GAMECODE)
	{
		g_engine->m_console->AddLine("Hmm... That code did not seem to work. Try another code", DevConsole::COLOR_ERROR);
		return true;
	}

	if (g_game)
	{
		g_game->OnEventUnlockSecretMusic();
	}
	return true;
}

//-----------------------------------------------------------------------------------------------
bool Game::Command_ToggleMusicVolume(EventArgs& args)
{
	if (!args.HasKey("value"))
	{
		g_engine->m_console->AddLine("Incorrect usage: togglemusicvolume value=<value>", DevConsole::COLOR_ERROR);
		return true;
	}

	float bgmVolume = GetClampedZeroToOne(args.GetValue("value", -1.f));

	if (g_game)
	{
		g_game->OnEventAdjustBGMVolume(bgmVolume);
		g_engine->m_console->AddLine(Stringf("Adjusted volume to %.1f", bgmVolume), DevConsole::COLOR_INFO_MAJOR);
		return true;
	}

	return true;
}

//-----------------------------------------------------------------------------------------------
bool Game::Command_ToggleSoundFXVolume(EventArgs& args)
{
	if (!args.HasKey("value"))
	{
		g_engine->m_console->AddLine("Incorrect usage: togglesfxvolume value=<value>", DevConsole::COLOR_ERROR);
		return true;
	}

	float bgmVolume = GetClampedZeroToOne(args.GetValue("value", -1.f));

	if (g_game)
	{
		g_game->OnEventAdjustSFXVolume(bgmVolume);
		g_engine->m_console->AddLine(Stringf("Adjusted volume to %.1f", bgmVolume), DevConsole::COLOR_INFO_MAJOR);
		return true;
	}

	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Game::Command_KillPlayers(EventArgs& args)
{
	UNUSED(args);
	if (!g_game)
	{
		g_engine->m_console->AddLine("Cannot execute killplayer: no game exists", DevConsole::COLOR_ERROR);
		return true;
	}
	if (g_game->m_gameState != GAME)
	{
		g_engine->m_console->AddLine("Cannot execute killplayer: incorrect gamestate - must be in the game to execute this", DevConsole::COLOR_ERROR);
		return true;
	}
	if (g_game->m_players.empty())
	{
		g_engine->m_console->AddLine("Cannot execute killplayer: no players in game", DevConsole::COLOR_ERROR);
		return true;
	}

	g_game->OnEventKillPlayers();
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Game::Command_KillDemons(EventArgs& args)
{
	UNUSED(args);
	if (!g_game)
	{
		g_engine->m_console->AddLine("Cannot execute killdemons: no game exists", DevConsole::COLOR_ERROR);
		return true;
	}
	if (g_game->m_gameState != GAME)
	{
		g_engine->m_console->AddLine("Cannot execute killdemons: incorrect gamestate - must be in the game to execute this", DevConsole::COLOR_ERROR);
		return true;
	}
	if (g_game->m_players.empty())
	{
		g_engine->m_console->AddLine("Cannot execute killdemons: no players in game", DevConsole::COLOR_ERROR);
		return true;
	}
	
	g_game->OnEventKillDemons();
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Game::Command_SetFOV(EventArgs& args)
{
	float const EPSILON = 0.00001f;
	if (!args.HasKey("fov"))
	{
		g_engine->m_console->AddLine("Incorrect usage: setfov fov=<value>", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_game)
	{
		g_engine->m_console->AddLine("Game does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	float fov = GetClamped(args.GetValue("fov", g_game->GetPlayerFOV()), 30.f, 110.f);
	if (fov + 1.f <= EPSILON)
	{
		g_engine->m_console->AddLine("Player one does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	g_game->OnEventSetFOV(fov);
	g_engine->m_console->AddLine(Stringf("Player FOV set to %.1f", fov), DevConsole::COLOR_INFO_MAJOR);

	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
float Game::GetPlayerFOV() const
{
	Player const* player = m_players[0];
	if (!player)		return -1.f;
	return player->GetCamera().GetPerspectiveFOV();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Rgba8 Game::GetLeaderboardRowColor(int scoreIndex) const
{
	if (scoreIndex != m_latestRunLeaderboardIndex)
	{
		return Rgba8::WHITE;
	}

	float time = (float)m_gameClock.GetTotalSeconds();

	// 0 to 1 pulse
	float pulse = 0.5f + 0.5f * SinDegrees(time * 240.f);

	Rgba8 white = Rgba8::WHITE;
	Rgba8 gold = Rgba8(255, 190, 40, 255);

	unsigned char r = (unsigned char)Interpolate((float)white.r, (float)gold.r, pulse);
	unsigned char g = (unsigned char)Interpolate((float)white.g, (float)gold.g, pulse);
	unsigned char b = (unsigned char)Interpolate((float)white.b, (float)gold.b, pulse);

	return Rgba8(r, g, b, 255);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Game::DoScoresMatch(TopScoreEntry const& scoreA, TopScoreEntry const& scoreB) const
{
	bool sameKills	= (scoreA.m_kills == scoreB.m_kills);
	bool sameDeaths = (scoreA.m_deaths == scoreB.m_deaths);
	bool sameTime	= abs(scoreA.m_timeSeconds - scoreB.m_timeSeconds) < 0.01f;

	return sameKills && sameDeaths && sameTime;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::CacheCurrentRunLeaderboardIndex()
{
	m_latestRunLeaderboardIndex = -1;

	if (!m_hasLatestRunScoreEntry)
	{
		return;
	}

	int maxRowsToCheck = GetClamped((int)m_topScores.size(), 0, 10);

	for (int scoreIndex = 0; scoreIndex < maxRowsToCheck; scoreIndex++)
	{
		if (DoScoresMatch(m_topScores[scoreIndex], m_latestRunScoreEntry))
		{
			m_latestRunLeaderboardIndex = scoreIndex;
			return;
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
AABB2 Game::GetSkyboxTileUVs(int skyboxTileX, int skyBoxTileY)
{
	constexpr float textureWidth = 3072.f;
	constexpr float textureHeight = 2048.f;
	constexpr float tileSize = 1024.f;

	float pixelLeft		= (float)skyboxTileX * tileSize;
	float pixelTop		= (float)skyBoxTileY * tileSize;
	float pixelRight	= pixelLeft + tileSize;
	float pixelBottom	= pixelTop + tileSize;

	float uMin			= pixelLeft / textureWidth;
	float uMax			= pixelRight / textureWidth;
	float vMin			= 1.f - (pixelBottom / textureHeight);
	float vMax			= 1.f - (pixelTop / textureHeight);

	Vec2 uvMins = Vec2(uMin, vMin);
	Vec2 uvMaxs = Vec2(uMax, vMax);

	return AABB2(uvMins, uvMaxs);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Game::CompareTopScores(TopScoreEntry const& a, TopScoreEntry const& b)
{
	if (a.m_kills != b.m_kills)
	{
		return a.m_kills > b.m_kills;
	}

	if (a.m_deaths != b.m_deaths)
	{
		return a.m_deaths < b.m_deaths;
	}

	return a.m_timeSeconds < b.m_timeSeconds;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderMainMenuBackgroundImage() const
{
	std::vector<Vertex> menuVerts;
	AABB2 screenBox = AABB2(Vec2::ZERO, m_screenCamera->GetOrthoTopRight());
	AddVertsForAABB2D(menuVerts, screenBox, Rgba8::WHITE);
	g_engine->m_renderer->BindTexture(m_menuTexture);

	g_engine->m_renderer->DrawVertexArray((int)menuVerts.size(), menuVerts.data());
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderSkybox(Player const* player) const
{
	if (player == nullptr || m_skyboxTexture == nullptr)
	{
		return;
	}

	Vec3 center = player->GetCamera().GetPosition();
	float skyboxSize = 50.f;

	Vec3 mins = center - Vec3(skyboxSize, skyboxSize, skyboxSize);
	Vec3 maxs = center + Vec3(skyboxSize, skyboxSize, skyboxSize);

	AABB2 frontUVs  = GetSkyboxTileUVs(0, 1);
	AABB2 rightUVs  = FlipUForSkybox(GetSkyboxTileUVs(1, 1));
	AABB2 backUVs   = GetSkyboxTileUVs(2, 1);
	AABB2 leftUVs   = FlipUForSkybox(GetSkyboxTileUVs(2, 0));
	AABB2 topUVs	= FlipVForSkybox(GetSkyboxTileUVs(1, 0));
	AABB2 bottomUVs = FlipUForSkybox(GetSkyboxTileUVs(0, 0));

	RotatedUVs topRotatedUVs = GetRotatedUVsFromAABB2(topUVs, 90);
	RotatedUVs bottomRotatedUVs = GetRotatedUVsFromAABB2(bottomUVs, 270);

	std::vector<Vertex> verts;

	g_engine->m_renderer->SetBlendMode(BlendMode::OPAQUE);
	g_engine->m_renderer->SetDepthMode(DepthMode::DISABLED);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->BindShader(nullptr);
	g_engine->m_renderer->BindTexture(m_skyboxTexture);

	// Vertex creation for UVs
	Vec3 frontTopLeft = Vec3(maxs.x, maxs.y, maxs.z);
	Vec3 frontTopRight = Vec3(maxs.x, mins.y, maxs.z);
	Vec3 frontBottomRight = Vec3(maxs.x, mins.y, mins.z);
	Vec3 frontBottomLeft = Vec3(maxs.x, maxs.y, mins.z);

	Vec3 backTopLeft = Vec3(mins.x, mins.y, maxs.z);
	Vec3 backTopRight = Vec3(mins.x, maxs.y, maxs.z);
	Vec3 backBottomRight = Vec3(mins.x, maxs.y, mins.z);
	Vec3 backBottomLeft = Vec3(mins.x, mins.y, mins.z);

	AddVertsForQuad3D(verts, frontBottomLeft, frontBottomRight, frontTopRight, frontTopLeft, Rgba8::WHITE, frontUVs);		// Front +X
	AddVertsForQuad3D(verts, backBottomLeft, backBottomRight, backTopRight, backTopLeft, Rgba8::WHITE, backUVs);			// Back -X
	AddVertsForQuad3D(verts, frontBottomLeft, backBottomRight, backTopRight, frontTopLeft, Rgba8::WHITE, leftUVs);			// Left +Y
	AddVertsForQuad3D(verts, backBottomLeft, frontBottomRight, frontTopRight, backTopLeft, Rgba8::WHITE, rightUVs);			// Right -Y
	AddVertsForSkyboxQuad3D(verts, backTopRight, backTopLeft, frontTopRight, frontTopLeft, topRotatedUVs);					// Top +Z
	AddVertsForSkyboxQuad3D(verts, backBottomLeft, backBottomRight, frontBottomLeft, frontBottomRight, bottomRotatedUVs);	// Bottom -Z

	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::AddVertsForSkyboxQuad3D(std::vector<Vertex>& verts, Vec3 const& bottomLeft, Vec3 const& bottomRight, Vec3 const& topRight, Vec3 const& topLeft, RotatedUVs const& uvs) const
{
	verts.push_back(Vertex(bottomLeft, Rgba8::WHITE, uvs.m_bottomLeft));
	verts.push_back(Vertex(bottomRight, Rgba8::WHITE, uvs.m_bottomRight));
	verts.push_back(Vertex(topRight, Rgba8::WHITE, uvs.m_topRight));

	verts.push_back(Vertex(bottomLeft, Rgba8::WHITE, uvs.m_bottomLeft));
	verts.push_back(Vertex(topRight, Rgba8::WHITE, uvs.m_topRight));
	verts.push_back(Vertex(topLeft, Rgba8::WHITE, uvs.m_topLeft));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::UpdateGameStateFromKeyboard()
{
	if (m_gameState == ATTRACT)
	{
		OnEventQuitViaInput();
		OnPlayerJoinViaInput();
	}
	else if (m_gameState == GAME)
	{
		OnEventExitToMenuViaInput();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::OnEventQuitViaInput()
{
	XBoxController controller = g_engine->m_input->GetController(0);
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_ESC) || controller.WasButtonJustPressed(XBOX_BUTTON_BACK))
	{
		FireEvent("quit");
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::OnPlayerJoinViaInput()
{
	XBoxController controller = g_engine->m_input->GetController(0);
	if (g_engine->m_input->wasKeyJustPressed(' '))
	{
		g_engine->m_input->HandleKeyReleased(' ');
		g_engine->m_audio->StartSound(m_buttonClickSFX);
		CreatePlayer(-1);
		m_gameState = LOBBY;
		m_ignoreLobbyStartInputThisFrame = true;
		return;
	}

	if (controller.WasButtonJustPressed(XBOX_BUTTON_START))
	{
		g_engine->m_audio->StartSound(m_buttonClickSFX);
		CreatePlayer(0);
		m_gameState = LOBBY;
		m_ignoreLobbyStartInputThisFrame = true;
		return;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::OnEventExitToMenuViaInput()
{
	XBoxController controller = g_engine->m_input->GetController(0);
	if (g_engine->m_input->wasKeyJustPressed(KEYCODE_ESC) || controller.WasButtonJustPressed(XBOX_BUTTON_BACK))
	{
		g_engine->m_input->HandleKeyReleased(KEYCODE_ESC);
		controller.HandleButtonPressed(XBOX_BUTTON_BACK);
		g_engine->m_audio->StartSound(m_buttonClickSFX);
		ShutdownGame();
		m_gameState = ATTRACT;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::OnEventUnlockSecretMusic()
{
	if (m_gameState != ATTRACT)
	{
		g_engine->m_console->AddLine("Secret music can only be unlocked from attract mode.", DevConsole::COLOR_WARNING);
		return;
	}

	if (m_secretBGM == MISSING_SOUND_ID)
	{
		g_engine->m_console->AddLine("Secret music failed to load.", DevConsole::COLOR_ERROR);
		return;
	}

	g_engine->m_audio->StopSound(m_musicPlayer);
	m_musicPlayer = g_engine->m_audio->StartSound(m_secretBGM, true, m_ingameBGMVolume);

	g_engine->m_console->AddLine("Secret soundtrack unlocked!", DevConsole::COLOR_INFO_MAJOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::OnEventAdjustBGMVolume(float volumeAmount)
{
	volumeAmount = GetClampedZeroToOne(volumeAmount);

	m_adjustedBGMVolume = volumeAmount;
	m_ingameBGMVolume = volumeAmount;
	m_isBGMVolumeModified = true;

	if (m_musicPlayer != MISSING_SOUND_ID)
	{
		g_engine->m_audio->SetSoundPlaybackVolume(m_musicPlayer, volumeAmount);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::OnEventAdjustSFXVolume(float sfxAmount)
{
	sfxAmount = GetClampedZeroToOne(sfxAmount);

	m_adjustedSFXVolume = sfxAmount;
	m_isSFXVolumeModified = true;

	if (m_currentMap == nullptr)
	{
		return;
	}

	std::vector<Actor*>& actors = m_currentMap->m_actors;
	for (Actor* actor : actors)
	{
		if (actor == nullptr)
		{
			continue;
		}

		actor->m_soundFXVolume = sfxAmount;

		std::vector<Weapon*>& weapons = actor->m_weapons;
		for (Weapon* weapon : weapons)
		{
			if (weapon == nullptr)
			{
				continue;
			}

			weapon->m_soundFXVolume = sfxAmount;
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::OnEventKillPlayers()
{
	for (Player* player : m_players)
	{
		Actor* actor = player->GetActor();
		if (!actor)	continue;

		actor->UpdateKillDeathCountersFromOtherPlayers(actor);
		actor->SetActorDeathStates();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::OnEventKillDemons()
{
	if (!m_currentMap)	 return;

	std::vector<Actor*>& actorList = m_currentMap->m_actors;
	for (Actor* actor : actorList)
	{
		if (!actor)		continue;

		if (actor->m_actorDefinition->m_faction != DEMON) continue;

		actor->SetActorDeathStates();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::OnEventSetFOV(float fov)
{
	if (m_players.empty() || m_players[0] == nullptr)
	{
		return;
	}

	m_players[0]->SetFOV(fov);
	m_players[0]->UpdateCamera();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_GameObjective(float deltaSeconds)
{
	if (m_objectiveComplete)
	{
		m_objectiveCompleteTimer += deltaSeconds;

		if (m_objectiveCompleteTimer >= m_objectiveDelayBeforeLeaderboard)
		{
			CompleteGameObjective();
		}

		return;
	}

	if (AreAllDemonsDead())
	{
		m_objectiveComplete = true;
		m_objectiveCompleteTimer = 0.f;
		m_finalObjectiveTimeSeconds = (float)m_gameClock.GetTotalSeconds() - m_objectiveStartTimeSeconds;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_DemonCount([[maybe_unused]] float deltaSeconds)
{
	std::vector<Actor*>& actorList = m_currentMap->m_actors;
	m_numDemons = 0;
	for (Actor* actor : actorList)
	{
		if (!actor)		continue;
		if (actor->m_actorDefinition->m_faction != DEMON) continue;
		m_numDemons++;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::UpdateNewPlayerOnJoin()
{
	// Input detection check
	XBoxController controller = g_engine->m_input->GetController(0);
	bool keyboardPressedStart = g_engine->m_input->wasKeyJustPressed(' ');
	bool controllerPressedStart = controller.WasButtonJustPressed(XBOX_BUTTON_START);

	if (keyboardPressedStart)
	{
		g_engine->m_input->HandleKeyReleased(' ');
		controller.HandleButtonPressed(XBOX_BUTTON_BACK);

		g_engine->m_audio->StartSound(m_buttonClickSFX);

		Player* keyboardPlayer = GetPlayerByControllerIndex(-1);

		if (keyboardPlayer == nullptr && m_players.size() < 2)
		{
			CreatePlayer(-1);
			return;
		}

		if (keyboardPlayer != nullptr && !m_players.empty())
		{
			m_gameState = GAME;
			StartGame();
			return;
		}
	}

	if (controllerPressedStart)
	{
		g_engine->m_audio->StartSound(m_buttonClickSFX);

		Player* controllerPlayer = GetPlayerByControllerIndex(0);

		if (controllerPlayer == nullptr && m_players.size() < 2)
		{
			CreatePlayer(0);
			return;
		}

		if (controllerPlayer != nullptr && !m_players.empty())
		{
			m_gameState = GAME;
			StartGame();
			return;
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::UpdatePlayerOnLeave()
{
	bool keyboardPressedBack = g_engine->m_input->wasKeyJustPressed(KEYCODE_ESC);
	bool controllerPressedBack = g_engine->m_input->GetController(0).WasButtonJustPressed(XBOX_BUTTON_BACK);

	if (keyboardPressedBack)
	{
		g_engine->m_input->HandleKeyReleased(KEYCODE_ESC);

		Player* player = GetPlayerByControllerIndex(-1);
		if (player != nullptr)
		{
			g_engine->m_audio->StartSound(m_buttonClickSFX);

			m_players.erase(std::remove(m_players.begin(), m_players.end(), player), m_players.end());
			delete player;

			Update_PlayerViewports();
		}
	}

	if (controllerPressedBack)
	{
		Player* player = GetPlayerByControllerIndex(0);
		if (player != nullptr)
		{
			g_engine->m_audio->StartSound(m_buttonClickSFX);

			m_players.erase(std::remove(m_players.begin(), m_players.end(), player), m_players.end());
			delete player;

			Update_PlayerViewports();
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::UpdateOnBack()
{
	if (m_players.empty())
	{
		m_gameState = ATTRACT;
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
	else if (m_gameState == LOBBY)
	{
		g_engine->m_renderer->BeginCamera(*m_screenCamera);
		RenderLobbyMode();
		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}
	else if (m_gameState == GAME)
	{
		RenderGameState();
		for (Player* player : m_players)
		{
			if (!player) continue;
			g_engine->m_renderer->BeginCamera(player->GetScreenCamera());

			RenderScreenUI_Old(player);

			if (player->m_playerMode == PLAYER_MODE_ACTOR)
			{
				RenderWeaponHUD(player);
				RenderScreenUI(player);	
				RenderRedDamageTint(player);
				RenderGameObjectiveUI(player);
				RenderDeathOverlay(player);
				RenderBasisLabels();
				RenderDeathMessageForPlayerDeath(player);
			}

			g_engine->m_renderer->EndCamera(player->GetScreenCamera());
		}
	}
	else if (m_gameState == LEADERBOARD)
	{
		g_engine->m_renderer->BeginCamera(*m_screenCamera);
		RenderLeaderboardMenu();
		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	g_engine->m_renderer->BeginCamera(*m_screenCamera);
	RenderConsole();
	g_engine->m_renderer->EndCamera(*m_screenCamera);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
int Game::GetTotalJoinedPlayer() const
{
	int playersCount = 0;
	for (Player* player : m_players)
	{
		if (player)	playersCount++;
	}
	return playersCount;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderLobbyMode() const
{
	std::vector<Vertex> verts;

	int joinedCount = GetTotalJoinedPlayer();

	if (joinedCount == 1)
	{
		Player const* player = GetFirstJoinedPlayer();

		AABB2 titleBox(Vec2(0.f, 390.f), Vec2(SCREEN_SIZE_X, 470.f));
		AABB2 inputBox(Vec2(0.f, 350.f), Vec2(SCREEN_SIZE_X, 400.f));
		AABB2 infoBox(Vec2(0.f, 210.f), Vec2(SCREEN_SIZE_X, 310.f));

		m_bitmapFont->AddVertsForTextInBox2D(verts, Stringf("Player %i", player->m_playerIndex + 1), titleBox, 60.f, Rgba8::WHITE, 0.5f);
		m_bitmapFont->AddVertsForTextInBox2D(verts, GetControllerText(player), inputBox, 32.f, Rgba8::WHITE, 0.5f);

		std::string instructions;
		if (player->m_controllerIndex == -1)
		{
			instructions =
				"Press SPACE to start game\n"
				"Press ESCAPE to leave game\n"
				"Press START to join player";
		}
		else
		{
			instructions =
				"Press START to start game\n"
				"Press BACK to leave game\n";
		}

		m_bitmapFont->AddVertsForTextInBox2D(verts, instructions, infoBox, 22.f, Rgba8::WHITE, 0.5f);
	}
	else if (joinedCount == 2)
	{
		for (Player const* player : m_players)
		{
			if (player == nullptr)
			{
				continue;
			}

			if (player->m_playerIndex == 0)
			{
				RenderLobbyPlayerBlock(verts, player, 1, AABB2(Vec2(0.f, 500.f), Vec2(SCREEN_SIZE_X, 760.f)));
			}
			else if (player->m_playerIndex == 1)
			{
				RenderLobbyPlayerBlock(verts, player, 2, AABB2(Vec2(0.f, 120.f), Vec2(SCREEN_SIZE_X, 380.f)));
			}
		}
	}

	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::DISABLED);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->BindShader(nullptr);
	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
	g_engine->m_renderer->BindTexture(nullptr);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
std::string Game::GetControllerText(Player const* player) const
{
	if (player == nullptr)
	{
		return "";
	}

	if (player->m_controllerIndex == -1)
	{
		return "Mouse and Keyboard";
	}

	return "Controller";
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Player const* Game::GetFirstJoinedPlayer() const
{
	for (Player const* player : m_players)
	{
		if (player != nullptr)
		{
			return player;
		}
	}

	return nullptr;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderLobbyPlayerBlock(std::vector<Vertex>& verts, Player const* player, [[maybe_unused]] int playerNumber, AABB2 const& blockBox) const
{
	if (player == nullptr)
	{
		return;
	}

	AABB2 titleBox(Vec2(blockBox.m_mins.x, blockBox.m_maxs.y - 90.f), Vec2(blockBox.m_maxs.x, blockBox.m_maxs.y));
	AABB2 inputBox(Vec2(blockBox.m_mins.x, blockBox.m_maxs.y - 145.f), Vec2(blockBox.m_maxs.x, blockBox.m_maxs.y - 90.f));
	AABB2 infoBox(Vec2(blockBox.m_mins.x, blockBox.m_mins.y), Vec2(blockBox.m_maxs.x, blockBox.m_maxs.y - 155.f));

	m_bitmapFont->AddVertsForTextInBox2D(verts, Stringf("Player %i", player->m_playerIndex + 1), titleBox, 60.f, Rgba8::WHITE, 0.5f);
	m_bitmapFont->AddVertsForTextInBox2D(verts, GetControllerText(player), inputBox, 32.f, Rgba8::WHITE, 0.5f);

	std::string instructions;
	if (player->m_controllerIndex == -1)
	{
		instructions = "Press SPACE to start game\nPress ESCAPE to leave game";
	}
	else
	{
		instructions = "Press START to start game\nPress BACK to leave game";
	}

	m_bitmapFont->AddVertsForTextInBox2D(verts, instructions, infoBox, 22.f, Rgba8::WHITE, 0.5f);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderWeaponHUD(Player const* player) const
{
	if (m_gameState != GAME || m_players.empty()) return;
	
	Actor* actor = player->GetActor();
	if (actor == nullptr)	return;

	Weapon* weapon = actor->m_activeWeapon;
	if (weapon == nullptr || weapon->m_weaponDefinition == nullptr)	return;

	WeaponDefinition const* weaponDefinition = weapon->m_weaponDefinition;
	float hudHeight = weaponDefinition->m_spriteSize.y;
	Camera const& screenCamera = player->GetScreenCamera();

	Vec2 screenMins = screenCamera.GetOrthoBottomLeft();
	Vec2 screenMaxs = screenCamera.GetOrthoTopRight();

	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::DISABLED);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);

	if (weaponDefinition->m_baseTexture != nullptr)
	{
		std::vector<Vertex> verts;

		AABB2 hudBox(Vec2(screenMins.x, screenMins.y), Vec2(screenMaxs.x, screenMins.y + (hudHeight * 0.5f)));

		AddVertsForAABB2D(verts, hudBox, Rgba8::WHITE, AABB2::ZERO_TO_ONE);

		g_engine->m_renderer->SetBindings(weaponDefinition->m_baseTexture, weaponDefinition->m_hudShader);
		g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
	}

	if (!actor->m_isAlive)
	{
		g_engine->m_renderer->SetBindings(nullptr, nullptr);
		return;
	}

	// ---------------------------------------------------------------------------------
	// Render reticle in the center of the screen
	Vec2 screenCenter = (screenMins + screenMaxs) * 0.5f;
	if (weaponDefinition->m_reticleTexture != nullptr)
	{
		std::vector<Vertex> verts;

		Vec2 reticleHalfSize = weaponDefinition->m_reticleSize * 0.5f;
		AABB2 reticleBox(screenCenter - reticleHalfSize, screenCenter + reticleHalfSize);

		AddVertsForAABB2D(verts, reticleBox, Rgba8::WHITE, AABB2::ZERO_TO_ONE);

		g_engine->m_renderer->SetBindings(weaponDefinition->m_reticleTexture, weaponDefinition->m_hudShader);
		g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
	}


	WeaponAnimationData const* animation = weapon->GetAnimationByState(weapon->m_currentState);

	if (animation == nullptr)
	{
		animation = weapon->GetAnimationByState(WEAPON_IDLE);
	}

	if (animation != nullptr && animation->m_spriteSheet != nullptr)
	{
		std::vector<Vertex> verts;

		float activeWeaponInHandHeight = weaponDefinition->m_spriteSize.y * 0.5f;

		Vec2 spriteSize = weaponDefinition->m_spriteSize;
		Vec2 pivot = weaponDefinition->m_spritePivot;

		Vec2 weaponPos = Vec2(screenCenter.x, screenMins.y + activeWeaponInHandHeight);

		Vec2 minPosition = weaponPos - Vec2(spriteSize.x * pivot.x, spriteSize.y * pivot.y);
		Vec2 maxPosition = minPosition + spriteSize;

		AABB2 weaponBox = AABB2(Vec2(minPosition), Vec2(maxPosition));
		AABB2 uv = weapon->GetSpriteUVsForCurrentAnimation();

		AddVertsForAABB2D(verts, weaponBox, Rgba8::WHITE, uv);

		g_engine->m_renderer->SetBindings(&animation->m_spriteSheet->GetTexture(), animation->m_shader);
		g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
	}

	g_engine->m_renderer->SetBindings(nullptr, nullptr);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderGameState() const
{
	for (Player* player : m_players)
	{
		if (player == nullptr) continue;

		m_renderingPlayer = player;
		g_engine->m_renderer->BeginCamera(player->GetCamera());

		g_engine->m_renderer->SetBlendMode(BlendMode::OPAQUE);
		g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
		g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);

		RenderSkybox(player);
		
		LightConstants lightObject;
		lightObject.SunColor = Vec4(0.2f, 0.2f, 0.2f, 0.2f);
		lightObject.SunNormal = Vec3(1.f, 1.f, 1.f);

		g_engine->m_renderer->SetLightConstants(lightObject);
		g_engine->m_renderer->BindConstantBuffer(1, g_engine->m_renderer->m_lightCBO);

		if (m_currentMap)
		{
			m_currentMap->Render();	// Render all non-player actors
		}

		RenderPlayer();
		g_engine->m_renderer->EndCamera(player->GetCamera());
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
	if (m_players.empty())	return;
	if (m_players.size() == 1)	m_players[0]->Render();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderScreenUI(Player const* player) const
{
	if (m_gameState != GAME || m_players.empty()) return;

	Actor* actor = player->GetActor();
	if (actor == nullptr) return;

	Weapon* weapon = actor->m_activeWeapon;
	if (weapon == nullptr || weapon->m_weaponDefinition == nullptr) return;

	WeaponDefinition const* weaponDefinition = weapon->m_weaponDefinition;
	Camera const& screenCamera = player->GetScreenCamera();

	Vec2 screenMins = screenCamera.GetOrthoBottomLeft();
	Vec2 screenMaxs = screenCamera.GetOrthoTopRight();

	float hudHeight = weaponDefinition->m_spriteSize.y * 0.5f;
	if (hudHeight <= 0.f)
	{
		hudHeight = (screenMaxs.y - screenMins.y) * 0.2f;
	}

	AABB2 hudBox(Vec2(screenMins.x, screenMins.y), Vec2(screenMaxs.x, screenMins.y + hudHeight));

	float hudWidth = hudBox.GetDimensions().x;
	float textHeight = hudHeight * 0.45f;

	float valueBottomY = hudBox.m_mins.y + hudHeight * 0.45f;
	float valueTopY = hudBox.m_mins.y + hudHeight * 0.95f;

	AABB2 killsBox = AABB2(Vec2(hudBox.m_mins.x + hudWidth * 0.03f, valueBottomY), Vec2(hudBox.m_mins.x + hudWidth * 0.16f, valueTopY));
	AABB2 healthBox(Vec2(hudBox.m_mins.x + hudWidth * 0.23f, valueBottomY), Vec2(hudBox.m_mins.x + hudWidth * 0.39f, valueTopY));
	AABB2 deathsBox(Vec2(hudBox.m_mins.x + hudWidth * 0.84f, valueBottomY), Vec2(hudBox.m_mins.x + hudWidth * 0.97f, valueTopY));

	std::vector<Vertex> verts;

	m_bitmapFont->AddVertsForTextInBox2D(verts, Stringf("%i", player->m_numKills), killsBox, textHeight);
	m_bitmapFont->AddVertsForTextInBox2D(verts, Stringf("%i", actor->m_health), healthBox, textHeight);
	m_bitmapFont->AddVertsForTextInBox2D(verts, Stringf("%i", player->m_numDeaths), deathsBox, textHeight);

	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::DISABLED);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);

	// Important after rendering actors with PCUTBN shaders
	g_engine->m_renderer->BindShader(nullptr);
	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());

 	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->BindShader(nullptr);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderScreenUI_Old(Player const* player) const
{
	if (m_gameState != GAME || !player)	return;
	
	Camera const& screenCamera = player->GetScreenCamera();

	Vec2	screenMins = screenCamera.GetOrthoBottomLeft();
	Vec2	screenMaxs = screenCamera.GetOrthoTopRight();
	
	float	cameraTextHeight = 20.f;
	float	cellAspectScale = 1.f;

	std::vector<Vertex> debugVerts;
	std::string fpsCounter			= Stringf("FPS: %.1f\n", g_engine->m_systemClock.GetFrameRate());
	std::string gameClockText		= Stringf("[GAME CLOCK] Time:  %.2f\n", m_gameClock.GetTotalSeconds());
	std::string cameraPosition		= Stringf("XYZ: %.3f / %.3f / %.5f\n", player->m_cameraPosition.x, player->m_cameraPosition.y, player->m_cameraPosition.z);
	std::string cameraOrientation	= Stringf("Facing: %.1f, %.1f, %.1f\n", player->m_cameraOrientation.m_pitchDegrees, player->m_cameraOrientation.m_yawDegrees, player->m_cameraOrientation.m_rollDegrees);
	std::string timeScaleText		= Stringf("Time Scale: %.1f\n", m_gameClock.GetIsPaused() ? 0.0 : m_gameClock.GetTimeScale());
	std::string lightConstantsInfo	= Stringf("Sun Direction X:     %.2f, [F2 / F3 to change]\n", m_lightConstantObject.m_sunDirection.x)
									+ Stringf("Sun Direction Y:     %.2f, [F4 / F5 to change]\n", m_lightConstantObject.m_sunDirection.y)
									+ Stringf("Sun Intensity:       %.2f, [F6 / F7 to change]\n", m_lightConstantObject.m_sunIntensity)
									+ Stringf("Ambient Intensity:   %.2f, [F8 / F9 to change]\n", m_lightConstantObject.m_ambientIntensity);
	std::string controlModeText		= Stringf("[F]: Toggle Actor + Camera");

	std::string debugInfo	= fpsCounter + gameClockText + cameraPosition + cameraOrientation + timeScaleText + lightConstantsInfo + controlModeText;
	AABB2 debugBox			= AABB2(Vec2(screenMins.x + 20.f, screenMaxs.y - 150.f), Vec2(screenMins.x + 1000.f, screenMaxs.y - 20.f));
	m_bitmapFont->AddVertsForTextInBox2D(debugVerts, debugInfo, debugBox, cameraTextHeight, Rgba8::WHITE, cellAspectScale, Vec2(0.f, 0.5f));
	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)debugVerts.size(), debugVerts.data());

	g_engine->m_renderer->BindTexture(nullptr);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderDebugScreens() const
{
	if (m_gameState == GAME && m_players[0])
	{
		DebugRenderWorld(m_players[0]->GetCamera());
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
	RenderMainMenuBackgroundImage();

	BlendMode prevBlend = g_engine->m_renderer->m_desiredBlendMode;
	DepthMode prevDepth = g_engine->m_renderer->m_desiredDepthMode;

	if (m_gameState != ATTRACT)		return;
	
	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->m_desiredDepthMode = DepthMode::DISABLED;
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);

	float screenSizeX = m_screenCamera->GetOrthoTopRight().x;
	float screenSizeY = m_screenCamera->GetOrthoTopRight().y;

	std::vector<Vertex> textVerts;
	Vec2 textPosition = Vec2(screenSizeX * 0.17f, screenSizeY * 0.35f);
	AddVertsForTextTriangles2D(textVerts, "Doomenstein Gold Attraction Screen", textPosition, 50.f, Rgba8::YELLOW);
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray((int)textVerts.size(), textVerts.data());

	g_engine->m_renderer->SetBlendMode(prevBlend);
	g_engine->m_renderer->m_desiredDepthMode = prevDepth;

	std::vector<Vertex> titleVerts;
	Vec2 titleVertsAlignment = Vec2(screenSizeX * 0.5f, 10.f);
	float centerOffset = 300.f;
	float boxHeight = 200.f;
	float cellHeight = 30.f;
	std::string startText = "Press SPACE to join with mouse and keyboard\nPress start to join with controller\nPress ESCAPE or BACK to exit";
	AABB2 box = AABB2(Vec2(titleVertsAlignment.x - centerOffset, titleVertsAlignment.y), Vec2(titleVertsAlignment.x + centerOffset, titleVertsAlignment.y + boxHeight));
	m_bitmapFont->AddVertsForTextInBox2D(titleVerts, startText, box, cellHeight);
	g_engine->m_renderer->SetBindings(&m_bitmapFont->GetTexture(), nullptr);
	g_engine->m_renderer->DrawVertexArray((int)titleVerts.size(), titleVerts.data());
	
	std::vector<Vertex> creditsVerts;
	AABB2 creditsBox = AABB2(Vec2(screenSizeX * 0.01f, screenSizeY * 0.01f), Vec2(screenSizeX * 0.25f, screenSizeY * 0.2f));
	std::string firstLine = "Created by Kenny Lee\n";
	std::string secondLine = "SMU Guildhall - C35 Spring 2026";
	m_bitmapFont->AddVertsForTextInBox2D(creditsVerts, firstLine + secondLine, creditsBox, cellHeight, Rgba8::WHITE, 1.f, Vec2(0.f, 0.f));
	g_engine->m_renderer->SetBindings(&m_bitmapFont->GetTexture(), nullptr);
	g_engine->m_renderer->DrawVertexArray((int)creditsVerts.size(), creditsVerts.data());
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

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderDeathOverlay(Player const* player) const
{
	Actor* actor = player->GetActor();
	if (actor == nullptr || actor->m_isAlive)
	{
		return;
	}

	Camera const& screenCamera = player->GetScreenCamera();
	AABB2 screenBox(screenCamera.GetOrthoBottomLeft(), screenCamera.GetOrthoTopRight());

	std::vector<Vertex> verts;
	AddVertsForAABB2D(verts, screenBox, Rgba8(80, 80, 80, 120));

	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::DISABLED);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->SetBindings(nullptr, nullptr);
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::CreateDeathMessagesForPlayerDeath()
{
	m_deathMessages.push_back("Someone has a skill issue");
	m_deathMessages.push_back("Lets not do that with demons... if you know you know");
	m_deathMessages.push_back("You died!");
	m_deathMessages.push_back("You have just lost part of your life");
	m_deathMessages.push_back("Just FF15 next time bro");
	m_deathMessages.push_back("This is Minecraft it's not that bad man");
	m_deathMessages.push_back("If you think this game is too hard, play GregTech New Horizons...");
	m_deathMessages.push_back("Your timing is not on point bozo, play Geometry Dash instead!");
	m_deathMessages.push_back("Did your memory get leaked?");
	m_deathMessages.push_back("At least this ain't Vault Hunters 3");
	m_deathMessages.push_back("Don't blame your death on CommonUI now..");
	m_deathMessages.push_back("That's a feature, not a bug");
	m_deathMessages.push_back("Movement too hard? Play ArachNOT before playing this!");
	m_deathMessages.push_back("Connor does not approve...");
	m_deathMessages.push_back("This ain't RNG unlike Slay the Spire 2");
	m_deathMessages.push_back("Starship Diamond when???");
	m_deathMessages.push_back("Where did your vape pen go??");
	m_deathMessages.push_back("Stop opening the kimono");
	m_deathMessages.push_back("You're fired!!");
	m_deathMessages.push_back("Mmmmm.... not great....");
	m_deathMessages.push_back("I sentence you to CK");
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderDeathMessageForPlayerDeath(Player const* player) const
{
	if (m_gameState != GAME && m_players.empty())	return;
	
	Actor* const actor = player->GetActor();
	if (!actor || actor->m_isAlive)					return;

	std::vector<Vertex> messageVerts;

	Camera const& screenCamera = player->GetScreenCamera();
	float cellHeight = 60.f;

	AABB2 screenBox(screenCamera.GetOrthoBottomLeft() + screenCamera.GetOrthoTopRight() * 0.10101f, screenCamera.GetOrthoTopRight() * 0.90909f);
	m_bitmapFont->AddVertsForTextInBox2D(messageVerts, m_randomDeathMessage, screenBox, cellHeight);
	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::DISABLED);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);

	// Important after rendering actors with PCUTBN shaders
	g_engine->m_renderer->BindShader(nullptr);
	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());

	g_engine->m_renderer->DrawVertexArray((int)messageVerts.size(), messageVerts.data());

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->BindShader(nullptr);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderRedDamageTint(Player const* player) const
{
	if (m_gameState != GAME || player == nullptr)
	{
		return;
	}

	Actor* actor = player->GetActor();
	if (actor == nullptr || actor->m_actorDefinition == nullptr)
	{
		return;
	}

	if (!actor->m_isAlive)
	{
		return;
	}

	if (player->m_damageTintPulseTimer <= 0.f || player->m_damageTintPulseDuration <= 0.f)
	{
		return;
	}

	int const maxHealth = 100;
	float pulseFraction = player->m_damageTintPulseTimer / player->m_damageTintPulseDuration;
	pulseFraction = GetClampedZeroToOne(pulseFraction);

	float healthFraction = (float)actor->m_health / (float)maxHealth;
	healthFraction = GetClampedZeroToOne(healthFraction);

	float damageFraction = 1.f - healthFraction;

	float const MIN_RED_ALPHA = 10.f;
	float const MAX_RED_ALPHA = 200.f;


	float peakAlphaFloat = Interpolate(MIN_RED_ALPHA, MAX_RED_ALPHA, damageFraction);
	peakAlphaFloat = GetClamped(peakAlphaFloat, MIN_RED_ALPHA, MAX_RED_ALPHA);

	// Pulse fades from peak alpha down to 0.
	float alphaFloat = peakAlphaFloat * pulseFraction;
	unsigned char alpha = (unsigned char)GetClamped((int)alphaFloat, 0, 200);

	Camera const& screenCamera = player->GetScreenCamera();
	AABB2 screenBox(screenCamera.GetOrthoBottomLeft(), screenCamera.GetOrthoTopRight());

	std::vector<Vertex> verts;
	AddVertsForAABB2D(verts, screenBox, Rgba8(255, 0, 0, alpha));

	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::DISABLED);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->SetBindings(nullptr, nullptr);

	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());

	g_engine->m_renderer->SetBindings(nullptr, nullptr);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderLeaderboardMenu() const
{
	AABB2 screenBox = AABB2(Vec2::ZERO, m_screenCamera->GetOrthoTopRight());

	std::vector<Vertex> backgroundVerts;
	AddVertsForAABB2D(backgroundVerts, screenBox, Rgba8::WHITE);
	g_engine->m_renderer->SetBindings(m_victoryTexture, nullptr);
	g_engine->m_renderer->DrawVertexArray((int)backgroundVerts.size(), backgroundVerts.data());
	g_engine->m_renderer->SetBindings(nullptr, nullptr);

	std::vector<Vertex> verts;
	float screenSizeX = m_screenCamera->GetOrthoTopRight().x;
	float screenSizeY = m_screenCamera->GetOrthoTopRight().y;
	AABB2 titleBox(Vec2(0.f, screenSizeY - 120.f), Vec2(screenSizeX, screenSizeY - 40.f));
	Vec2 bottomCenter = Vec2(0.f, 0.5f);

	std::string objectiveCompleteText = "OBJECTIVE COMPLETE";
	float objectiveCompleteFontSize = 48.f;
	float cellAspectScale = 0.5f;
	m_bitmapFont->AddVertsForTextInBox2D(verts, objectiveCompleteText, titleBox, objectiveCompleteFontSize, Rgba8::WHITE, cellAspectScale);

	AABB2 headerBox(Vec2(120.f, screenSizeY - 190.f), Vec2(screenSizeX - 120.f, screenSizeY - 150.f));
	std::string resultsHeader = "TIME        KILLS       DEATHS";
	float resultHeaderFontSize = 28.f;
	m_bitmapFont->AddVertsForTextInBox2D(verts, resultsHeader, headerBox, resultHeaderFontSize, Rgba8::WHITE, cellAspectScale, bottomCenter);

	float startY = screenSizeY - 240.f;
	float rowHeight = 36.f;

	int maxRowsToShow = 10;
	int rowCount = GetClamped((int)m_topScores.size(), 0, maxRowsToShow);

	float resultsFontSize = 24.f;
	for (int scoreIndex = 0; scoreIndex < rowCount; scoreIndex++)
	{
		TopScoreEntry const& score = m_topScores[scoreIndex];

		int minutes = (int)(score.m_timeSeconds / 60.f);
		float seconds = score.m_timeSeconds - ((float)minutes * 60.f);

		std::string rowText = Stringf("%02i:%05.2f      %i          %i", minutes, seconds, score.m_kills, score.m_deaths);

		float rowTop = startY - ((float)scoreIndex * rowHeight);
		float rowBottom = rowTop - rowHeight;

		AABB2 rowBox(Vec2(120.f, rowBottom), Vec2(screenSizeX - 120.f, rowTop));
		
		Rgba8 rowColor = GetLeaderboardRowColor(scoreIndex);
		m_bitmapFont->AddVertsForTextInBox2D(verts, rowText, rowBox, resultsFontSize, rowColor, cellAspectScale, bottomCenter);
	}

	if (m_hasLatestRunScoreEntry)
	{
		int minutes = (int)(m_latestRunScoreEntry.m_timeSeconds / 60.f);
		float seconds = m_latestRunScoreEntry.m_timeSeconds - ((float)minutes * 60.f);

		bool hasPlayerScoredTopTen = (m_latestRunLeaderboardIndex >= 0 && m_latestRunLeaderboardIndex < 10);

		Rgba8 personalScoreColor = Rgba8::WHITE;
		if (hasPlayerScoredTopTen)
		{
			float time = (float)m_gameClock.GetTotalSeconds();
			float pulse = 0.5f + 0.5f * SinDegrees(time * 240.f);

			Rgba8 white = Rgba8::WHITE;
			Rgba8 gold = Rgba8(255, 190, 40, 255);

			personalScoreColor.r = (unsigned char)Interpolate((float)white.r, (float)gold.r, pulse);
			personalScoreColor.g = (unsigned char)Interpolate((float)white.g, (float)gold.g, pulse);
			personalScoreColor.b = (unsigned char)Interpolate((float)white.b, (float)gold.b, pulse);
			personalScoreColor.a = 255;
		}

		float panelLeft = screenSizeX * 0.62f;
		float panelRight = screenSizeX - 120.f;

		AABB2 personalTitleBox(Vec2(panelLeft, screenSizeY - 330.f), Vec2(panelRight, screenSizeY - 230.f));
		AABB2 personalStatsBox(Vec2(panelLeft, screenSizeY - 430.f), Vec2(panelRight, screenSizeY - 330.f));

		std::string titleText = hasPlayerScoredTopTen ? "NEW TOP 10 SCORE!" : "YOUR SCORE";
		std::string statsText = Stringf("TIME:   %02i:%05.2f\n" "KILLS:  %i\n""DEATHS: %i", minutes, seconds, m_latestRunScoreEntry.m_kills, m_latestRunScoreEntry.m_deaths);

		m_bitmapFont->AddVertsForTextInBox2D(verts, titleText, personalTitleBox, 52.f, personalScoreColor, cellAspectScale);
		m_bitmapFont->AddVertsForTextInBox2D(verts, statsText, personalStatsBox, 30.f, Rgba8::WHITE, cellAspectScale);
	}

	AABB2 instructionBox(Vec2(0.f, 40.f), Vec2(screenSizeX, 100.f));

	std::string backText = "Press ESCAPE or BACK to return to menu";
	float backTextFontSize = 22.f;
	m_bitmapFont->AddVertsForTextInBox2D(verts, backText, instructionBox, backTextFontSize, Rgba8::WHITE, cellAspectScale);

	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::DISABLED);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->SetBindings(&m_bitmapFont->GetTexture(), nullptr);
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
	g_engine->m_renderer->SetBindings(nullptr, nullptr);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderGameObjectiveUI(Player const* player) const
{
	std::vector<Vertex> verts;
	int const numDemons = m_numDemons;
	std::string currentObjective = "Objective: Kill All Demons within the area\n";
	std::string remainingDemonsText = Stringf("Number of Demons Left: %i", numDemons);

	Camera const& screenCamera = player->GetScreenCamera();
	AABB2 screenBox(screenCamera.GetOrthoBottomLeft(), screenCamera.GetOrthoTopRight());

	float screenSizeX = m_screenCamera->GetOrthoTopRight().x;
	float screenSizeY = m_screenCamera->GetOrthoTopRight().y;
	AABB2 const objectiveBox = AABB2(Vec2(screenSizeX * 0.35f, screenSizeY * 0.85f), Vec2(screenSizeX * 0.65f, screenSizeY));

	float cellHeight = 50.f;
	m_bitmapFont->AddVertsForTextInBox2D(verts, currentObjective + remainingDemonsText, objectiveBox, cellHeight, Rgba8::WHITE);
	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::DISABLED);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->SetBindings(&m_bitmapFont->GetTexture(), nullptr);
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
	g_engine->m_renderer->SetBindings(nullptr, nullptr);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::GenerateRandomDeathMessage()
{
	int randomMessageIndex = g_rng->RollRandomIntInRange(0, (int)m_deathMessages.size() - 1);
	m_randomDeathMessage = m_deathMessages[randomMessageIndex];
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
RotatedUVs Game::GetRotatedUVsFromAABB2(AABB2 const& uvs, int rotationDegrees) const
{
	Vec2 bottomLeft = uvs.m_mins;
	Vec2 topRight = uvs.m_maxs;
	Vec2 bottomRight = Vec2(topRight.x, bottomLeft.y);
	Vec2 topLeft = Vec2(bottomLeft.x, topRight.y);

	int normalizedRotation = rotationDegrees % 360;
	if (normalizedRotation < 0)
	{
		normalizedRotation += 360;
	}

	RotatedUVs rotatedUVs;

	if (normalizedRotation == 0)
	{
		rotatedUVs.m_bottomLeft = bottomLeft;
		rotatedUVs.m_bottomRight = bottomRight;
		rotatedUVs.m_topRight = topRight;
		rotatedUVs.m_topLeft = topLeft;
	}
	else if (normalizedRotation == 90)
	{
		rotatedUVs.m_bottomLeft = bottomRight;
		rotatedUVs.m_bottomRight = topRight;
		rotatedUVs.m_topRight = topLeft;
		rotatedUVs.m_topLeft = bottomLeft;
	}
	else if (normalizedRotation == 180)
	{
		rotatedUVs.m_bottomLeft = topRight;
		rotatedUVs.m_bottomRight = topLeft;
		rotatedUVs.m_topRight = bottomLeft;
		rotatedUVs.m_topLeft = bottomRight;
	}
	else if (normalizedRotation == 270)
	{
		rotatedUVs.m_bottomLeft = topLeft;
		rotatedUVs.m_bottomRight = bottomLeft;
		rotatedUVs.m_topRight = bottomRight;
		rotatedUVs.m_topLeft = topRight;
	}
	else
	{
		// Fallback: unsupported angle, treat as 0 degrees
		rotatedUVs.m_bottomLeft = bottomLeft;
		rotatedUVs.m_bottomRight = bottomRight;
		rotatedUVs.m_topRight = topRight;
		rotatedUVs.m_topLeft = topLeft;
	}

	return rotatedUVs;
}