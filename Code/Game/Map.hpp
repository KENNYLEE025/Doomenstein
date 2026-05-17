#pragma once

#include "Game/Actor.hpp"
#include "Game/ActorHandle.hpp"
#include "Game/MapDefinition.hpp"
#include "Game/Tile.hpp"
#include "Game/SpawnInfo.hpp"

#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/RaycastUtils.hpp"
#include "Engine/Renderer/IndexBuffer.hpp"
#include "Engine/Renderer/Shader.hpp"
#include "Engine/Renderer/Texture.hpp"
#include "Engine/Renderer/VertexBuffer.hpp"

#include <vector>

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
class Game;
class MapDefinition;
class Player;

struct VertexPCUTBN;

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
struct GridRaycastStepInfo
{
	int m_tileX = 0;
	int m_tileY = 0;
	int m_stepX = 0;
	int m_stepY = 0;
	float m_tMaxX = FLT_MAX;
	float m_tMaxY = FLT_MAX;
	float m_tDeltaX = FLT_MAX;
	float m_tDeltaY = FLT_MAX;
};

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
struct TileImpactCandidate
{
	bool m_didImpact = false;
	float m_impactDist = 0.f;
	Vec3 m_impactPos = Vec3::ZERO;
	Vec3 m_impactNormal = Vec3::ZERO;
};

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
class Map
{
public:
	Map() = delete;
	Map(Game* owner, MapDefinition* mapDefinition);
	~Map();

	// --------------------------------------------------------------------------------------------------------------
	// Map Creation Geometry Functions
	void			CreateTiles();
	void			CreateEachTile(Image const& mapImage, int x, int y);
	void			CreateGeometry();
	void			CreateGeometry_Legacy();
	void			CreateGeometry_HeightMap();
	void			AddNorthWall(AABB3 const& bounds, AABB2 const& UVs);
	void			AddSouthWall(AABB3 const& bounds, AABB2 const& UVs);
	void			AddEastWall(AABB3 const& bounds, AABB2 const& UVs);
	void			AddWestWall(AABB3 const& bounds, AABB2 const& UVs);
	void			AddGeometryForWalkableFloor(int x, int y, TileDefinition* tileDef);
	void			AddGeometryForBlockColumn(int x, int y, int columnHeight, TileDefinition* tileDef);
	void			AddVisibleFacesForBlock(int x, int y, int z, AABB3 const& bounds, AABB2 const& wallUVs, AABB2 const& topUVs);
	void			AddGeometryForWall(const AABB3& bounds, const AABB2& UVs);
	void			AddGeometryForFloor(const AABB3& bounds, const AABB2& UVs);
	void			AddGeometryForCeiling(const AABB3& bounds, const AABB2& UVs);
	void			AddGeometryForTopFace(const AABB3& bounds, const AABB2& UVs);
	void			AddGeometryForBottomFace(AABB3 const& bounds, AABB2 const& UVs);

	// --------------------------------------------------------------------------------------------------------------
	// Height Map Creation Functions
	Rgba8			GetHeightColorFromHeightMap(int x, int y) const;
	int				ConvertHeightTexelToColumnHeight(Rgba8 const& color) const;
	int				GetColumnHeightAtTile(int x, int y) const;
	float			GetWalkableFloorHeightAtPosition(Vec3 const& position) const;
	
	// --------------------------------------------------------------------------------------------------------------
	// Tile Helper Functions
	IntVec2			GetTileCoordsFromIndex(int index) const;
	int				GetIndexFromTileCoords(IntVec2 tileCoords) const;
	bool			IsBlockSolid(int x, int y, int z) const;
	Tile const*		GetTile(int x, int y) const;
	AABB3			GetTileBounds(int x, int y) const;
	float			GetWallTopHeightForTile(int x, int y) const;
	float			GetFloorHeightForTile(int x, int y) const;
	bool			IsSolidTile(int x, int y) const;

	// --------------------------------------------------------------------------------------------------------------
	// Actors Creation Functions
	void			CreateActors();	// Legacy
	Actor*			SpawnActor(const SpawnInfo& spawnInfo);				// Spawn a specified actor according to the provided spawn info. Should find or add a slot in our actor list, increment our next uid, generate a handle, and construct and return the actor.
	Actor*			SpawnPlayer(Player& player);						// Spawn a marine actor at a random spawn point and possess it with the player.
	Actor*			GetActorByHandle(const ActorHandle handle) const;	// Dereference an actor handle and return an actor pointer. Get the index from the actor handle. If that slot in our list of actors is null, return null. If that slot in our list of actors contains an actor, check if that actor’s handle matches the input actor handle. If they do not match, return null. Otherwise, return the actor pointer at that index.

	// --------------------------------------------------------------------------------------------------------------
	// Actors Deletion Functions
	void			DeleteDestroyedActors();								// Delete any actors marked as destroyed.
	
	// --------------------------------------------------------------------------------------------------------------
	// Actors Helper Functions
	Actor*			GetClosestVisibleEnemy(Actor const& requestingActor) const;						// Search the actor list to find actors meeting the provided criteria.

	// --------------------------------------------------------------------------------------------------------------
	// Buffer Creation Functions
	void			CreateBuffers();

	// --------------------------------------------------------------------------------------------------------------
	// Bounds Check and Tiles Functions
	bool			IsPositionInBounds(const Vec3& position) const;
	bool			AreCoordsInBounds(int x, int y) const;

	// --------------------------------------------------------------------------------------------------------------
	// General Updates
	void			Update(float deltaSeconds);
	void			RespawnPlayerIfDead();
	
	// --------------------------------------------------------------------------------------------------------------
	// Collision Updates
	void			CollideActors();
	void			CollideActors(Actor* actorA, Actor* actorB);
	void			CollideActorsWithMap();
	void			CollideActorsWithMap(Actor* actor);
	void			CollideActorWithFloorAndCeiling(Actor* actor) const;
	float			GetFloorHeightForActor(Actor const& actor) const;
	float			GetCeilingHeightForActor(Actor const& actor) const;

	// --------------------------------------------------------------------------------------------------------------
	// Render Functions
	void			Render() const;
	void			RenderPlayerUI() const;

	// --------------------------------------------------------------------------------------------------------------
	// Raycast Functions
	RaycastResult3D	RaycastVsActors(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, Actor const* actorToIgnore) const;
	RaycastResult3D RaycastVsSingleActor(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, Actor const* actor, Actor const* actorToIgnore = nullptr) const;
	RaycastResult3D RaycastVsActorCaps(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, Vec2 const& actorCenterXY, float actorRadius, float actorMinZ, float actorMaxZ) const;
	RaycastResult3D RaycastVsWorldGrid(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength) const;
	RaycastResult3D RaycastVsFloorAndCeiling(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength) const;
	RaycastResult3D RaycastAll(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, Actor const* actorToIgnore) const;
	
	// --------------------------------------------------------------------------------------------------------------
	// Raycast Helper Functions
	void			DebugRenderRaycastResult(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, RaycastResult3D const& result);
	bool			IsInitializeGridRaycastStepInfoSuccessful(Vec3 const& rayStart, Vec3 const& rayForwardNormal, GridRaycastStepInfo& stepInfo) const;
	RaycastResult3D GetGridRaycastStartHitIfInsideSolid(Vec3 const& rayStart, Vec3 const& rayForwardNormal, GridRaycastStepInfo& stepInfo) const;
	RaycastResult3D GetValidWallHitResult(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float hitT, float rayLength, int tileX, int tileY, Vec3 const& hitNormal) const;
	RaycastResult3D SingleStepInXGrid(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, GridRaycastStepInfo& stepInfo) const;
	RaycastResult3D SingleStepInYGrid(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, GridRaycastStepInfo& stepInfo) const;
	RaycastResult3D RaycastVsCornerTile(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, GridRaycastStepInfo& stepInfo) const;
	bool			CanContinueWorldGridRaycast(GridRaycastStepInfo const& stepInfo, float rayLength) const;
	RaycastResult3D PerformNextWorldGridRaycastStep(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, float epsilon, GridRaycastStepInfo& stepInfo) const;

public:
	Game* m_game = nullptr;
	std::vector<Actor*>			m_actors;					// List of all actors in the game. May contain empty slots.

protected:
	MapDefinition*				m_mapDefinition = nullptr;
	std::vector<Tile>			m_tiles;
	
	IntVec2						m_dimensions;
	std::vector<VertexPCUTBN>	m_vertexes;
	std::vector<unsigned int>	m_indexes;
	const Texture*				m_texture = nullptr;
	Shader*						m_shader = nullptr;
	VertexBuffer*				m_vertexBuffer = nullptr;
	IndexBuffer*				m_indexBuffer = nullptr;

	unsigned int				m_nextActorUID = 0;			// Current uid value to use for the next actor spawned.

private:
	AABB2	GetUVsForSpriteCoords(IntVec2 const& spriteCoords) const;
	unsigned int FindAvailableActorSlot() const;
	void	AddQuadToBuffers(Vec3 const& p0, Vec3 const& p1, Vec3 const& p2, Vec3 const& p3, AABB2 const& UVs);


};