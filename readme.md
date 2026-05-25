Changelog from Doomenstein Alpha to Doomenstein Gold - Kenny Lee

MAJOR CHANGES
+ Added grayscaled height map and terrain map based on Minecraft textures (this should now generate a 100x100 3D map with height and textures based off of noise)
+ Players are now able to jump with pressing space; you can hold space to keep jumping
+ You have a game objective to kill all demons in the map (there are 50 scattered throughout the map)
	+ Upon clearing demons, you will have a top 10 "score" page that shows the time it took to kill all demons, and your kills and death stats (from left to right).
		+ This is sorted by how many deaths you acquired, followed by how many kills, followed by the time it took you to clear all demons (encourages flawless victory)
	+ Your score is persisted throughout the development of the game, stored in "Data/topscores.txt". Will be created in that directory if file does not exist
	+ If your score is top 10, your score will be shown in gold and white

OTHER NOTABLE CHANGES
* Added background images for Attraction Screen and Victory Screen
* Added Skybox (based on Minecraft skyboxes)
* Random death messages is shown every time you die
* A red damage tint will flash everytime you take damage (more red the lower your health drops)
* Added jump sound effect (randomizes pitch depending on speed)
* If you go out of the map and fall below the first z-tile layer, you die; that is not a bug, that is a feature
* Changed pistol fire cooldown to half of its original cooldown
* Plasma projectiles will no longer have an infinite lifespan (changed to 20 seconds to avoid memory issues)
* Added commands for the following
	* toggling sound effects and music
	* changing the player's fov
	* kill players and demons
* Added easter egg gamecode (hint: it may be an instrumental that I have sampled)

NOTE
* Treat this program like a single player game. Multiplayer is not supported at this time

# Doomenstein Actor/Game Function Reference README

> Formatting note: function blocks are aligned by `Access`, `Return`, `Function`, and `Description`. Only declarations marked `static` in the header include `static`; non-static functions do not include it.

---

## Actor (`Actor.hpp / Actor.cpp`)

The `Actor` class represents almost every active thing in the world: players, demons, projectiles, hit effects, and other spawned game objects. It owns runtime state, physics data, animation state, weapons, controller/AI links, and rendering behavior.

### Functions

```text
Access  Return  Function                                       Description
------  ------  ---------------------------------------------  -----------
public          Actor()                                        Default constructor. Used only when an empty actor object is needed before manual setup.
public          Actor(Map* owner, const SpawnInfo& spawnInfo)  Builds an actor from spawn data, assigns position/velocity/orientation/definition/owner, initializes health, weapons, life state, animation state, debug color, AI, and sound volume. Dies if spawned without a valid `ActorDefinition`.
public          ~Actor()                                       Deletes owned weapons, clears the weapon list, deletes AI controller, and clears definition/active weapon pointers. `Map` owns and deletes actors.
```
### Actor Initialization Functions

```text
Access  Return  Function                 Description
------  ------  -----------------------  -----------
public  void    AssignActorDebugColor()  Chooses debug color based on faction. Demon = red, Marine = lime, Neutral = blue, fallback = white.
public  void    AssignWeaponsToActor()   Reads weapon names from the actor definition, creates weapon instances, assigns ownership, and equips the first weapon. Skips missing weapon definitions.
public  void    AssignActorSpawnState()  Sets the starting animation/state for the actor and handles actors that should die immediately on spawn. Used for temporary effects like blood splatter.
public  void    SetActorLiveState()      Marks the actor alive and not destroyed. Basic spawn/reset state.
public  void    AssignAIIfEnabled()      Creates an `AI` controller if the actor definition enables AI. Possession happens later through `Map::SpawnActor`.
public  void    SetActorSFXVolume()      Applies the game's modified SFX volume to this actor and all its weapons. Only changes volume if the game has an adjusted SFX value.
```
### Actor Update Functions

```text
Access  Return  Function                                         Description
------  ------  -----------------------------------------------  -----------
public  void    Update(float deltaSeconds)                       Main actor update. Skips destroyed/null-definition actors, runs death logic if dead, otherwise updates lifetime, AI, weapon, physics, animation, and void-level checks. Central per-frame actor function.
public  void    UpdateActor_AI(float deltaSeconds)               Updates the controller only when the current controller is an `AI`. Lets possessed actors stop using AI while the player controls them.
public  void    UpdateActor_Weapon(float deltaSeconds)           Updates the active weapon animation/cooldown state. Calls `Weapon::Update`.
public  void    UpdateActor_Physics(float deltaSeconds)          Applies physics simulation: jump request, vertical physics, drag, acceleration, velocity integration, movement, and acceleration reset. Skips actors that are not physics simulated.
public  void    UpdateActor_Animations(float deltaSeconds)       Chooses animation state based on weapon firing and movement, resets animation time on state change, and advances animation time. Walk animation can scale by movement speed.
public  void    UpdateActor_AttackAnimation(float deltaSeconds)  Keeps the actor in attack state until the current attack animation reaches its end. Returns to walk after the attack animation duration.
public  void    UpdateActor_OnDeath(float deltaSeconds)          Advances corpse timer for dead actors and destroys them after corpse lifetime expires. Keeps death animation/effects visible temporarily.
public  void    UpdateActor_OnVoidLevelZ()                       Kills the actor if it falls outside the valid world Z range. Used for checking if the player is falling into the void.
public  void    UpdateActor_Lifetime(float deltaSeconds)         Counts down actor lifetime for actors with finite lifetime and kills them when it expires. Useful for projectiles or temporary effects.
```
### Actor Utility Functions

```text
Access  Return  Function                                                   Description
------  ------  ---------------------------------------------------------  -----------
public  void    Attack(float deltaSeconds)                                 Fires the currently equipped weapon if possible (`deltaSeconds` is currently unused).
public  void    TakeDamage(Actor* damagedBy, float amount)                 Reduces health, notifies controller/AI about damage, updates kill/death counters when death happens, and triggers death state. Ignores damage if actor is already dead/destroyed.
public  void    UpdateKillDeathCountersFromOtherPlayers(Actor* damagedBy)  Finds player controllers related to the victim and attacker and updates deaths/kills. Used when a marine/player or demon dies.
public  void    SetActorDeathStates()                                      Marks actor dead, resets corpse timer, switches to death animation, plays death/hurt audio if available, and clears movement. Central death-state setup.
public  void    AddForce(Vec3 const& force)                                Adds to acceleration for forces that should be applied this frame. Continual forces must be applied every frame.
public  void    AddImpulse(Vec3 const& impulse)                            Directly changes velocity by an impulse. Used by weapon hits and collision responses.
```
### Actor "@EventHandler" Functions

```text
Access  Return  Function                         Description
------  ------  -------------------------------  -----------
public  void    OnCollide(Actor* collidedActor)  Handles collision effects such as damage, impulse, and self-death for collision-sensitive actors. Called by map actor collision.
public  void    OnPossessed()                    Handles state changes when a controller takes possession of this actor. Used by both player and AI controllers.
public  void    OnUnpossessed()                  Handles state changes when a controller releases this actor, including restoring AI when appropriate. Prevents AI from being permanently lost after player possession.
```
### Actor Direction Functions

```text
Access  Return  Function                                          Description
------  ------  ------------------------------------------------  -----------
public  void    MoveInDirection(Vec3 direction, float moveSpeed)  Applies force in a desired direction using drag-adjusted acceleration. Caller decides allowed speed.
public  void    TurnInDirection(Vec3 direction, float turnSpeed)  Rotates actor yaw toward a direction by a limited turn speed. Used by AI steering.
```
### Actor Weapons Functions

```text
Access  Return  Function                      Description
------  ------  ----------------------------  -----------
public  int     GetActiveWeaponIndex() const  Returns the index of the currently active weapon in the inventory. Returns `-1` if no match exists.
public  void    EquipWeapon(Weapon* weapon)   Equips a weapon pointer if it belongs to the actor's inventory. Prevents equipping unrelated weapon objects.
public  void    EquipWeapon(int weaponIndex)  Equips a weapon by index. Bounds checked.
public  void    EquipNextWeapon()             Cycles to the next weapon in the inventory. Wraps around.
public  void    EquipPreviousWeapon()         Cycles to the previous weapon in the inventory. Wraps around.
```
### Render + Debug Render Functions

```text
Access  Return  Function                                                                                                                                                                                                              Description
------  ------  --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------  -----------
public  void    Render() const                                                                                                                                                                                                        Renders the actor if visible, using either billboard sprite rendering or debug actor rendering. Main actor draw entry point.
public  void    RenderDebugActor() const                                                                                                                                                                                              Draws debug geometry for the actor collision/body shape. Useful for collision visualization.
public  void    Render_ActorBillboard() const                                                                                                                                                                                         Draws the actor as a billboarded sprite using its current animation UVs. Uses actor definition visuals.
public  Mat44   GetModelMatrix() const                                                                                                                                                                                                Builds the actor model transform from position and orientation. Used by rendering.
public  AABB2   GetSpriteUVsForCurrentAnimation() const                                                                                                                                                                               Selects the correct animation group/direction/frame and returns sprite-sheet UVs. Uses actor state, facing direction, and animation time.
public  void    AddVertsForHitbox3D(std::vector<Vertex>& verts, Vec3 const& start, Vec3 const& end, float radius, Rgba8 const& color, AABB2 const& UVs = AABB2::ZERO_TO_ONE, int numSlices = 16, float angularOffsetDegrees.f) const  Adds cylinder-like debug vertices for an actor hitbox. Uses slices around a capsule/cylinder style shape.
public  void    AddVertsForBeak3D(std::vector<Vertex>& verts, Vec3 const& start, Vec3 const& end, float radius, Rgba8 const& color, AABB2 const& UVs = AABB2::ZERO_TO_ONE, int numSlices = 16, float angularOffsetDegrees.f) const    Adds cone/beak-style debug vertices. Useful for showing actor facing direction.
```
### Mutator Functions

```text
Access  Return  Function                                 Description
------  ------  ---------------------------------------  -----------
public  void    SetPosition(Vec3 position)               Sets actor position. Direct mutation helper.
public  void    SetOrientation(EulerAngles orientation)  Sets actor orientation. Direct mutation helper.
public  void    SetColor(Rgba8 color)                    Sets debug/render color. Mostly debug-related.
```
### Accessor Functions

```text
Access  Return       Function                  Description
------  -----------  ------------------------  -----------
public  Vec3         GetPosition() const       Returns actor position. Read-only accessor.
public  EulerAngles  GetOrientation() const    Returns actor orientation. Read-only accessor.
public  Rgba8        GetColor() const          Returns actor color. Read-only accessor.
public  bool         IsStatic() const          Returns whether this actor behaves as static collision. Used in collision push logic.
public  float        GetPhysicsRadius() const  Returns actor collision radius from definition. Safe actor shape accessor.
public  float        GetPhysicsHeight() const  Returns actor collision height from definition. Safe actor shape accessor.
```
### Actor Jump Functions

```text
Access  Return  Function                                   Description
------  ------  -----------------------------------------  -----------
public  void    RequestJump()                              Queues a jump request if jump rules allow it. Actual jump is processed during physics.
public  void    Jump()                                     Applies the initial vertical jump velocity and starts jump cooldown. Requires the actor to be grounded.
public  void    UpdateVerticalPhysics(float deltaSeconds)  Applies gravity, drag, cooldown, and vertical velocity integration. Handles jump/fall behavior.
public  void    MoveVerticallyAndCollide(float deltaZ)     Moves actor vertically and resolves floor/ceiling collision through the map. Prevents vertical clipping/tunneling.
```
### Helper Functions

```text
Access  Return  Function                   Description
------  ------  -------------------------  -----------
public  bool    IsActorOutOfWorld() const  Checks if the actor has fallen outside the valid Z-level bounds. Used by void-kill logic.
```

---

## ActorDefinition (`ActorDefinition.hpp / ActorDefinition.cpp`)

`ActorDefinition` is the data-driven template for an actor. It parses XML and stores shared stats, collision, physics, camera, AI, weapons, visuals, animations, and sounds used by spawned actors.

### Functions

```text
Access         Return                   Function                                                   Description
-------------  -----------------------  ---------------------------------------------------------  -----------
public                                  ActorDefinition()                                          Default constructor. Used when a definition object is created without immediate XML parsing.
public                                  ~ActorDefinition()                                         Destructor. Currently empty. Sprite/animation ownership may need review if expanded.
public                                  ActorDefinition(XmlElement const& element)                 Parses all major actor definition sections from XML. Base attributes, collision, physics, camera, AI, visuals, sounds, and inventory.
public         Faction                  AssignFaction(XmlElement const& element)                   Converts the XML faction string into the `Faction` enum. Accepts Marine/Demon, defaults to Neutral.
public         void                     ParseActorDefinitionAttributes(XmlElement const& element)  Parses base attributes like name, visibility, health, corpse lifetime, faction, possession, and die-on-spawn. Calls `AssignFaction`.
public         void                     ParseCollision(XmlElement const& element)                  Parses collision radius/height, world/actor collision flags, die-on-collision flag, damage range, and impulse. Reads from child `<Collision>`.
public         void                     ParsePhysics(XmlElement const& element)                    Parses physics simulation flags, flying flag, walk/run speed, drag, and turn speed. Reads from child `<Physics>`.
public         void                     ParseCamera(XmlElement const& element)                     Parses eye height and camera FOV values. Used by player camera when possessing this actor.
public         void                     ParseAI(XmlElement const& element)                         Parses whether AI is enabled plus sight radius and sight angle. Used by `Actor::AssignAIIfEnabled`.
public         void                     ParseInventory(XmlElement const& element)                  Reads weapon names from the actor's inventory XML. Stored as strings to resolve through `WeaponDefinition`.
public         void                     ParseVisuals(XmlElement const& element)                    Parses actor visual data: size, pivot, billboard type, lit/rounded flags, shader, sprite sheet, cell count, and animation groups. Creates shader and sprite sheet resources.
public         void                     ParseAnimationGroups(XmlElement const& element)            Iterates all `<AnimationGroup>` elements under visuals. Calls `ParseEachAnimationGroup`.
public         void                     ParseEachAnimationGroup(XmlElement const& element)         Parses one animation group: state name, speed scaling, seconds per frame, playback type, and direction entries. Adds the group to `m_animationGroups`.
public         ActorAnimationDirection  ParseDirection(XmlElement const& directionElement)         Parses a facing vector and frame range for one directional animation. Returns an `ActorAnimationDirection`.
public         void                     ParseActorSounds(XmlElement const& element)                Loads sound definitions from XML and creates sound IDs. Supports named sounds like hurt/death/etc.
public         SoundID                  GetSoundByName(std::string const& name) const              Searches this definition's sound list by name and returns the loaded sound ID. Returns missing sound ID when absent.
private        SpriteAnimPlaybackType   GetPlaybackTypeFromString(std::string playbackMode) const  Converts playback text into a `SpriteAnimPlaybackType`. Used by animation group parsing.
private        BillboardType            GetBillboardTypeByString(std::string billboardType) const  Converts billboard mode text into the engine billboard enum. Used by visuals parsing.
private        ActorState               GetActorStateFromString(std::string actorState) const      Converts animation state text into `ActorState`. Used by animation group parsing.
public static  void                     InitializeDefinitions(char const* xmlFilePath)             Loads an XML file and creates one `ActorDefinition` per `<ActorDefinition>` element. Appends to static `s_definitions`.
public static  ActorDefinition*         GetByName(const std::string& name)                         Finds a loaded actor definition by name. Returns `nullptr` if not found.
```

---

## ActorHandle (`ActorHandle.hpp / ActorHandle.cpp`)

`ActorHandle` is a compact safe-reference value. It combines an actor UID and actor-array index so code can detect stale references after actors are deleted or slots are reused.

### Functions

```text
Access  Return        Function                                           Description
------  ------------  -------------------------------------------------  -----------
public                ActorHandle()                                      Default constructor. Leaves handle data at its default value.
public                ActorHandle(unsigned int uid, unsigned int index)  Packs the upper 16 bits with UID and lower 16 bits with index. Used by `Map::SpawnActor`.
public  bool          IsValid() const                                    Returns whether this handle is not equal to `ActorHandle::INVALID`. Basic validity check.
public  unsigned int  GetIndex() const                                   Extracts the actor-array index from the lower 16 bits. Used to look up the actor slot.
public  unsigned int  GetUID() const                                     Extracts the UID from the upper 16 bits. Used to detect stale/reused slots.
```

---

## AI (`AI.hpp / AI.cpp`)

`AI` is a `Controller` subclass. It possesses an actor, searches for visible enemies, turns/moves toward targets, attacks when in range, and can remember who damaged it.

### Functions

```text
Access   Return  Function                                                          Description
-------  ------  ----------------------------------------------------------------  -----------
public           AI()                                                              Default constructor. No custom setup.
public           ~AI()                                                             Default destructor. No custom cleanup.
public   void    Update(float deltaSeconds)                                        Updates AI behavior: validates current target, acquires closest visible enemy if needed, turns toward target, moves toward target, jumps over small steps, and attacks when in range. Uses `Map::GetClosestVisibleEnemy`.
public   void    DamagedBy(Actor* damagedBy, float amount)                         Stores the damaging actor as the AI's target when valid. Lets enemies retaliate.
private  bool    ShouldJumpOverStep(Actor* self, Vec3 const& moveDirection) const  Checks whether the AI should jump to climb a small height difference in front of it. Requires grounded actor, no jump cooldown, and step height within range.
```

---

## Controller (`Controller.hpp / Controller.cpp`)

`Controller` is the base class for anything that can possess an actor. `Player` and `AI` both inherit from it.

### Functions

```text
Access  Return  Function                                   Description
------  ------  -----------------------------------------  -----------
public          Controller()                               Default constructor. Base setup only.
public          ~Controller()                              virtual Default virtual destructor. Allows safe derived cleanup.
public  void    Update(float deltaSeconds)                 pure virtual Requires subclasses to implement per-frame behavior. Implemented by `Player` and `AI`.
public  void    Possess(Actor* actor)                      virtual Unpossesses the current actor, clears old controller links, stores the new actor handle, assigns this controller to the new actor, and calls possession callbacks. Central possession handoff.
public  Actor*  GetActor() const                           virtual Resolves the current actor handle through the map and returns the possessed actor. Returns null if map/handle is invalid.
public  void    DamagedBy(Actor* damagedBy, float amount)  virtual Base damage notification hook. Currently does nothing. AI overrides this to target attackers.
```

---

## App (`App.hpp / App.cpp`)

`App` owns the high-level application loop. It creates the engine/game, starts and ends frames, handles global quit, and forwards update/render to `Game`.

### Functions

```text
Access         Return  Function                      Description
-------------  ------  ----------------------------  -----------
public                 App()                         Creates engine configuration, initializes the engine, creates the game, subscribes the quit event, adds console help text, toggles debug rendering, and sets FPS cursor mode. Global `g_app`, `g_engine`, and `g_rng` support this flow.
public                 ~App()                        Deletes the game and engine. Top-level cleanup.
public         void    RunFrame()                    Calculates clamped delta time, begins engine frame, updates app/game, renders, and ends engine frame. Main per-frame loop.
public         void    Update()                      Skips game update while console is open; otherwise handles app-level keyboard input and updates the game. Prevents gameplay input while console is active.
public         void    Render() const                Clears the screen and asks the game to render. Uses black clear color.
public         void    SetIsQuitting()               Sets the app quit flag. Called by quit events.
public         bool    IsQuitting() const            Returns whether the app should exit. Main loop can poll this.
public         void    UpdateInputFromKeyboard()     Handles app-level keys: slow motion, pause, single-step, and game reset. Uses `T`, `P`, `O`, and `F12`.
public         void    AddTextToDevConsole()         Prints control instructions and dev-console command help. Runs during app startup.
public static  bool    OnEventQuit(EventArgs& args)  Event callback that marks the app as quitting. Subscribed to the `quit` event.
```

---

## Game (`Game.hpp / Game.cpp`)

`Game` owns the overall game state machine, players, current map, cameras, assets, audio, debug commands, objective flow, score saving, and most UI/HUD rendering.

### Construction and basic functions

```text
Access  Return  Function  Description
------  ------  --------  -----------
public          Game()    Sets global `g_game`, attaches the game clock to the system clock, and calls `Startup`. Creates the main game object.
public          ~Game()   Calls `Shutdown`. Cleans up owned game resources.
```
### Game Core Functions

```text
Access  Return  Function    Description
------  ------  ----------  -----------
public  void    Startup()   Initializes state, font, cameras, XML data, skybox/menu/victory textures, lights, sounds, commands, death messages, and lobby music. Main game initialization.
public  void    Shutdown()  Deletes players, cameras, and map, then clears game pointer ownership. Top-level game cleanup.
```
### Startup Functions

```text
Access  Return  Function                                    Description
------  ------  ------------------------------------------  -----------
public  void    SubscribeGameFunctions()                    Registers dev-console commands such as music/SFX volume, kill players/demons, and FOV control. Uses the engine event system.
public  void    SetLightObjects()                           Initializes sun direction, sun intensity, and ambient intensity. Used for lit rendering.
public  void    LoadSkybox()                                Loads the galaxy skybox texture. Recoverable warning if missing.
public  void    LoadMainMenuImage()                         Loads the attract/main menu background texture. Recoverable warning if missing.
public  void    LoadVictoryImage()                          Loads the victory/leaderboard background texture. Used after objective completion.
public  void    LoadEasterEggSounds()                       Loads the secret/easter egg background music. `Portals.wav` in visible code.
public  void    InitializeRun()                             Resets objective completion, score-save flags, objective timer, run start time, and latest-score tracking. Called at game start.
public  void    ImportDataFromXML()                         Loads game config, tile definitions, actor definitions, weapon definitions, resolves weapon references, and loads map definitions. Main data-driven setup.
public  void    LoadGameConfigXML(char const* xmlFilePath)  Reads music paths, sound paths, volume, and window aspect from game config XML. Creates audio resources.
public  void    CreateDeathMessagesForPlayerDeath()         Populates possible death messages. Called during startup.
public  void    CreateMap()                                 Loads the default map name from config and creates the current `Map` from its definition. Defaults to `GoldMap` in visible code.
public  void    StartGame()                                 Creates the map, initializes a new run, spawns joined players, switches them to actor mode, and starts in-game music. Called when leaving lobby into gameplay.
public  void    StartupCameras()                            Creates and configures world/screen cameras. Used during startup.
```
### Shutdown Functions

```text
Access  Return  Function                 Description
------  ------  -----------------------  -----------
public  void    ShutdownGame()           Deletes players/map for the active run and switches music back to lobby music. Used when returning to menu.
public  void    ShutdownCameras()        Deletes owned cameras. Startup/shutdown pair.
public  void    DeletePlayerFromScene()  Deletes player objects and clears the player list. Used during shutdown/reset.
public  void    DeleteMap()              Deletes the current map and clears its pointer. Used during shutdown/reset.
```
### Update Functions

```text
Access  Return  Function                                     Description
------  ------  -------------------------------------------  -----------
public  void    Update()                                     Updates the game clock and dispatches update logic based on current game state. Main game update entry point.
public  void    Update_DevConsole()                          Handles dev-console related update behavior. Keeps console integration separate.
public  void    Update_AttractState(float deltaSeconds)      Updates the attract/main-menu state. Uses input to transition toward lobby/game.
public  void    Update_LobbyState(float deltaSeconds)        Updates lobby join/leave/back/start behavior. Manages players before the run begins.
public  void    Update_GameState(float deltaSeconds)         Updates active gameplay systems such as players, map, objective, and debug world. Main in-game state update.
public  void    Update_DebugWorld(float deltaSeconds)        Handles debug-world changes like lighting and other debug inputs. Mostly debug tuning.
public  void    Update_PlayerViewports()                     Assigns each player a viewport based on current player count. Required for split screen.
public  void    Update_Map(float deltaSeconds)               Updates the current map when it exists. Calls `Map::Update`.
public  void    Update_PlayerInGame(float deltaSeconds)      Updates active players during gameplay. Calls each player's update path.
public  void    Update_PlayerCamera(float deltaSeconds)      Updates player camera-related state. Keeps player camera refresh separate.
public  void    Update_LeaderboardState(float deltaSeconds)  Updates the post-victory leaderboard/menu state. Handles returning to menu.
public  void    Update_GameObjective(float deltaSeconds)     Checks objective progress, waits after completion, and transitions to leaderboard. Objective is killing all demons.
public  void    Update_DemonCount(float deltaSeconds)        Recounts remaining demons. Used by objective UI.
public  void    UpdateNewPlayerOnJoin()                      Handles newly joined players and viewport/controller setup. Lobby helper.
public  void    UpdatePlayerOnLeave()                        Handles leaving/removing players. Lobby helper.
public  void    UpdateGameStateFromKeyboard()                Handles keyboard/controller state transitions and gameplay-level hotkeys. Used by state-specific updates.
public  void    UpdateOnBack()                               Handles Back/Escape-style navigation. Used for menu/lobby/leaderboard return behavior.
```
### Lobby-Related + Helper Functions

```text
Access  Return         Function                                               Description
------  -------------  -----------------------------------------------------  -----------
public  void           AddPlayerToScene(int controllerIndex)                  Creates a player for the controller, stores it, updates viewports, spawns the player into the map, and switches to actor mode. Assumes current map exists.
public  Player*        CreatePlayer(int controllerIndex)                      Allocates and initializes a player object for a keyboard/controller index. Used by lobby join flow.
public  void           SpawnPlayerIntoCurrentMap(Player& player)              Spawns a player actor in the current map. Uses `Map::SpawnPlayer`.
public  void           OnPlayerJoinViaInput()                                 Checks input and adds players to the lobby/game when join buttons are pressed. Supports keyboard/controller joining.
public  void           RemovePlayerFromLobby(Player* player)                  Removes a player from the lobby player list and deletes it. Updates viewports afterward.
public  int            GetTotalJoinedPlayer() const                           Counts players currently joined. Used by lobby rendering/logic.
public  Player const*  GetFirstJoinedPlayer() const                           Returns the first joined player, if any. Useful for menu/input ownership.
public  Player*        GetPlayerByControllerIndex(int controllerIndex) const  Finds a player using a specific controller index. Prevents duplicate joins.
public  std::string    GetControllerText(Player const* player) const          Returns display text for keyboard/controller assignment. Used in lobby UI.
```
### "@EventHandler" Functions

```text
Access  Return  Function                                    Description
------  ------  ------------------------------------------  -----------
public  void    OnEventQuitViaInput()                       Handles quit behavior from gameplay/menu input. Usually tied to Escape/back behavior.
public  void    OnEventExitToMenuViaInput()                 Returns from gameplay/leaderboard to menu flow. Shuts down active run as needed.
public  void    OnEventUnlockSecretMusic()                  Switches to secret/easter egg music. Triggered by special game code.
public  void    OnEventAdjustBGMVolume(float volumeAmount)  Changes background music volume and applies it to active music. Runtime audio tuning.
public  void    OnEventAdjustSFXVolume(float sfxAmount)     Changes SFX volume and applies it to actors/weapons. Persists until app quit in visible code.
public  void    OnEventKillPlayers()                        Kills all player-controlled actors. Debug command/event helper.
public  void    OnEventKillDemons()                         Kills all demon actors. Debug command/event helper.
public  void    OnEventSetFOV(float fov)                    Applies FOV override to player one. Debug command helper.
```
### Render Functions

```text
Access  Return  Function                                                                                                                 Description
------  ------  -----------------------------------------------------------------------------------------------------------------------  -----------
public  void    Render() const                                                                                                           Main render dispatcher for the current game state. Handles attract, lobby, game, leaderboard, console, etc.
public  void    RenderLobbyMode() const                                                                                                  Draws the lobby screen and player join blocks. Uses player/controller data.
public  void    RenderLobbyPlayerBlock(std::vector<Vertex>& verts, Player const* player, int playerNumber, AABB2 const& blockBox) const  Adds text/geometry for one player slot in the lobby UI. Shows joined/controller status.
public  void    RenderGameState() const                                                                                                  Renders active gameplay: player views, world/map, skybox, HUD, and overlays. Main in-game render path.
public  void    RenderWeaponHUD(Player const* player) const                                                                              Draws weapon sprite/reticle HUD for a player's active weapon. Uses weapon definition HUD data.
public  void    RenderPlayerUI() const                                                                                                   Draws player UI elements. General UI render hook.
public  void    RenderDebugScreens() const                                                                                               Draws debug screen overlays. Debug visualization helper.
public  void    RenderPlayer() const                                                                                                     Renders player camera views. Used in game-state rendering.
public  void    RenderScreenUI(Player const* player) const                                                                               Renders current player screen-space UI: health/death/objective/damage tint/etc. Per-player screen camera UI.
public  void    RenderDeathOverlay(Player const* player) const                                                                           Draws overlay effects when a player is dead. Used in player UI.
public  void    RenderScreenUI_Old(Player const* player) const                                                                           Older screen UI rendering path kept for reference. Can be removed once no longer needed.
public  void    RenderMainMenuBackgroundImage() const                                                                                    Draws the main menu background image. Used in attract/lobby screens.
public  void    RenderSkybox(Player const* player) const                                                                                 Draws the skybox around a player's camera. Uses custom skybox UV helpers.
public  void    RenderConsole() const                                                                                                    Draws the dev console if visible. Uses engine console.
public  void    RenderAttractMode() const                                                                                                Renders the attract/main menu state. Includes background and menu text.
public  void    RenderBasisLabels() const                                                                                                Draws world basis/debug labels. Debug rendering helper.
public  void    RenderDeathMessageForPlayerDeath(Player const* player) const                                                             Draws a random death message for a dead player. Uses bitmap font.
public  void    RenderRedDamageTint(Player const* player) const                                                                          Draws a red screen tint pulse when the player recently took damage. Alpha scales with missing health and pulse timer.
public  void    RenderLeaderboardMenu() const                                                                                            Draws objective complete screen, top scores, and latest run score panel. Shows top 10 plus personal score.
public  void    RenderGameObjectiveUI(Player const* player) const                                                                        Draws objective text and remaining demon count. Used during gameplay.
```
### Skybox Functions

```text
Access  Return      Function                                                                                                                                                                      Description
------  ----------  ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------  -----------
public  void        AddVertsForSkyboxQuad3D(std::vector<Vertex>& verts, Vec3 const& bottomLeft, Vec3 const& bottomRight, Vec3 const& topRight, Vec3 const& topLeft, RotatedUVs const& uvs) const  Adds one skybox quad with rotated UV coordinates. Used by `RenderSkybox`.
public  RotatedUVs  GetRotatedUVsFromAABB2(AABB2 const& uvs, int rotationDegrees) const                                                                                                           Rotates the four corners of a UV box by 0/90/180/270 degrees. Helps orient skybox tile faces.
public  AABB2       FlipUForSkybox(AABB2 const& uvs) const                                                                                                                                        Returns UVs with U coordinates flipped. Skybox texture helper.
public  AABB2       FlipVForSkybox(AABB2 const& uvs) const                                                                                                                                        Returns UVs with V coordinates flipped. Skybox texture helper.
```
### Objective Functions

```text
Access  Return  Function                                       Description
------  ------  ---------------------------------------------  -----------
public  void    CompleteGameObjective()                        Marks the objective complete and records final time/kills/deaths. Starts post-objective delay.
public  void    AppendScoreToFile(TopScoreEntry const& score)  Appends one score entry to `topscores.txt`. Stores time, kills, and deaths.
public  void    SaveCurrentScoreToFile()                       Builds the current run score, appends it, reloads/sorts scores, and caches the latest score index. Called once per completed run.
public  void    LoadTopScoresFromFile()                        Reads score entries from `topscores.txt` into memory. Handles leaderboard persistence.
public  void    SortTopScores()                                Sorts loaded scores using `CompareTopScores`. Prioritizes kills, deaths, then time.
public  int     GetTotalPlayerKills() const                    Sums kills across all players. Used for score entry.
public  int     GetTotalPlayerDeaths() const                   Sums deaths across all players. Used for score entry.
public  bool    AreAllDemonsDead() const                       Checks actors in the map and returns true when no living demons remain. Main objective condition.
```
### GameState Helper Functions

```text
Access  Return      Function                      Description
------  ----------  ----------------------------  -----------
public  GameStates  GetGameState() const          Returns current game state enum. Basic state accessor.
public  void        GenerateRandomDeathMessage()  Picks a random message from the stored death message list. Used when a player dies.
```
### Debug Player Functions

```text
Access  Return  Function              Description
------  ------  --------------------  -----------
public  float   GetPlayerFOV() const  Returns player one's current FOV. Used by command/debug display.
```
### Leaderboard Functions

```text
Access  Return  Function                                                                       Description
------  ------  -----------------------------------------------------------------------------  -----------
public  Rgba8   GetLeaderboardRowColor(int scoreIndex) const                                   Returns display color for a leaderboard row, highlighting the latest run when appropriate. Used by leaderboard rendering.
public  bool    DoScoresMatch(TopScoreEntry const& scoreA, TopScoreEntry const& scoreB) const  Compares two score entries for equality. Used to identify latest run in score list.
public  void    CacheCurrentRunLeaderboardIndex()                                              Finds and stores where the latest run appears in the sorted leaderboard. Used to decide whether it is a top-10 score.
```
### Command Functions - DevConsole

```text
Access         Return  Function                                      Description
-------------  ------  --------------------------------------------  -----------
public static  bool    Command_GameCommands(EventArgs& args)         Prints available game commands/control help. Dev-console command.
public static  bool    Command_GameCode(EventArgs& args)             Handles a hidden/game-code command. Used for easter egg behavior.
public static  bool    Command_ToggleMusicVolume(EventArgs& args)    Parses command args and adjusts BGM volume. Dev-console command.
public static  bool    Command_ToggleSoundFXVolume(EventArgs& args)  Parses command args and adjusts SFX volume. Dev-console command.
public static  bool    Command_KillPlayers(EventArgs& args)          Triggers killing all players. Dev-console command.
public static  bool    Command_KillDemons(EventArgs& args)           Triggers killing all demons. Dev-console command.
public static  bool    Command_SetFOV(EventArgs& args)               Parses FOV argument and applies it to the player. Dev-console command.
```
### Skybox Static Functions

```text
Access         Return  Function                                            Description
-------------  ------  --------------------------------------------------  -----------
public static  AABB2   GetSkyboxTileUVs(int skyboxTileX, int skyBoxTileY)  Converts a skybox tile coordinate into normalized UVs. Used to sample a skybox atlas.
```
### Objective Static Functions

```text
Access         Return  Function                                                          Description
-------------  ------  ----------------------------------------------------------------  -----------
public static  bool    CompareTopScores(TopScoreEntry const& a, TopScoreEntry const& b)  Sorting rule for leaderboard entries. Higher kills first, fewer deaths next, faster time next.
```

---

## Player (`Player.hpp / Player.cpp`)

`Player` is the controller layer between input and the possessed actor or free-fly debug camera. It also owns the world camera and screen/UI camera.

### Construction and basic functions

```text
Access  Return         Function                               Description
------  -------------  -------------------------------------  -----------
public                 Player(Game* owner)                    Constructs the player, initializes camera position/orientation, sets up perspective projection, sets camera-to-render transform, and stores the current map from the owning game. Used when a player joins or is created by the game.
public                 ~Player()                              Destructor. Currently empty. Add cleanup here only if `Player` starts owning heap resources.
public  void           Update(float deltaSeconds)             Main per-frame update for the player. Refreshes current map, processes input, updates world camera, updates screen camera, checks debug raycasts, and updates damage pulse timer. Called by `Game::Update`.
public  void           UpdateInput(float deltaSeconds)        Routes input based on player mode and controller type. Uses free-fly camera input in camera mode, actor input in actor mode, and forces actor mode if more than one player exists. Central input dispatcher.
public  void           UpdateActorInput_Debug()               Handles debug-only player commands like possessing the next actor and switching between camera/actor mode. Uses `N` and `F` in the visible code.
public  void           UpdateDamagePulse(float deltaSeconds)  Watches the possessed actor’s health and starts/reduces a damage tint pulse when health drops. Resets safely when switching actors or respawning. Prevents fake pulse on respawn/new possession.
public  void           UpdateDebugRaycasts()                  In free-camera mode, casts short/long debug rays on mouse click and asks the map to draw the hit result. Useful for collision/raycast debugging.
public  void           UpdateCamera()                         Updates the world camera based on current mode. In free camera mode, uses `m_cameraPosition`; in actor mode, places the camera at the actor eye height and uses actor FOV/orientation. Also lowers camera as actor dies.
public  void           UpdateScreenCamera()                   Sets up the orthographic UI/screen camera for the player viewport. Uses `SCREEN_SIZE_X/Y`.
public  void           Render() const                         Placeholder render function. Currently empty. UI/weapon rendering may live elsewhere.
public  void           SwitchPlayerMode()                     Toggles between `PLAYER_MODE_ACTOR` and `PLAYER_MODE_CAMERA`. Useful for debugging possession/free camera.
public  void           ClearFOVOverride()                     Disables the manual FOV override so the actor definition can control FOV again. Used after commands or resets.
public  Camera&        GetCamera()                            Returns mutable world camera reference. Non-const overload.
public  Camera const&  GetCamera() const                      Returns read-only world camera reference. Const overload.
public  Camera&        GetScreenCamera()                      Returns mutable screen camera reference. Non-const overload.
public  Camera const&  GetScreenCamera() const                Returns read-only screen camera reference. Const overload.
public  Vec3           GetCameraForward() const               Returns the forward direction of the possessed actor in actor mode; otherwise returns the free camera forward direction. Useful for debug raycasts and aiming.
public  PlayerMode     GetPlayerMode() const                  Returns current player mode. Actor or camera mode.
public  float          GetFOV() const                         Returns current FOV value. Used by commands/UI.
public  void           SetPlayerMode(PlayerMode playerMode)   Directly sets player mode. Used by respawn/spawn logic.
public  void           SetViewport(AABB2 const& viewport)     Saves viewport and applies it to both world and screen cameras. Important for split screen.
public  void           SetFOV(float fovDegrees)               Clamps FOV to `[30, 110]`, stores it, and enables FOV override. Lets console/debug commands control FOV.
```
### Keyboard updates

```text
Access   Return  Function                                                     Description
-------  ------  -----------------------------------------------------------  -----------
private  void    UpdateCameraInput_Keyboard(float deltaSeconds)               Handles keyboard + mouse free-fly camera movement, reset, speed boost, yaw/pitch, roll, and vertical movement. Uses WASD, mouse, Q/E, Z/C, Shift.
private  void    UpdateCameraInput(float deltaSeconds)                        Combined keyboard/controller free-camera movement and rotation path. Appears to be an older/general version beside specific keyboard/controller versions.
private  void    UpdateWeaponSwitching_Keyboard(Actor* actor)                 Changes equipped weapon using arrow keys or number keys. Calls `EquipPreviousWeapon`, `EquipNextWeapon`, or `EquipWeapon(index)`.
private  void    UpdateActorInput_Keyboard(Actor* actor, float deltaSeconds)  Handles keyboard/mouse control of a possessed actor: aiming, movement, sprinting, jumping, firing, and weapon switching. Calls actor methods instead of directly changing most actor internals.
```
### Controller updates

```text
Access   Return  Function                                                                   Description
-------  ------  -------------------------------------------------------------------------  -----------
private  void    UpdateCameraInput_Controller(float deltaSeconds)                           Handles controller free-fly camera movement, reset, speed boost, yaw/pitch, roll, and vertical movement. Uses sticks, triggers, bumpers, Start, A.
private  void    UpdateActorInput_Controller(Actor* actor, float deltaSeconds)              Handles controller control of a possessed actor: aiming, movement, sprinting, firing, and weapon switching. Falls back to free-camera controller input if actor is null.
private  void    UpdateWeaponSwitching_Controller(Actor* actor, XBoxController controller)  Changes equipped weapon from controller buttons. Left/right cycle weapons; X/Y select slots in visible code.
private  void    DebugPossessNextActor()                                                    Searches the map actor list for the next alive, possessable actor and possesses it. Skips null, destroyed, dead, same, or non-possessable actors.
```

---

## Map (`Map.hpp / Map.cpp`)

`Map` owns map tiles, generated geometry, actor storage, collision, raycasts, actor spawning, and map rendering.

### Construction and basic functions

```text
Access  Return  Function                                        Description
------  ------  ----------------------------------------------  -----------
public          Map() [deleted]                                 Deleted default constructor. `Map` must be created with a `Game*` owner and `MapDefinition*`.
public          Map(Game* owner, MapDefinition* mapDefinition)  Creates a map from a `MapDefinition`, loads dimensions/shader/texture, then creates tiles, geometry, GPU buffers, and actors. Dies if `mapDefinition` is null.
public          ~Map()                                          Deletes actors, clears actor list, deletes vertex/index buffers. Owns actors and map GPU buffers.
```
### Map Creation Geometry Functions

```text
Access  Return  Function                                                                                                      Description
------  ------  ------------------------------------------------------------------------------------------------------------  -----------
public  void    CreateTiles()                                                                                                 Clears/reserves the tile array, reads the map image, and creates one tile per image pixel. Calls `CreateEachTile`.
public  void    CreateEachTile(Image const& mapImage, int x, int y)                                                           Reads a map pixel, finds the matching `TileDefinition`, creates a tile, and optionally assigns height-map column height. Flips Y when reading the image.
public  void    CreateGeometry()                                                                                              Clears CPU geometry arrays and chooses legacy flat geometry or height-map column geometry. Branches on `HasHeightImage()`.
public  void    CreateGeometry_Legacy()                                                                                       Builds classic flat map geometry: solid tiles become wall blocks; non-solid tiles get floors and optional ceilings. Uses tile definition UVs.
public  void    CreateGeometry_HeightMap()                                                                                    Builds column-based terrain geometry from height-map data. Columns above 0 become blocks; height 0 becomes walkable floor.
public  void    AddNorthWall(AABB3 const& bounds, AABB2 const& UVs)                                                           Adds the north-facing side quad. Uses `bounds` corners.
public  void    AddSouthWall(AABB3 const& bounds, AABB2 const& UVs)                                                           Adds the south-facing side quad. Uses `bounds` corners.
public  void    AddEastWall(AABB3 const& bounds, AABB2 const& UVs)                                                            Adds the east-facing side quad. Uses `bounds` corners.
public  void    AddWestWall(AABB3 const& bounds, AABB2 const& UVs)                                                            Adds the west-facing side quad. Uses `bounds` corners.
public  void    AddGeometryForWalkableFloor(int x, int y, TileDefinition* tileDef)                                            Adds floor geometry for a tile with no height column. Uses floor sprite UVs.
public  void    AddGeometryForBlockColumn(int x, int y, int columnHeight, TileDefinition* tileDef)                            Adds stacked block geometry for a tile up to `columnHeight`. Calls visible-face generation for each z level.
public  void    AddVisibleFacesForBlock(int x, int y, int z, AABB3 const& bounds, AABB2 const& wallUVs, AABB2 const& topUVs)  Adds only faces that are not hidden by neighboring solid blocks. Reduces unnecessary internal faces.
public  void    AddGeometryForWall(const AABB3& bounds, const AABB2& UVs)                                                     Adds north, south, east, and west wall faces for a block/tile. Does not add top/bottom.
public  void    AddGeometryForFloor(const AABB3& bounds, const AABB2& UVs)                                                    Adds a floor quad at the bottom of the bounds. Uses `AddQuadToBuffers`.
public  void    AddGeometryForCeiling(const AABB3& bounds, const AABB2& UVs)                                                  Adds a ceiling quad at the top of the bounds. Reverse winding compared with floor.
public  void    AddGeometryForTopFace(const AABB3& bounds, const AABB2& UVs)                                                  Adds the top face of a height-map block. For visible upper surfaces.
public  void    AddGeometryForBottomFace(AABB3 const& bounds, AABB2 const& UVs)                                               Adds the bottom face of a block. Useful when blocks can be seen from below.
```
### Height Map Creation Functions

```text
Access  Return  Function                                                      Description
------  ------  ------------------------------------------------------------  -----------
public  Rgba8   GetHeightColorFromHeightMap(int x, int y) const               Reads the grayscale/height texel for a tile coordinate. Returns black if no height image exists.
public  int     ConvertHeightTexelToColumnHeight(Rgba8 const& color) const    Converts a height-map color to an integer column height. Uses red channel as grayscale and clamps to max height.
public  int     GetColumnHeightAtTile(int x, int y) const                     Returns a tile’s stored column height. Returns 0 if tile is invalid.
public  float   GetWalkableFloorHeightAtPosition(Vec3 const& position) const  Converts a world position to tile coords and returns that tile’s column height as floor height. Used for terrain walking/floor checks.
```
### Tile Helper Functions

```text
Access  Return       Function                                          Description
------  -----------  ------------------------------------------------  -----------
public  IntVec2      GetTileCoordsFromIndex(int index) const           Converts a flat tile array index to `(x, y)` coords. `x = index % width`, `y = index / width`.
public  int          GetIndexFromTileCoords(IntVec2 tileCoords) const  Converts `(x, y)` tile coords to a flat array index. `x + y * width`.
public  bool         IsBlockSolid(int x, int y, int z) const           Returns whether a tile has a solid block at a given z height. Uses `Tile::HasBlockAtHeight`.
public  Tile const*  GetTile(int x, int y) const                       Returns a tile pointer if coords are in bounds; otherwise returns null. Safe tile lookup.
public  AABB3        GetTileBounds(int x, int y) const                 Builds the 3D AABB for a tile. In height-map mode, max Z becomes column height. Base is always tile min at z = 0.
public  float        GetWallTopHeightForTile(int x, int y) const       Returns wall top height. Currently fixed to `1.f`. Legacy helper.
public  float        GetFloorHeightForTile(int x, int y) const         Returns 0 in legacy mode or the tile column height in height-map mode. Used for floor collision/height checks.
public  bool         IsSolidTile(int x, int y) const                   Returns whether a tile exists and is solid. Safe solidity check.
```
### Actors Creation Functions

```text
Access  Return  Function                                          Description
------  ------  ------------------------------------------------  -----------
public  void    CreateActors()                                    Spawns all non-`SpawnPoint` actors from map definition spawn info. Marked as legacy in the header.
public  Actor*  SpawnActor(const SpawnInfo& spawnInfo)            Finds a slot, increments UID, creates an `Actor`, assigns its handle, stores it, and lets AI possess it if needed. Central actor factory.
public  Actor*  SpawnPlayer(Player& player)                       Chooses a random `SpawnPoint`, converts it into a `Marine`, spawns it, and has the player possess it. Dies if no spawn points or marine definition missing.
public  Actor*  GetActorByHandle(const ActorHandle handle) const  Safely dereferences an actor handle by checking index validity, null slot, and matching handle data. Prevents stale handle bugs.
```
### Actors Deletion Functions

```text
Access  Return  Function                 Description
------  ------  -----------------------  -----------
public  void    DeleteDestroyedActors()  Deletes actors marked destroyed and clears their slots. Also unpossesses any attached controller first. Keeps actor array reusable.
```
### Actors Helper Functions

```text
Access  Return  Function                                                    Description
------  ------  ----------------------------------------------------------  -----------
public  Actor*  GetClosestVisibleEnemy(Actor const& requestingActor) const  Finds the closest living enemy inside sight radius/angle with line of sight. Used by AI targeting.
```
### Buffer Creation Functions

```text
Access  Return  Function         Description
------  ------  ---------------  -----------
public  void    CreateBuffers()  Creates vertex/index buffers if needed and copies CPU geometry to the GPU. Uses `VertexPCUTBN` vertex data.
```
### Bounds Check and Tiles Functions

```text
Access  Return  Function                                        Description
------  ------  ----------------------------------------------  -----------
public  bool    IsPositionInBounds(const Vec3& position) const  Checks whether a world-space XY position is inside the map dimensions. Ignores z.
public  bool    AreCoordsInBounds(int x, int y) const           Checks whether tile coords are inside map bounds. Used before indexing `m_tiles`.
```
### General Updates

```text
Access  Return  Function                    Description
------  ------  --------------------------  -----------
public  void    Update(float deltaSeconds)  Updates every actor, resolves actor-vs-actor collision, resolves actor-vs-map collision, deletes destroyed actors, and respawns dead players. Main map update loop.
public  void    RespawnPlayerIfDead()       Checks game players and respawns any player with no current actor, then switches them back to actor mode. Keeps players active after death/destruction.
```
### Collision Updates

```text
Access  Return  Function                                             Description
------  ------  ---------------------------------------------------  -----------
public  void    CollideActors()                                      Checks every pair of actors and calls pairwise collision resolution. Double loop over actor list.
public  void    CollideActors(Actor* actorA, Actor* actorB)          Resolves actor-vs-actor cylindrical overlap, pushes actors apart, and calls collision callbacks. Skips dead, null, same, owner/projectile relationships, and non-collidable actors.
public  void    CollideActorsWithMap()                               Applies world collision to every actor. Calls single-actor overload.
public  void    CollideActorsWithMap(Actor* actor)                   Pushes an actor out of nearby solid tile AABBs, zeroes corrected velocity axes, kills actors that die on collision, then checks floor/ceiling. Performs multiple push passes for stability.
public  void    CollideActorWithFloorAndCeiling(Actor* actor) const  Clamps/resolves actor vertical position against floor and ceiling. Used after XY world collision.
public  float   GetFloorHeightForActor(Actor const& actor) const     Determines floor height under/near an actor. Used by vertical physics/collision.
public  float   GetCeilingHeightForActor(Actor const& actor) const   Determines ceiling height above/near an actor. Used to prevent vertical clipping.
```
### Render Functions

```text
Access  Return  Function                Description
------  ------  ----------------------  -----------
public  void    Render() const          Draws the map indexed vertex buffer, then renders all actors, then restores renderer bindings/states. Requires vertex/index buffers, texture, and shader.
public  void    RenderPlayerUI() const  Placeholder/legacy UI rendering hook. Visible code returns if there are no actors.
```
### Raycast Functions

```text
Access  Return           Function                                                                                                                                                                       Description
------  ---------------  -----------------------------------------------------------------------------------------------------------------------------------------------------------------------------  -----------
public  RaycastResult3D  RaycastVsActors(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, Actor const* actorToIgnore) const                                                         Casts against actors and returns the closest actor hit. Can ignore a specific actor.
public  RaycastResult3D  RaycastVsSingleActor(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, Actor const* actor, Actor const* actorToIgnore = nullptr) const                      Casts against one actor’s collision shape. Useful for line-of-sight and weapon checks.
public  RaycastResult3D  RaycastVsActorCaps(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, Vec2 const& actorCenterXY, float actorRadius, float actorMinZ, float actorMaxZ) const  Tests ray against the top/bottom caps of an actor cylinder. Complements side-cylinder raycast.
public  RaycastResult3D  RaycastVsWorldGrid(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength) const                                                                                  Performs grid stepping through world tiles to find wall/block impact. DDA-style tile traversal.
public  RaycastResult3D  RaycastVsFloorAndCeiling(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength) const                                                                            Tests ray against floor/ceiling surfaces. Useful for 3D ray hits.
public  RaycastResult3D  RaycastAll(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, Actor const* actorToIgnore) const                                                              Combines actor, world-grid, floor, and ceiling raycasts and returns the closest valid hit. Main raycast entry point.
```
### Raycast Helper Functions

```text
Access   Return           Function                                                                                                                                                   Description
-------  ---------------  ---------------------------------------------------------------------------------------------------------------------------------------------------------  -----------
public   void             DebugRenderRaycastResult(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, RaycastResult3D const& result)                               Draws debug line/sphere/arrow for a raycast result. Helps visualize ray hit position and normal.
public   bool             IsInitializeGridRaycastStepInfoSuccessful(Vec3 const& rayStart, Vec3 const& rayForwardNormal, GridRaycastStepInfo& stepInfo) const                         Initializes tile stepping data for grid raycasting; fails if XY direction is zero. Sets tile, step direction, and t values.
public   RaycastResult3D  GetGridRaycastStartHitIfInsideSolid(Vec3 const& rayStart, Vec3 const& rayForwardNormal, GridRaycastStepInfo& stepInfo) const                               Returns an immediate hit if the ray starts inside a solid tile. Handles inside-wall starts.
public   RaycastResult3D  GetValidWallHitResult(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float hitT, float rayLength, int tileX, int tileY, Vec3 const& hitNormal) const  Builds a valid raycast hit result for a wall/tile impact if within ray length and bounds. Shared helper for grid stepping.
public   RaycastResult3D  SingleStepInXGrid(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, GridRaycastStepInfo& stepInfo) const                                Advances the grid raycast one tile in X and checks for a hit. Used by DDA traversal.
public   RaycastResult3D  SingleStepInYGrid(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, GridRaycastStepInfo& stepInfo) const                                Advances the grid raycast one tile in Y and checks for a hit. Used by DDA traversal.
public   RaycastResult3D  RaycastVsCornerTile(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, GridRaycastStepInfo& stepInfo) const                              Handles the case where a ray crosses an X and Y boundary at nearly the same time. Prevents corner ambiguity.
public   bool             CanContinueWorldGridRaycast(GridRaycastStepInfo const& stepInfo, float rayLength) const                                                                    Decides if the grid raycast should keep stepping. Checks distance/bounds style conditions.
public   RaycastResult3D  PerformNextWorldGridRaycastStep(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, float epsilon, GridRaycastStepInfo& stepInfo) const   Chooses whether to step in X, Y, or handle a corner based on current t values. Core DDA decision helper.
private  AABB2            GetUVsForSpriteCoords(IntVec2 const& spriteCoords) const                                                                                                   Converts sprite-sheet cell coordinates to normalized UVs. Validates cell count.
private  unsigned int     FindAvailableActorSlot() const                                                                                                                             Finds a reusable null actor slot or returns the next append index. Supports handle/index reuse safely.
private  void             AddQuadToBuffers(Vec3 const& p0, Vec3 const& p1, Vec3 const& p2, Vec3 const& p3, AABB2 const& UVs)                                                         Adds one quad to the CPU vertex/index arrays, including position, UVs, normal/tangent/bitangent data. Used by all face helpers.
```

---

## Weapon (`Weapon.hpp / Weapon.cpp`)

`Weapon` represents a usable weapon instance owned by an actor. It uses `WeaponDefinition` data to fire rays, projectiles, melee attacks, play sounds, and update HUD animation.

### Functions

```text
Access   Return                      Function                                                                                                                 Description
-------  --------------------------  -----------------------------------------------------------------------------------------------------------------------  -----------
public                               Weapon()                                                                                                                 Constructor. Currently empty. Setup is mostly through public fields/definition.
public                               ~Weapon()                                                                                                                Destructor. Currently empty. Add cleanup only if weapon starts owning resources.
public   void                        Update(float deltaSeconds)                                                                                               Advances weapon animation time, returns attack animations to idle when finished, and loops idle animation. Uses `GetAnimationByState`.
public   void                        FireWeapon()                                                                                                             Checks definition, owner, owner alive state, map, and cooldown. Starts attack animation, computes fire start, plays fire sound, sets cooldown, then fires rays/projectiles/melee. Main weapon firing entry point.
public   Vec3                        GetRandomDirectionInCone(float coneDegrres) const                                                                        Returns owner forward direction randomized inside a cone. Used by ray and projectile spread.
public   WeaponAnimationData const*  GetAnimationByState(WeaponAnimationStates state) const                                                                   Finds animation data matching the requested weapon state. Used by update and sprite UV selection.
public   AABB2                       GetSpriteUVsForCurrentAnimation() const                                                                                  Returns UVs for the current weapon animation frame. Used by HUD weapon rendering.
private  void                        FireRays(Map* map, Vec3 const& fireStart)                                                                                Fires configured ray attacks, raycasts into map/actors, spawns blood or bullet hit effects, applies damage, and adds impulse. Uses `m_rayCount`, `m_rayCone`, `m_rayRange`, `m_rayDamage`, `m_rayImpulse`.
private  void                        FireProjectiles(Map* map, Vec3 const& fireStart)                                                                         Spawns configured projectile actors with randomized direction, orientation, speed, and owner. Uses projectile definition fields.
private  void                        FireMelee(Map* map, Vec3 const& forward)                                                                                 Searches nearby actors within melee range/arc and applies melee damage/impulse. Uses melee definition fields.
private  Actor*                      FindRayHitActor(Map* map, Vec3 const& fireStart, Vec3 const& rayDirection, float rayRange, Vec3 const& impactPos) const  Determines whether a raycast impact position corresponds to an actor hit. Helps distinguish actor hits from wall hits.
```

---

## WeaponDefinition (`WeaponDefinition.hpp / WeaponDefinition.cpp`)

`WeaponDefinition` stores XML-authored weapon data. A `Weapon` instance uses these values at runtime.

### Functions

```text
Access         Return                   Function                                        Description
-------------  -----------------------  ----------------------------------------------  -----------
public                                  WeaponDefinition()                              Default constructor. Used before manual setup or XML construction.
public                                  ~WeaponDefinition()                             Default destructor. Some animation objects are heap-allocated in visible code; consider ownership cleanup later.
public                                  WeaponDefinition(XmlElement const& element)     Parses weapon name, refire time, ray/projectile/melee/HUD/sound data from XML. Calls parsing helpers.
public         void                     ParseRayGun(XmlElement const& element)          Parses ray weapon values: count, cone, range, damage range, and impulse. Damage is parsed from `min~max` string.
public         void                     ParseProjectile(XmlElement const& element)      Parses projectile count, cone, speed, and projectile actor name. Actual actor pointer is resolved later.
public         void                     ParseMelee(XmlElement const& element)           Parses melee count, range, arc, damage range, and impulse. Damage is parsed from `min~max` string.
public         void                     ParseSounds(XmlElement const& element)          Parses `Sounds` child XML and loads the fire sound when specified. Uses 3D sound creation.
public         void                     ParseHUD(XmlElement const& element)             Parses HUD shader/texture/reticle/sprite/animation info for weapon display. Creates sprite sheets and animation definitions when textures exist.
public static  void                     InitializeDefinitions(char const* xmlFilePath)  Loads the weapon XML file and creates a `WeaponDefinition` for each `WeaponDefinition` XML element. Populates `s_definitions`.
public static  const WeaponDefinition*  GetByName(const std::string& name)              Finds a weapon definition by weapon name. Returns null if not found.
public static  void                     ResolveReferences()                             Resolves projectile actor names into `ActorDefinition*` references after all actor definitions exist. Dies if a named projectile actor definition is missing.
```

---

## SpawnInfo (`SpawnInfo.hpp / SpawnInfo.cpp`)

`SpawnInfo` stores the data needed to create an actor at runtime: actor name/definition, owner, position, velocity, and orientation.

### Functions

```text
Access  Return  Function                              Description
------  ------  ------------------------------------  -----------
public          SpawnInfo()                           Default constructor. Useful for manually building spawn requests.
public          ~SpawnInfo()                          Destructor. Currently empty. No owned resources.
public          SpawnInfo(XmlElement const& element)  Parses actor name, position, orientation, and velocity from XML. Used by map spawn definitions.
public  void    ResolveActorDefinition()              Converts `m_actorName` into an `ActorDefinition*` by name lookup. Must happen before spawning if definition was not already set.
```

---

## MapDefinition (`MapDefinition.hpp / MapDefinition.cpp`)

`MapDefinition` stores XML-authored map data: map image, optional height image, shader, sprite sheet, cell count, and spawn infos.

### Functions

```text
Access         Return                         Function                                           Description
-------------  -----------------------------  -------------------------------------------------  -----------
public                                        MapDefinition()                                    Default constructor. Used before XML construction.
public                                        MapDefinition(XmlElement const& element)           Constructs a map definition from XML. Parses images, shader/texture references, sprite sheet settings, and spawn data in the matching source.
public                                        ~MapDefinition()                                   Destructor. Should clean up owned resources if needed.
public         void                           ParseSpawnInfo(XmlElement const& element)          Parses spawn info child elements and stores them in `m_spawnInfos`. Feeds map actor/player spawning.
public         std::string                    GetName() const                                    Returns the map definition name. Used by lookup.
public         Shader*                        GetShader() const                                  Returns the shader used by map rendering. Passed to `Map`.
public         Image const&                   GetImage() const                                   Returns the base map image. Used to generate tiles.
public         IntVec2                        GetSpriteSheetCellCount() const                    Returns the sprite-sheet grid dimensions. Used for UV calculations.
public         Texture*                       GetSpriteSheetTexture() const                      Returns the sprite-sheet texture. Used by map rendering.
public         bool                           HasHeightImage() const                             Returns whether this map has a height map. Chooses legacy vs height-map geometry path.
public         Image const&                   GetHeightImage() const                             Returns the height image. Used for column heights.
public         std::vector<SpawnInfo> const&  GetSpawnInfos() const                              Returns all spawn infos parsed from XML. Used by `Map::CreateActors` and `Map::SpawnPlayer`.
public static  void                           InitializeMapDefinitions(char const* xmlFilePath)  Loads all map definitions from an XML file. Populates static definition list.
public static  MapDefinition*                 GetByName(std::string const& name)                 Finds a map definition by name. Used during game/map startup.
```

---

## Tile (`Tile.hpp / Tile.cpp`)

`Tile` represents one map grid cell and stores its tile definition plus height-map column data.

### Functions

```text
Access  Return  Function                                              Description
------  ------  ----------------------------------------------------  -----------
public          Tile()                                                Default constructor. Allows vector storage/default creation.
public          Tile(IntVec2 tileCoords, TileDefinition* definition)  Constructs a tile at coordinates with a tile definition. Used by `Map::CreateEachTile`.
public          ~Tile()                                               Destructor. No visible owned resources.
public  bool    IsSolid() const                                       Returns whether this tile’s definition says it is solid. Used by collision and geometry.
public  bool    HasBlockAtHeight(int z) const                         Returns whether a block exists at the given height in this tile column. Used by height-map visible-face logic.
```

---

## TileDefinition (`TileDefinition.hpp / TileDefinition.cpp`)

`TileDefinition` stores XML-authored tile data such as map pixel color, solidity, and sprite-sheet coordinates.

### Functions

```text
Access         Return  Function                                                Description
-------------  ------  ------------------------------------------------------  -----------
public                 TileDefinition()                                        Creates a tile definition; the XML constructor imports values from a `<TileDefinition>` element.
public                 TileDefinition(XmlElement const& element)               Creates a tile definition; the XML constructor imports values from a `<TileDefinition>` element.
public         void    ImportTileDefinitionFromXML(XmlElement const& element)  Parses tile definition XML values such as name, solidity, map pixel color, and floor/ceiling/wall sprite coordinates.
public static  void    InitializeTileDefinitions(char const* xmlFilePath)      Loads tile definitions from XML and stores them in the static tile definition map.
```

---

## EngineBuildPreferences (`EngineBuildPreferences.hpp`)

This file has no functions. It exists so this game project can control engine build options through preprocessor defines.

```text
Define                          Description
------------------------------  -----------
#define ENGINE_DEBUG_RENDER     Enables debug-render support in the engine build. Currently enabled.
//#define ENGINE_DISABLE_AUDIO  Would disable audio system code and FMOD linkage if uncommented. Currently commented out.
```

---

## How to use this README while debugging

1. Start with the class that owns the behavior you are debugging.
   - Input/camera/possession: `Player`
   - Tiles/heightmap/collision/raycast/spawning: `Map`
   - Shooting/projectiles/melee/HUD weapon animation: `Weapon`
   - XML weapon data: `WeaponDefinition`
   - Actor spawning/runtime state/combat: `Actor`

2. Find the high-level function first, then follow the helper calls.
   - Example: weapon firing starts at `Weapon::FireWeapon()`, then branches into `FireRays`, `FireProjectiles`, and `FireMelee`.
   - Example: map creation starts in `Map::Map()`, then calls `CreateTiles`, `CreateGeometry`, `CreateBuffers`, and `CreateActors`.

3. For access/static checks, trust the prefix in the row.
   - `public static` means the function is declared static in the header.
   - `public`, `private`, or `protected` without `static` means it is non-static.

---

# Project Data Reference: Structs, Enums, Variables, and Build Flags

> Formatting note: these blocks use the same aligned-column style as the function reference. `Access` is included where the declaration appears inside a class/struct. Static class variables/constants are labeled with `static`; normal instance variables are not.

---

## Global App Symbols (`App.hpp`)

### Globals

```text
Type                    Name          Description
----------------------  ------------  -----------
App*                    g_app         Global pointer to the active application object.
RandomNumberGenerator*  g_rng         Global random number generator used by game systems.
bool                    g_debugDraw   Global debug drawing toggle.
```

---

## Engine Build Flags (`EngineBuildPreferences.hpp`)

### Preprocessor Defines

```text
Name                   Status       Description
---------------------  -----------  -----------
ENGINE_DEBUG_RENDER    enabled      Enables debug-render support for this game build.
ENGINE_DISABLE_AUDIO   commented    Would disable audio system code and FMOD linkage if uncommented.
```

---

## ActorDefinition Data (`ActorDefinition.hpp`)

### Enums

```text
Enum        Value             Description
----------  ----------------  -----------
Faction     MARINE            Marine/player-aligned faction.
Faction     DEMON             Demon/enemy-aligned faction.
Faction     NEUTRAL           Neutral faction; ignored for enemy targeting.
Faction     NUM_FACTIONS      Count/sentinel value for faction enum entries.
ActorState  WALK              Walking/moving animation state.
ActorState  ATTACK            Attack/firing animation state.
ActorState  HURT              Hurt/damage animation state.
ActorState  DEATH             Death animation state.
ActorState  IDLE              Idle animation state.
ActorState  NUM_ACTOR_STATES  Count/sentinel value for actor animation states.
```

### Struct: `ActorAnimationDirection`

```text
Access  Type  Name            Description
------  ----  --------------  -----------
public  Vec3  m_facingVector  Direction vector this animation entry represents.
public  int   m_startFrame    First sprite-sheet frame for this facing direction.
public  int   m_endFrame      Last sprite-sheet frame for this facing direction.
```

### Struct: `ActorAnimationGroup`

```text
Access  Type                                  Name                 Description
------  ------------------------------------  -------------------  -----------
public  ActorState                            m_actorState         Actor state that this animation group is used for.
public  bool                                  m_canScaleBySpeed    Whether animation playback can scale based on actor speed.
public  float                                 m_secondsPerFrame    Time per animation frame.
public  SpriteAnimPlaybackType                m_playbackType       Playback mode, such as once or loop.
public  std::vector<ActorAnimationDirection>  m_directions         Direction-specific frame ranges for this animation group.
```

### Struct: `ActorSoundDefinition`

```text
Access  Type         Name         Description
------  -----------  -----------  -----------
public  std::string  m_soundName  Logical sound name, such as `Hurt` or `Death`.
public  std::string  m_soundPath  File path for the sound asset.
public  SoundID      m_soundID    Runtime-loaded sound handle; defaults to `MISSING_SOUND_ID`.
```

### Class Variables: `ActorDefinition`

```text
Access  Type                                  Name                     Description
------  ------------------------------------  -----------------------  -----------
public  std::string                           m_name                   Definition name used for lookup and spawning.
public  bool                                  m_isVisible              Whether actors using this definition should render.
public  int                                   m_health                 Starting health for spawned actors.
public  float                                 m_corpseLifetime         Time the corpse remains after death.
public  Faction                               m_faction                Team/faction used by AI and kill logic.
public  bool                                  m_canBePossessed         Whether a controller/player can possess this actor.
public  bool                                  m_canDieOnSpawn          Whether the actor should immediately enter death state when spawned.
public  float                                 m_physicsRadius          XY collision radius for the actor cylinder.
public  float                                 m_physicsHeight          Z height for the actor collision cylinder.
public  bool                                  m_canCollideWithWorld    Whether the actor collides with map geometry.
public  bool                                  m_canCollideWithActors   Whether the actor collides with other actors.
public  bool                                  m_canDieOnCollision      Whether this actor dies when it collides.
public  FloatRange                            m_damageOnCollision      Damage range dealt on collision.
public  float                                 m_impulseOnCollision     Impulse applied to another actor on collision.
public  bool                                  m_isPhysicsSimulated     Whether this actor uses physics integration.
public  bool                                  m_isFlying               Whether this actor can ignore ground-only vertical behavior.
public  float                                 m_walkSpeed              Normal movement speed.
public  float                                 m_runSpeed               Sprint/run movement speed.
public  float                                 m_drag                   Drag scalar used to slow actor movement.
public  float                                 m_turnSpeed              Maximum yaw turn rate.
public  float                                 m_eyeHeight              Camera/eye height above actor position.
public  float                                 m_cameraFOVDegrees       Camera FOV when this actor is possessed.
public  bool                                  m_isAIEnabled            Whether an AI controller should be created for this actor.
public  float                                 m_sightRadius            AI detection range.
public  float                                 m_sightAngle             AI detection cone angle.
public  std::vector<WeaponDefinition*>        m_weaponName             Weapon definition pointers; older/alternate storage.
public  std::vector<std::string>              m_weaponNames            Weapon definition names parsed from inventory.
public  Vec2                                  m_actorSize              Billboard/rendered sprite size.
public  Vec2                                  m_actorPivot             Sprite pivot point.
public  BillboardType                         m_billboardType          Billboard behavior for actor sprite rendering.
public  bool                                  m_canRenderLit           Whether actor rendering should use lighting.
public  bool                                  m_canRenderRounded       Whether actor sprite should use rounded rendering behavior.
public  Shader*                               m_actorShader            Shader used by actor rendering.
public  SpriteSheet*                          m_actorSpriteSheet       Sprite sheet used for actor animations.
public  IntVec2                               m_cellCount              Sprite-sheet cell dimensions.
public  std::vector<ActorAnimationGroup>      m_animationGroups        All animation groups for this actor definition.
public  std::vector<ActorSoundDefinition>     m_sounds                 Sound definitions loaded for this actor.
public  static std::vector<ActorDefinition*>  s_definitions            Global loaded actor definition registry.
```

---

## Actor Data (`Actor.hpp`)

### Class Variables: `Actor`

```text
Access  Type                  Name                              Description
------  --------------------  --------------------------------  -----------
public  ActorHandle           m_handle                          Unique/stale-safe handle assigned by `Map::SpawnActor`.
public  ActorDefinition*      m_actorDefinition                 Data definition used by this actor.
public  Map*                  m_map                             Map that owns/spawned this actor.
public  Controller*           m_controller                      Current controller possessing this actor, if any.
public  AI*                   m_aiController                    Default AI controller, kept so AI can be restored after unpossession.
public  float                 m_corpseTimer                     Time spent in corpse/dead state.
public  float                 m_fireCooldownTimer               Actor-level fire cooldown timer.
public  float                 m_animationTime                   Current animation time accumulator.
public  float                 m_jumpCooldownSeconds             Remaining time before actor can jump again.
public  int                   m_health                          Current runtime health.
public  Vec3                  m_position                        Runtime world position.
public  EulerAngles           m_orientation                     Runtime orientation.
public  Vec3                  m_velocity                        Runtime velocity.
public  Vec3                  m_previousVelocity                Previous frame velocity.
public  Vec3                  m_acceleration                    Per-frame accumulated acceleration.
public  std::vector<Vertex>   m_vertex                          Debug/visible actor vertex storage.
public  std::vector<Weapon*>  m_weapons                         Owned weapon instances.
public  Weapon*               m_activeWeapon                    Currently equipped weapon.
public  Actor*                m_owner                           Actor that spawned/fired this actor; mainly for projectiles.
public  ActorState            m_currentState                    Current animation/combat state.
public  float                 m_stateTimer                      Timer for the current actor state.
public  bool                  m_isAlive                         Whether the actor is alive.
public  bool                  m_isDestroyed                     Whether this actor should be deleted by the map.
public  Rgba8                 m_debugActorColor                 Debug-render color.
public  bool                  m_isStatic                        Whether collision treats this actor as fixed/static.
public  float                 m_verticalVelocity                Separate vertical velocity used by jump/gravity logic.
public  bool                  m_isOnGround                      Whether the actor is currently grounded.
public  bool                  m_wantsToJump                     Queued jump input/request flag.
public  float                 m_soundFXVolume                   SFX volume used by this actor and its weapons.
public  float                 m_lifetimeTimer                   Countdown for finite-lifetime actors.
public  static constexpr float  JUMP_INITIAL_VELOCITY_PER_TICK  Initial upward jump velocity.
public  static constexpr float  GRAVITY_PER_TICK                 Gravity acceleration per tick/frame unit.
public  static constexpr float  VERTICAL_DRAG                    Vertical drag applied to jump/fall velocity.
public  static constexpr float  VERTICAL_STOP_EPSILON            Small velocity threshold for stopping vertical motion.
public  static constexpr float  JUMP_COOLDOWN_SECONDS            Minimum delay between jumps.
```

---

## ActorHandle Data (`ActorHandle.hpp`)

### Struct: `ActorHandle`

```text
Access   Type                  Name              Description
-------  --------------------  ----------------  -----------
public   static ActorHandle    INVALID           Sentinel invalid handle value.
public   static unsigned int   MAX_ACTOR_UID     Maximum valid actor UID packed into the handle.
public   static unsigned int   MAX_ACTOR_INDEX   Maximum valid actor array index packed into the handle.
private  unsigned int          m_data            Packed UID/index data used for handle comparison and lookup.
```

---

## Controller Data (`Controller.hpp`)

### Enums

```text
Enum            Value            Description
--------------  ---------------  -----------
ControllerType  PLAYER           Human/player controller type.
ControllerType  COMPUTER         AI/computer controller type.
ControllerType  CONTROLLER_TYPE  Count/sentinel value for controller types.
```

### Class Variables: `Controller`

```text
Access  Type         Name           Description
------  -----------  -------------  -----------
public  ActorHandle  m_actorHandle  Handle for the currently possessed actor.
public  Map*         m_map          Map used to resolve `m_actorHandle` back into an `Actor*`.
```

---

## AI Data (`AI.hpp`)

### Class Variables: `AI`

```text
Access   Type         Name                     Description
-------  -----------  -----------------------  -----------
public   ActorHandle  m_targetActorHandle      Handle for the AI's current target actor.
private  float        m_movementCooldownTimer  Cooldown timer used by AI movement/step behavior.
```

---

## Player Data (`Player.hpp`)

### Enums

```text
Enum        Value               Description
----------  ------------------  -----------
PlayerMode  PLAYER_MODE_ACTOR   Player input controls a possessed actor.
PlayerMode  PLAYER_MODE_CAMERA  Player input controls the free-fly debug camera.
```

### Class Variables: `Player`

```text
Access   Type                  Name                       Description
-------  --------------------  -------------------------  -----------
public   PlayerMode            m_playerMode               Whether the player controls an actor or debug camera.
public   Vec3                  m_cameraPosition           Free-fly/world camera position.
public   EulerAngles           m_cameraOrientation        Free-fly/world camera orientation.
public   float                 m_fovDegrees               Current camera FOV value.
public   bool                  m_canOverrideFOV           Whether manual FOV override is active.
public   int                   m_playerIndex              Player slot/index.
public   int                   m_controllerIndex          Controller index; `-1` is keyboard/mouse in your code.
public   float                 m_damageTintPulseTimer     Remaining red damage pulse time.
public   float                 m_damageTintPulseDuration  Total damage pulse duration.
public   int                   m_lastKnownHealth          Last observed actor health for detecting damage.
public   Actor*                m_lastObservedActor        Actor currently being observed for damage pulse tracking.
public   int                   m_numKills                 Kills credited to this player.
public   int                   m_numDeaths                Deaths credited to this player.
public   AABB2                 m_viewport                 Normalized viewport rectangle for split screen.
private  Camera                m_camera                   World/perspective camera.
private  Camera                m_screenCamera             Orthographic UI/screen camera.
private  Game*                 m_game                     Owning game pointer.
```

---

## Game Data (`Game.hpp`)

### Enums

```text
Enum        Value        Description
----------  -----------  -----------
GameStates  ATTRACT      Main menu/attract state.
GameStates  LOBBY        Player join/lobby state.
GameStates  GAME         Active gameplay state.
GameStates  LEADERBOARD  Post-objective leaderboard state.
GameStates  NUM_STATES   Count/sentinel value for game states.
```

### Struct: `LightConstantsObject`

```text
Access  Type   Name                Description
------  -----  ------------------  -----------
public  Vec3   m_sunDirection      Directional light direction.
public  float  m_sunIntensity      Strength of sun/directional light.
public  float  m_ambientIntensity  Ambient light strength.
```

### Struct: `RotatedUVs`

```text
Access  Type  Name           Description
------  ----  -------------  -----------
public  Vec2  m_bottomLeft   UV coordinate for bottom-left vertex.
public  Vec2  m_bottomRight  UV coordinate for bottom-right vertex.
public  Vec2  m_topRight     UV coordinate for top-right vertex.
public  Vec2  m_topLeft      UV coordinate for top-left vertex.
```

### Struct: `TopScoreEntry`

```text
Access  Type   Name           Description
------  -----  -------------  -----------
public  float  m_timeSeconds  Objective completion time.
public  int    m_kills        Total kills for the score entry.
public  int    m_deaths       Total deaths for the score entry.
```

### Class Variables: `Game`

```text
Access     Type                         Name                               Description
---------  ---------------------------  ---------------------------------  -----------
public     Game*                        m_game                             Self/global-style game pointer field.
public     GameStates                   m_gameState                        Current state-machine state.
public     Camera*                      m_playerViewCamera                 Main world/player view camera pointer.
public     Camera*                      m_screenCamera                     Main screen/UI camera pointer.
public     bool                         m_tempPauseInput                   Temporary pause input flag.
public     Clock                        m_gameClock                        Game clock used for gameplay timing.
public     float                        m_gameTimer                        General game timer.
public     Map*                         m_currentMap                       Active map pointer.
public     std::vector<Player*>         m_players                          Joined/active player controllers.
public     Actor*                       m_projectileActor                  Projectile actor pointer/tracking helper.
public     SoundPlaybackID              m_musicPlayer                      Current music playback handle.
public     SoundID                      m_ingameBGM                         In-game music sound ID.
public     SoundID                      m_lobbyBGM                          Lobby music sound ID.
public     SoundID                      m_secretBGM                         Secret/easter-egg music sound ID.
public     SoundID                      m_buttonClickSFX                    Button/click SFX sound ID.
public     float                        m_ingameBGMVolume                  Configured in-game BGM volume.
public     float                        m_windowAspect                     Window aspect ratio from config.
public     bool                         m_ignoreLobbyStartInputThisFrame    Prevents accidental same-frame lobby start.
public     bool                         m_isSFXVolumeModified              Whether SFX volume was changed at runtime.
public     bool                         m_isBGMVolumeModified              Whether BGM volume was changed at runtime.
public     float                        m_adjustedSFXVolume                Runtime-adjusted SFX volume.
public     float                        m_adjustedBGMVolume                Runtime-adjusted BGM volume.
public     Texture*                     m_skyboxTexture                    Skybox texture atlas.
public     Texture*                     m_menuTexture                      Main menu background texture.
public     Texture*                     m_victoryTexture                   Victory/leaderboard background texture.
public     std::vector<std::string>     m_deathMessages                    Pool of possible player death messages.
public     std::string                  m_randomDeathMessage               Currently selected death message.
public     int                          m_numDemons                        Remaining demon count.
public     bool                         m_objectiveComplete                Whether the objective has been completed.
public     bool                         m_scoreSavedThisRun                Prevents saving the same score more than once.
public     float                        m_objectiveCompleteTimer           Timer after objective completion.
public     float                        m_objectiveDelayBeforeLeaderboard  Delay before showing leaderboard.
public     float                        m_objectiveStartTimeSeconds        Game-clock time when objective/run started.
public     float                        m_finalObjectiveTimeSeconds        Final completion time stored for scoring.
public     std::vector<TopScoreEntry>    m_topScores                        Loaded/sorted leaderboard entries.
public     TopScoreEntry                m_latestRunScoreEntry              Score entry for the current/latest completed run.
public     bool                         m_hasLatestRunScoreEntry           Whether latest-run score data exists.
public     int                          m_latestRunLeaderboardIndex        Index of latest run in sorted leaderboard; `-1` when not in list.
public     mutable Player const*        m_renderingPlayer                  Player currently being rendered; useful for per-view rendering context.
protected  std::vector<Vertex>          m_gridVerts                        Debug/grid vertex storage.
protected  BitmapFont*                  m_bitmapFont                       Font used by UI/debug text rendering.
protected  LightConstantsObject         m_lightConstantObject              Current light constants for rendering.
```

---

## Map Data (`Map.hpp`)

### Struct: `GridRaycastStepInfo`

```text
Access  Type   Name        Description
------  -----  ----------  -----------
public  int    m_tileX     Current grid tile X coordinate.
public  int    m_tileY     Current grid tile Y coordinate.
public  int    m_stepX     X step direction for DDA ray traversal.
public  int    m_stepY     Y step direction for DDA ray traversal.
public  float  m_tMaxX     Ray distance/time to next X boundary crossing.
public  float  m_tMaxY     Ray distance/time to next Y boundary crossing.
public  float  m_tDeltaX   Distance/time between X boundary crossings.
public  float  m_tDeltaY   Distance/time between Y boundary crossings.
```

### Struct: `TileImpactCandidate`

```text
Access  Type   Name             Description
------  -----  ---------------  -----------
public  bool   m_didImpact      Whether this candidate contains a valid impact.
public  float  m_impactDist     Distance along ray to the impact.
public  Vec3   m_impactPos      World-space impact position.
public  Vec3   m_impactNormal   Surface normal at the impact.
```

### Class Variables: `Map`

```text
Access     Type                         Name              Description
---------  ---------------------------  ----------------  -----------
public     Game*                        m_game            Owning game pointer.
public     std::vector<Actor*>          m_actors          Actor storage; may contain null reusable slots.
protected  MapDefinition*               m_mapDefinition   Definition used to build this map.
protected  std::vector<Tile>            m_tiles           Tile grid stored as a flat array.
protected  IntVec2                      m_dimensions      Map width/height in tiles.
protected  std::vector<VertexPCUTBN>    m_vertexes        CPU-side map vertices with TBN data.
protected  std::vector<unsigned int>    m_indexes         CPU-side index list for map geometry.
protected  const Texture*               m_texture         Map sprite-sheet texture.
protected  Shader*                      m_shader          Map shader.
protected  VertexBuffer*                m_vertexBuffer    GPU vertex buffer for map geometry.
protected  IndexBuffer*                 m_indexBuffer     GPU index buffer for map geometry.
protected  unsigned int                 m_nextActorUID    UID assigned to the next spawned actor.
```

---

## MapDefinition Data (`MapDefinition.hpp`)

### Class Variables: `MapDefinition`

```text
Access     Type                                Name                  Description
---------  ----------------------------------  --------------------  -----------
protected  std::string                         m_name                Map definition name.
protected  Image                               m_image               Base map image used to create tiles.
protected  Shader*                             m_shader              Shader used to render this map.
protected  Texture*                            m_spriteSheetTexture  Sprite-sheet texture used by map tiles.
protected  IntVec2                             m_spriteSheetCellCount Sprite-sheet cell dimensions.
protected  std::vector<SpawnInfo>              m_spawnInfos          Spawn definitions parsed from XML.
protected  Image                               m_heightImage         Optional height-map image.
protected  bool                                m_hasHeightImage      Whether a height-map image was loaded.
protected  static std::vector<MapDefinition*>  s_definitions         Global loaded map definition registry.
```

---

## TileDefinition Data (`TileDefinition.hpp`)

### Class Variables: `TileDefinition`

```text
Access  Type                                          Name               Description
------  --------------------------------------------  -----------------  -----------
public  static std::map<std::string, TileDefinition*> s_tileDefinitions  Global loaded tile definition registry by name.
public  std::string                                   m_name             Tile definition name.
public  bool                                          m_isSolid          Whether this tile blocks movement/raycasting.
public  Rgba8                                         m_color            Map-image pixel color used to identify this tile.
public  IntVec2                                       m_floorCoords      Sprite-sheet cell coordinates for floor texture.
public  IntVec2                                       m_ceilingCoords    Sprite-sheet cell coordinates for ceiling texture.
public  IntVec2                                       m_wallCoords       Sprite-sheet cell coordinates for wall texture.
```

---

## Tile Data (`Tile.hpp`)

### Class Variables: `Tile`

```text
Access  Type             Name              Description
------  ---------------  ----------------  -----------
public  IntVec2          m_tileCoords      Grid coordinates of this tile.
public  TileDefinition*  m_tileDefinition  Definition describing this tile's visuals/collision.
public  int              m_columnHeight    Height-map column height; `0` means walkable floor.
public  bool             m_hasCeiling      Whether legacy flat-map tile has a ceiling face.
```

---

## WeaponDefinition Data (`WeaponDefinition.hpp`)

### Enums

```text
Enum                   Value                        Description
---------------------  ---------------------------  -----------
WeaponAnimationStates  WEAPON_IDLE                  Idle HUD weapon animation state.
WeaponAnimationStates  WEAPON_ATTACK                Attack/firing HUD weapon animation state.
WeaponAnimationStates  NUM_WEAPON_ANIMATION_STATES  Count/sentinel value for weapon animation states.
```

### Struct: `WeaponAnimationData`

```text
Access  Type                   Name                   Description
------  ---------------------  ---------------------  -----------
public  std::string            m_name                 Animation name from XML.
public  WeaponAnimationStates  m_state                Weapon state this animation belongs to.
public  Shader*                m_shader               Optional shader for this animation.
public  Texture*               m_texture              Texture used by this animation.
public  SpriteSheet*           m_spriteSheet          Sprite sheet created from the animation texture.
public  IntVec2                m_cellCount            Sprite-sheet cell count.
public  float                  m_secondsPerFrame      Animation playback speed.
public  int                    m_startFrame           First frame index.
public  int                    m_endFrame             Last frame index.
public  SpriteAnimDefinition*  m_animationDefinition  Runtime animation definition object.
```

### Class Variables: `WeaponDefinition`

```text
Access  Type                                    Name                    Description
------  --------------------------------------  ----------------------  -----------
public  std::string                             m_weaponName            Weapon definition name.
public  float                                   m_refireRate            Seconds between weapon shots/uses.
public  int                                     m_rayCount              Number of rays fired per attack.
public  float                                   m_rayCone               Spread cone for ray attacks.
public  float                                   m_rayRange              Ray attack range.
public  FloatRange                              m_rayDamage             Damage range for ray attacks.
public  float                                   m_rayImpulse            Impulse applied by ray attacks.
public  int                                     m_projectileCount       Number of projectiles spawned per attack.
public  float                                   m_projectileCone        Spread cone for projectile attacks.
public  float                                   m_projectileSpeed       Projectile launch speed.
public  std::string                             m_projectileActorName   Actor definition name for projectile spawn.
public  ActorDefinition*                        m_projectileActor       Resolved projectile actor definition pointer.
public  int                                     m_meleeCount            Number of melee checks per attack.
public  float                                   m_meleeRange            Melee attack range.
public  float                                   m_meleeArc              Melee attack arc in degrees.
public  FloatRange                              m_meleeDamage           Damage range for melee attacks.
public  float                                   m_meleeImpulse          Impulse applied by melee attacks.
public  Shader*                                 m_hudShader             HUD shader for weapon rendering.
public  Texture*                                m_baseTexture           Base HUD texture.
public  Texture*                                m_reticleTexture        Reticle/crosshair texture.
public  Vec2                                    m_reticleSize           Reticle display size.
public  Vec2                                    m_spriteSize            Weapon sprite display size.
public  Vec2                                    m_spritePivot           Weapon sprite pivot point.
public  std::vector<WeaponAnimationData>        m_animations            HUD weapon animation entries.
public  SoundID                                 m_fireSound             Fire sound ID.
public  static std::vector<WeaponDefinition*>   s_definitions           Global loaded weapon definition registry.
```

---

## Weapon Data (`Weapon.hpp`)

### Class Variables: `Weapon`

```text
Access  Type                   Name                Description
------  ---------------------  ------------------  -----------
public  WeaponDefinition*      m_weaponDefinition  Definition that drives this weapon's behavior.
public  Actor*                 m_owner             Actor that owns/fires this weapon.
public  float                  m_fireCooldown      Game time when the weapon can fire again.
public  WeaponAnimationStates  m_currentState      Current weapon animation state.
public  float                  m_animationTime     Current weapon animation time accumulator.
public  float                  m_soundFXVolume     SFX volume used when playing weapon sounds.
```

---

## SpawnInfo Data (`SpawnInfo.hpp`)

### Class Variables: `SpawnInfo`

```text
Access  Type              Name           Description
------  ----------------  -------------  -----------
public  ActorDefinition*  m_definition   Resolved actor definition pointer.
public  Actor*            m_owner        Actor that owns/spawned this actor; mainly for projectiles.
public  std::string       m_actorName    Actor definition name to resolve/spawn.
public  Vec3              m_position     Initial world position.
public  Vec3              m_velocity     Initial velocity, often used by projectiles.
public  EulerAngles       m_orientation  Initial orientation.
```

---

## App Data (`App.hpp`)

### Class Variables: `App`

```text
Access  Type     Name             Description
------  -------  ---------------  -----------
public  Game*    m_game           Owned game pointer.
public  Camera*  m_worldCamera    App-level world camera pointer.
public  float    m_timeLastFrame  Last frame timestamp used for delta-time calculation.
public  float    m_timer          General app timer.
public  bool     m_isQuitting     Whether the application should quit.
```
