#include "Game/Map.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/RaycastUtils.hpp"
#include "Engine/Renderer/DebugRenderer.hpp"
#include "Game/ActorDefinition.hpp"
#include "Game/Player.hpp"

#include <vector>
#include <Engine/Core/EngineCommon.hpp>

//--------------------------------------------------------------------------------------------------------------
Map::Map(Game* owner, MapDefinition* mapDefinition)
	: m_game(owner)
	, m_mapDefinition(mapDefinition)
{
	if (!m_mapDefinition)
	{
		ERROR_AND_DIE("MapDefinition was null");
	}

	m_dimensions = m_mapDefinition->GetImage().GetDimensions();
	m_shader = m_mapDefinition->GetShader();
	m_texture = m_mapDefinition->GetSpriteSheetTexture();

	CreateTiles();
	CreateGeometry();
	CreateBuffers();
	CreateActors();
}

//--------------------------------------------------------------------------------------------------------------
Map::~Map()
{
	for (Actor* actor : m_actors)
	{
		delete actor;
		actor = nullptr;
	}
	m_actors.clear();

	delete m_vertexBuffer;
	m_vertexBuffer = nullptr;

	delete m_indexBuffer;
	m_indexBuffer = nullptr;
}

//--------------------------------------------------------------------------------------------------------------
void Map::CreateTiles()
{
	m_tiles.clear();
	m_tiles.reserve(m_dimensions.x * m_dimensions.y);

	Image const& mapImage = m_mapDefinition->GetImage();

	for (int y = 0; y < m_dimensions.y; y++)
	{
		for (int x = 0; x < m_dimensions.x; x++)
		{
			CreateEachTile(mapImage, x, y);
		}
	}
}

//--------------------------------------------------------------------------------------------------------------
void Map::Update(float deltaSeconds)
{
 	for (Actor* actor : m_actors)
	{
		if (actor)
		{
			actor->Update(deltaSeconds);
		}
	}

	CollideActors();
	CollideActorsWithMap();
	DeleteDestroyedActors();
	RespawnPlayerIfDead();
}

//--------------------------------------------------------------------------------------------------------------
void Map::RespawnPlayerIfDead()
{
	if (m_game != nullptr)
	{
		for (Player* player : m_game->m_players)
		{
			if (player == nullptr)
			{
				continue;
			}

			if (player->GetActor() == nullptr)
			{
				SpawnPlayer(*player);
				player->SetPlayerMode(PLAYER_MODE_ACTOR);
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------------------
void Map::CreateEachTile(Image const& mapImage, int x, int y)
{
	int flippedY = (m_dimensions.y - 1) - y;
	IntVec2 imageCoords(x, flippedY);
	Rgba8 pixelColor = mapImage.GetTexelColor(imageCoords);

	TileDefinition* matchingDefinition = nullptr;
	for (std::pair<const std::string, TileDefinition*> const& pair : TileDefinition::s_tileDefinitions)
	{
		TileDefinition* definition = pair.second;
		if (definition != nullptr && definition->m_color == pixelColor)
		{
			matchingDefinition = definition;
			break;
		}
	}

	if (!matchingDefinition)
	{
		ERROR_AND_DIE(Stringf("No TileDefinition matches map pixel color\nRgba8 value: Rgba8::(%i, %i, %i)\nTile: (%i, %i)\nUse Paint to find coords", (int)pixelColor.r, (int)pixelColor.g, (int)pixelColor.b, x, 99 - y));
	}


	Tile newTile(IntVec2(x, y), matchingDefinition);

	if (m_mapDefinition->HasHeightImage())
	{
		Rgba8 heightColor = GetHeightColorFromHeightMap(x, y);
		newTile.m_columnHeight = ConvertHeightTexelToColumnHeight(heightColor);
		newTile.m_hasCeiling = false;
	}
	else
	{
		newTile.m_columnHeight = 0;
		newTile.m_hasCeiling = true;
	}

	m_tiles.push_back(newTile);
}

//--------------------------------------------------------------------------------------------------------------
void Map::CreateGeometry()
{
	m_vertexes.clear();
	m_indexes.clear();
	if (m_mapDefinition->HasHeightImage())
	{
		CreateGeometry_HeightMap();
	}
	else
	{
		CreateGeometry_Legacy();
	}
}

//--------------------------------------------------------------------------------------------------------------
void Map::CreateGeometry_Legacy()
{
	for (int y = 0; y < m_dimensions.y; y++)
	{
		for (int x = 0; x < m_dimensions.x; x++)
		{
			Tile const* tile = GetTile(x, y);
			GUARANTEE_OR_DIE(tile != nullptr, "Invalid tile in CreateLegacyGeometry");

			TileDefinition* tileDef = tile->m_tileDefinition;
			GUARANTEE_OR_DIE(tileDef != nullptr, "TileDefinition is null in CreateLegacyGeometry");

			AABB3 tileBounds = GetTileBounds(x, y);

			if (tileDef->m_isSolid)
			{
				AABB2 wallUVs = GetUVsForSpriteCoords(tileDef->m_wallCoords);
				AddGeometryForWall(tileBounds, wallUVs);
			}
			else
			{
				AABB2 floorUVs = GetUVsForSpriteCoords(tileDef->m_floorCoords);
				AABB2 ceilingUVs = GetUVsForSpriteCoords(tileDef->m_ceilingCoords);

				AddGeometryForFloor(tileBounds, floorUVs);

				if (tile->m_hasCeiling)
				{
					AddGeometryForCeiling(tileBounds, ceilingUVs);
				}
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------------------
void Map::CreateGeometry_HeightMap()
{
	for (int y = 0; y < m_dimensions.y; y++)
	{
		for (int x = 0; x < m_dimensions.x; x++)
		{
			Tile const* tile = GetTile(x, y);
			GUARANTEE_OR_DIE(tile != nullptr, "Invalid tile in CreateHeightColumnGeometry");

			TileDefinition* tileDef = tile->m_tileDefinition;
			GUARANTEE_OR_DIE(tileDef != nullptr, "TileDefinition is null in CreateHeightColumnGeometry");

			if (tile->m_columnHeight > 0)
			{
				AddGeometryForBlockColumn(x, y, tile->m_columnHeight, tileDef);
			}
			else
			{
				AddGeometryForWalkableFloor(x, y, tileDef);
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddGeometryForWalkableFloor(int x, int y, TileDefinition* tileDef)
{
	AABB2 floorUVs = GetUVsForSpriteCoords(tileDef->m_floorCoords);
	AABB3 floorBounds(Vec3((float)x, (float)y, 0.f), Vec3((float)x + 1.f, (float)y + 1.f, 1.f));

	AddGeometryForFloor(floorBounds, floorUVs);
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddGeometryForBlockColumn(int x, int y, int columnHeight, TileDefinition* tileDef)
{
	AABB2 wallUVs = GetUVsForSpriteCoords(tileDef->m_wallCoords);
	AABB2 topUVs = GetUVsForSpriteCoords(tileDef->m_floorCoords);

	for (int z = 0; z < columnHeight; z++)
	{
		AABB3 blockBounds(
			Vec3((float)x, (float)y, (float)z),
			Vec3((float)x + 1.f, (float)y + 1.f, (float)z + 1.f)
		);

		AddVisibleFacesForBlock(x, y, z, blockBounds, wallUVs, topUVs);
	}
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddVisibleFacesForBlock(int x, int y, int z, AABB3 const& bounds, AABB2 const& wallUVs, AABB2 const& topUVs)
{
	// Top face
	if (!IsBlockSolid(x, y, z + 1))
	{
		AddGeometryForTopFace(bounds, topUVs);
	}

	// Bottom face
	if (!IsBlockSolid(x, y, z - 1))
	{
		AddGeometryForBottomFace(bounds, topUVs);
	}

	// Side faces
	if (!IsBlockSolid(x, y + 1, z))
	{
		AddNorthWall(bounds, wallUVs);
	}

	if (!IsBlockSolid(x, y - 1, z))
	{
		AddSouthWall(bounds, wallUVs);
	}

	if (!IsBlockSolid(x + 1, y, z))
	{
		AddEastWall(bounds, wallUVs);
	}

	if (!IsBlockSolid(x - 1, y, z))
	{
		AddWestWall(bounds, wallUVs);
	}
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddGeometryForWall(const AABB3& bounds, const AABB2& UVs)
{
	AddNorthWall(bounds, UVs);
	AddSouthWall(bounds, UVs);
	AddEastWall(bounds, UVs);
	AddWestWall(bounds, UVs);
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddGeometryForFloor(const AABB3& bounds, const AABB2& UVs)
{
	Vec3 p0(bounds.m_mins.x, bounds.m_mins.y, bounds.m_mins.z);
	Vec3 p1(bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z);
	Vec3 p2(bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z);
	Vec3 p3(bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z);

	AddQuadToBuffers(p0, p1, p2, p3, UVs);
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddGeometryForCeiling(const AABB3& bounds, const AABB2& UVs)
{
	Vec3 p0(bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z);
	Vec3 p1(bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_maxs.z);
	Vec3 p2(bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z);
	Vec3 p3(bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z);

	AddQuadToBuffers(p0, p1, p2, p3, UVs);
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddGeometryForTopFace(const AABB3& bounds, const AABB2& UVs)
{
	Vec3 p0(bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z);
	Vec3 p1(bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z);
	Vec3 p2(bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_maxs.z);
	Vec3 p3(bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z);

	AddQuadToBuffers(p0, p1, p2, p3, UVs);
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddGeometryForBottomFace(AABB3 const& bounds, AABB2 const& UVs)
{
	Vec3 p0(bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z);
	Vec3 p1(bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z);
	Vec3 p2(bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z);
	Vec3 p3(bounds.m_mins.x, bounds.m_mins.y, bounds.m_mins.z);

	AddQuadToBuffers(p0, p1, p2, p3, UVs);
}

//--------------------------------------------------------------------------------------------------------------
IntVec2 Map::GetTileCoordsFromIndex(int index) const
{
	int tileX = index % m_dimensions.x;
	int tileY = index / m_dimensions.x;
	return IntVec2(tileX, tileY);
}

//--------------------------------------------------------------------------------------------------------------
int Map::GetIndexFromTileCoords(IntVec2 tileCoords) const
{
	return tileCoords.x + (tileCoords.y * m_dimensions.x);
}

//--------------------------------------------------------------------------------------------------------------
bool Map::IsBlockSolid(int x, int y, int z) const
{
	Tile const* tile = GetTile(x, y);
	if (tile == nullptr)
	{
		return false;
	}

	return tile->HasBlockAtHeight(z);
}

//--------------------------------------------------------------------------------------------------------------
void Map::CreateBuffers()
{
	if (m_vertexes.empty() || m_indexes.empty())
	{
		return;
	}

	unsigned int vertexBufferSize = (unsigned int)(m_vertexes.size() * sizeof(VertexPCUTBN));
	unsigned int indexBufferSize = (unsigned int)(m_indexes.size() * sizeof(unsigned int));

	if (m_vertexBuffer == nullptr)
	{
		m_vertexBuffer = g_engine->m_renderer->CreateVertexBuffer(vertexBufferSize, sizeof(VertexPCUTBN));
	}

	if (m_indexBuffer == nullptr)
	{
		m_indexBuffer = g_engine->m_renderer->CreateIndexBuffer(indexBufferSize);
	}

	g_engine->m_renderer->CopyCPUToGPU(m_vertexes.data(), vertexBufferSize, m_vertexBuffer);
	g_engine->m_renderer->CopyCPUToGPU(m_indexes.data(), indexBufferSize, m_indexBuffer);
}

//--------------------------------------------------------------------------------------------------------------
bool Map::IsPositionInBounds(const Vec3& position) const
{
	if (position.x < 0.0f || position.y < 0.0f)
	{
		return false;
	}

	if (position.x >= static_cast<float>(m_dimensions.x) || position.y >= static_cast<float>(m_dimensions.y))
	{
		return false;
	}

	return true;
}

//--------------------------------------------------------------------------------------------------------------
bool Map::AreCoordsInBounds(int x, int y) const
{
	bool isXInBounds = (x >= 0 && x < m_dimensions.x);
	bool isYInBounds = (y >= 0 && y < m_dimensions.y);
	return isXInBounds && isYInBounds;
}

//--------------------------------------------------------------------------------------------------------------
const Tile* Map::GetTile(int x, int y) const
{
	if (!AreCoordsInBounds(x, y))
	{
		return nullptr;
	}

	IntVec2 tileCoords = IntVec2(x, y);
	int tileIndex = GetIndexFromTileCoords(tileCoords);
	return &m_tiles[tileIndex];
}

//--------------------------------------------------------------------------------------------------------------
void Map::CollideActors()
{
	for (int actorIndexA = 0; actorIndexA < (int)m_actors.size(); actorIndexA++)
	{
		for (int actorIndexB = actorIndexA + 1; actorIndexB < (int)m_actors.size(); actorIndexB++)
		{
			Actor* actorA = m_actors[actorIndexA];
			Actor* actorB = m_actors[actorIndexB];

			if (!actorA || !actorB)
			{
				continue;
			}

			CollideActors(actorA, actorB);
		}
	}
}

//--------------------------------------------------------------------------------------------------------------
void Map::CollideActors(Actor* actorA, Actor* actorB)
{
	if (!actorA || !actorB || actorA == actorB)
	{
		return;
	}

	if (!actorA->m_isAlive || !actorB->m_isAlive)
	{
		return;
	}

	if (!actorA->m_actorDefinition->m_canCollideWithActors || !actorB->m_actorDefinition->m_canCollideWithActors)
	{
		return;
	}

	if (actorA->m_owner == actorB || actorB->m_owner == actorA)
	{
		return;
	}
	if (actorA->m_owner != nullptr && actorB->m_owner != nullptr)
	{
		return;
	}

	float actorAMinZ = actorA->GetPosition().z;
	float actorAMaxZ = actorA->GetPosition().z + actorA->GetPhysicsHeight();

	float actorBMinZ = actorB->GetPosition().z;
	float actorBMaxZ = actorB->GetPosition().z + actorB->GetPhysicsHeight();

	bool doZDiscsOverlap = (actorAMinZ < actorBMaxZ) && (actorBMinZ < actorAMaxZ);
	if (!doZDiscsOverlap)
	{
		return;
	}

	Vec2 actorPositionA(actorA->GetPosition().x, actorA->GetPosition().y);
	Vec2 actorPositionB(actorB->GetPosition().x, actorB->GetPosition().y);

	bool doXYOverlap = DoDiscsOverlap(actorPositionA, actorA->GetPhysicsRadius(), actorPositionB, actorB->GetPhysicsRadius());
	if (!doXYOverlap)
	{
		return;

	}
	if (actorA->IsStatic())
	{
		PushDiscOutOfFixedDisc2D(actorPositionB, actorB->GetPhysicsRadius(), actorPositionA, actorA->GetPhysicsRadius());
	}
	else if (actorB->IsStatic())
	{
		PushDiscOutOfFixedDisc2D(actorPositionA, actorA->GetPhysicsRadius(), actorPositionB, actorB->GetPhysicsRadius());
	}
	else
	{
		PushDiscsOutOfEachOther2D(actorPositionA, actorA->GetPhysicsRadius(), actorPositionB, actorB->GetPhysicsRadius());
	}

	actorA->SetPosition(Vec3(actorPositionA.x, actorPositionA.y, actorA->GetPosition().z));
	actorB->SetPosition(Vec3(actorPositionB.x, actorPositionB.y, actorB->GetPosition().z));

	actorA->OnCollide(actorB);
	actorB->OnCollide(actorA);
}

//--------------------------------------------------------------------------------------------------------------
void Map::CollideActorsWithMap()
{
	for (Actor* actor : m_actors)
	{

		if (actor)
		{
			CollideActorsWithMap(actor);
		}
	}
}

//--------------------------------------------------------------------------------------------------------------
void Map::CollideActorsWithMap(Actor* actor)
{
	if (!actor || actor->m_actorDefinition == nullptr)
	{
		return;
	}

	if (!actor->m_isAlive || actor->m_isDestroyed)
	{
		return;
	}

	if (!actor->m_actorDefinition->m_canCollideWithWorld)
	{
		return;
	}

	const int maxPushPasses = 4;

	for (int passIndex = 0; passIndex < maxPushPasses; passIndex++)
	{
		bool wasPushedThisPass = false;

		int tileX = RoundDownToInt(actor->GetPosition().x);
		int tileY = RoundDownToInt(actor->GetPosition().y);

		for (int offsetY = -1; offsetY <= 1; offsetY++)
		{
			for (int offsetX = -1; offsetX <= 1; offsetX++)
			{
				int checkX = tileX + offsetX;
				int checkY = tileY + offsetY;

				Tile const* tile = GetTile(checkX, checkY);
				if (!tile || !tile->IsSolid())
				{
					continue;
				}

				AABB3 tileBounds3D = GetTileBounds(checkX, checkY);

				float actorMinZ = actor->GetPosition().z;
				float actorMaxZ = actor->GetPosition().z + actor->GetPhysicsHeight();
				float tileMinZ = tileBounds3D.m_mins.z;
				float tileMaxZ = tileBounds3D.m_maxs.z;

				float const STANDING_ON_TOP_EPSILON = 0.05f;

				if (actorMinZ >= tileMaxZ - STANDING_ON_TOP_EPSILON)
				{
					continue;
				}

				bool overlapsInZ = (actorMinZ < tileMaxZ) && (tileMinZ < actorMaxZ);
				if (!overlapsInZ)
				{
					continue;
				}

				AABB2 tileBounds2D(
					tileBounds3D.m_mins.x,
					tileBounds3D.m_mins.y,
					tileBounds3D.m_maxs.x,
					tileBounds3D.m_maxs.y
				);

				Vec3 oldPos3D = actor->GetPosition();
				Vec2 actorPositionXY(oldPos3D.x, oldPos3D.y);

				bool wasPushed = PushDiscOutOfFixedAABB2D(
					actorPositionXY,
					actor->GetPhysicsRadius(),
					tileBounds2D
				);

				if (wasPushed)
				{
					Vec3 newPos3D(actorPositionXY.x, actorPositionXY.y, oldPos3D.z);
					Vec3 correction = newPos3D - oldPos3D;

					actor->SetPosition(newPos3D);
					wasPushedThisPass = true;

					// Kill velocity in the axis we corrected on.
					if (fabsf(correction.x) > 0.0001f)
					{
						actor->m_velocity.x = 0.f;
					}
					if (fabsf(correction.y) > 0.0001f)
					{
						actor->m_velocity.y = 0.f;
					}

					if (actor->m_actorDefinition->m_canDieOnCollision)
					{
						actor->m_isAlive = false;
						actor->m_corpseTimer = 0.f;
						return;
					}
				}
			}
		}

		// If nothing pushed us this pass, we are done.
		if (!wasPushedThisPass)
		{
			break;
		}
	}

	CollideActorWithFloorAndCeiling(actor);
}

//--------------------------------------------------------------------------------------------------------------
AABB2 Map::GetUVsForSpriteCoords(IntVec2 const& spriteCoords) const
{
	IntVec2 cellCount = m_mapDefinition->GetSpriteSheetCellCount();

	if (cellCount.x <= 0 || cellCount.y <= 0)
	{
		ERROR_AND_DIE("Invalid sprite sheet cell count");
	}

	float uPerCell = 1.0f / (float)cellCount.x;
	float vPerCell = 1.0f / (float)cellCount.y;

	float minsU = (float)spriteCoords.x * uPerCell;
	float maxsU = minsU + uPerCell;
	float minsV = (float)spriteCoords.y * vPerCell;
	float maxsV = minsV + vPerCell;

	return AABB2(minsU, minsV, maxsU, maxsV);
}

//--------------------------------------------------------------------------------------------------------------
AABB3 Map::GetTileBounds(int x, int y) const
{
	float minZ = 0.f;
	float maxZ = 1.f;

	Tile const* tile = GetTile(x, y);
	if (tile != nullptr && m_mapDefinition != nullptr && m_mapDefinition->HasHeightImage())
	{
		maxZ = (float)tile->m_columnHeight;

		if (maxZ <= 0.f)
		{
			maxZ = 0.f;
		}
	}

	Vec3 minBounds = Vec3((float)x, (float)y, minZ);
	Vec3 maxBounds = Vec3((float)x + 1.f, (float)y + 1.f, maxZ);
	return AABB3(minBounds, maxBounds);
}

//--------------------------------------------------------------------------------------------------------------
float Map::GetWallTopHeightForTile(int x, int y) const
{
	UNUSED(x);
	UNUSED(y);
	return 1.f;
}

//--------------------------------------------------------------------------------------------------------------
float Map::GetFloorHeightForTile(int x, int y) const
{
	Tile const* tile = GetTile(x, y);
	if (!tile)	return 0.f;

	if (m_mapDefinition != nullptr && m_mapDefinition->HasHeightImage())
	{
		return (float)tile->m_columnHeight;
	}

	return 0.f;
}

//--------------------------------------------------------------------------------------------------------------
bool Map::IsSolidTile(int x, int y) const
{
	Tile const* tile = GetTile(x, y);
	return (tile != nullptr && tile->IsSolid());
}

//--------------------------------------------------------------------------------------------------------------
void Map::CreateActors()
{
	for (SpawnInfo const& rawSpawnInfo : m_mapDefinition->GetSpawnInfos())
	{
		if (rawSpawnInfo.m_actorName == "SpawnPoint") continue;

		SpawnInfo spawnInfo = rawSpawnInfo;
		spawnInfo.ResolveActorDefinition();
		if (spawnInfo.m_definition == nullptr)	continue;

		SpawnActor(spawnInfo);
	}
}

//--------------------------------------------------------------------------------------------------------------
Actor* Map::SpawnActor(const SpawnInfo& spawnInfo)
{
	unsigned int actorIndex = FindAvailableActorSlot();

	m_nextActorUID++;
	GUARANTEE_OR_DIE(m_nextActorUID <= ActorHandle::MAX_ACTOR_UID, "Actor UID overflow");

	Actor* actor = new Actor(this, spawnInfo);
	actor->m_handle = ActorHandle(m_nextActorUID, actorIndex);

	if (actorIndex < m_actors.size())
	{
		m_actors[actorIndex] = actor;
	}
	else
	{
		m_actors.push_back(actor);
	}

	if (actor->m_aiController != nullptr)
	{
		actor->m_aiController->m_map = this;
		actor->m_aiController->Possess(actor);
	}
	return actor;
}

//--------------------------------------------------------------------------------------------------------------
Actor* Map::SpawnPlayer(Player& player)
{
	std::vector<SpawnInfo const*> spawnpoints;

	for (SpawnInfo const& spawnInfo : m_mapDefinition->GetSpawnInfos())
	{
		if (spawnInfo.m_actorName == "SpawnPoint")
		{
			spawnpoints.push_back(&spawnInfo);
		}
	}

	GUARANTEE_OR_DIE(!spawnpoints.empty(), "No spawnpoints found in the map");

	int spawnIndex = GetClamped(player.m_playerIndex, 0, (int)spawnpoints.size() - 1);
	SpawnInfo playerSpawn = *spawnpoints[spawnIndex];

	playerSpawn.m_actorName = "Marine";
	playerSpawn.ResolveActorDefinition();
	GUARANTEE_OR_DIE(playerSpawn.m_definition != nullptr, "Could not resolve player (marine) definition");

	Actor* playerActor = SpawnActor(playerSpawn);
	GUARANTEE_OR_DIE(playerActor != nullptr, "Failed to spawn player actor");

	player.m_map = this;
	player.Possess(playerActor);
	return playerActor;
}

//--------------------------------------------------------------------------------------------------------------
Actor* Map::GetActorByHandle(const ActorHandle handle) const
{
	if (!handle.IsValid())	return nullptr;
	
	unsigned int index = handle.GetIndex();
	if (index >= m_actors.size())	return nullptr;
	
	Actor* actor = m_actors[index];
	if (actor == nullptr)			return nullptr;
	if (actor->m_handle != handle)	return nullptr;

	return actor;
}

//--------------------------------------------------------------------------------------------------------------
void Map::DeleteDestroyedActors()
{
	for (Actor*& actor : m_actors)
	{
		if (actor == nullptr)
		{
			continue;
		}

		if (actor->m_isDestroyed)
		{
			if (actor->m_controller != nullptr)
			{
				actor->m_controller->Possess(nullptr);
			}

			delete actor;
			actor = nullptr;
		}
	}
}

//--------------------------------------------------------------------------------------------------------------
Actor* Map::GetClosestVisibleEnemy(Actor const& requestingActor) const
{
	if (requestingActor.m_actorDefinition == nullptr)
	{
		return nullptr;
	}

	Faction myFaction = requestingActor.m_actorDefinition->m_faction;
	if (myFaction == NEUTRAL)
	{
		return nullptr;
	}

	float sightRadius = requestingActor.m_actorDefinition->m_sightRadius;
	float sightAngle = requestingActor.m_actorDefinition->m_sightAngle;

	Vec3 actorEyePosition = requestingActor.GetPosition();
	actorEyePosition.z += requestingActor.m_actorDefinition->m_eyeHeight;

	Vec3 forward = requestingActor.GetOrientation().GetForwardDir_IFwd_JLeft_KUp().GetNormalized();;

	Actor* closestEnemy = nullptr;
	float closestDistanceSquared = sightRadius * sightRadius;

	for (Actor* actor : m_actors)
	{
		if (actor == nullptr || actor == &requestingActor)
		{
			continue;
		}

		if (!actor->m_isAlive || actor->m_isDestroyed || actor->m_actorDefinition == nullptr)
		{
			continue;
		}

		Faction otherFaction = actor->m_actorDefinition->m_faction;

		if (otherFaction == NEUTRAL || otherFaction == myFaction)
		{
			continue;
		}

		Vec3 targetPosition = actor->GetPosition();
		targetPosition.z += actor->m_actorDefinition->m_eyeHeight;

		Vec3 toTarget = targetPosition - actorEyePosition;
		float targetDistanceSquared = toTarget.GetLengthSquared();
		if (targetDistanceSquared > closestDistanceSquared)
		{
			continue;
		}

		float distance = sqrtf(targetDistanceSquared);
		if (distance <= 0.f)
		{
			continue;
		}

		Vec3 directionToTarget = toTarget / distance;
		Vec2 forward2D = Vec2(forward.x, forward.y);
		Vec2 toTarget2D = Vec2(directionToTarget.x, directionToTarget.y);

		float angle = GetAngleDegreesBetweenVectors2D(forward2D, toTarget2D);
		if (angle > sightAngle * 0.5f)
		{
			continue;
		}

		RaycastResult3D sightHit = RaycastAll(actorEyePosition, directionToTarget, distance, &requestingActor);

		bool hasLineOfSight = false;
		if (!sightHit.m_didImpact)
		{
			hasLineOfSight = true;
		}
		else
		{
			RaycastResult3D actorHit = RaycastVsSingleActor(actorEyePosition, directionToTarget, distance, actor, &requestingActor);
			if (actorHit.m_didImpact)
			{
				float delta = fabsf(actorHit.m_impactDist - sightHit.m_impactDist);
				hasLineOfSight = (delta < 0.001f);
			}
		}

		if (!hasLineOfSight)
		{
			continue;
		}

		closestEnemy = actor;
		closestDistanceSquared = targetDistanceSquared;
	}

	return closestEnemy;
}

//--------------------------------------------------------------------------------------------------------------
unsigned int Map::FindAvailableActorSlot() const
{
	for (unsigned int actorSlotIndex = 0; actorSlotIndex < (unsigned int)m_actors.size(); actorSlotIndex++)
	{
		if (m_actors[actorSlotIndex] == nullptr)
		{
			return actorSlotIndex;
		}
	}
	return (unsigned int)m_actors.size();
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddQuadToBuffers(Vec3 const& p0, Vec3 const& p1, Vec3 const& p2, Vec3 const& p3, AABB2 const& UVs)
{
	unsigned int startIndex = (unsigned int)m_vertexes.size();

	Vec2 uv0(UVs.m_mins.x, UVs.m_mins.y);
	Vec2 uv1(UVs.m_maxs.x, UVs.m_mins.y);
	Vec2 uv2(UVs.m_maxs.x, UVs.m_maxs.y);
	Vec2 uv3(UVs.m_mins.x, UVs.m_maxs.y);

	Vec3 edge1 = p1 - p0;
	Vec3 edge2 = p3 - p0;
	Vec3 normal = CrossProduct3D(edge1, edge2).GetNormalized();
	Vec3 tangent = edge1.GetNormalized();
	Vec3 bitangent = CrossProduct3D(normal, tangent).GetNormalized();

	m_vertexes.push_back(VertexPCUTBN(p0, Rgba8::WHITE, uv0, tangent, bitangent, normal));
	m_vertexes.push_back(VertexPCUTBN(p1, Rgba8::WHITE, uv1, tangent, bitangent, normal));
	m_vertexes.push_back(VertexPCUTBN(p2, Rgba8::WHITE, uv2, tangent, bitangent, normal));
	m_vertexes.push_back(VertexPCUTBN(p3, Rgba8::WHITE, uv3, tangent, bitangent, normal));

	m_indexes.push_back(startIndex + 0);
	m_indexes.push_back(startIndex + 1);
	m_indexes.push_back(startIndex + 2);
	m_indexes.push_back(startIndex + 0);
	m_indexes.push_back(startIndex + 2);
	m_indexes.push_back(startIndex + 3);
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddNorthWall(AABB3 const& bounds, AABB2 const& UVs)
{
	Vec3 p0(bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z);	
	Vec3 p1(bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z);
	Vec3 p2(bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z);
	Vec3 p3(bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_maxs.z);

	AddQuadToBuffers(p0, p1, p2, p3, UVs);
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddSouthWall(AABB3 const& bounds, AABB2 const& UVs)
{
	Vec3 p0(bounds.m_mins.x, bounds.m_mins.y, bounds.m_mins.z);
	Vec3 p1(bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z);
	Vec3 p2(bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z);
	Vec3 p3(bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z);

	AddQuadToBuffers(p0, p1, p2, p3, UVs);
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddEastWall(AABB3 const& bounds, AABB2 const& UVs)
{
	Vec3 p0(bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z);
	Vec3 p1(bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z);
	Vec3 p2(bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_maxs.z);
	Vec3 p3(bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z);

	AddQuadToBuffers(p0, p1, p2, p3, UVs);
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddWestWall(AABB3 const& bounds, AABB2 const& UVs)
{
	Vec3 p0(bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z);
	Vec3 p1(bounds.m_mins.x, bounds.m_mins.y, bounds.m_mins.z);
	Vec3 p2(bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z);
	Vec3 p3(bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z);

	AddQuadToBuffers(p0, p1, p2, p3, UVs);
}

//--------------------------------------------------------------------------------------------------------------
void Map::Render() const
{
	GUARANTEE_OR_DIE(m_vertexBuffer != nullptr, "Map vertex buffer was null");
	GUARANTEE_OR_DIE(m_indexBuffer != nullptr, "Map index buffer was null");
	GUARANTEE_OR_DIE(m_texture != nullptr, "Map texture was null");
	GUARANTEE_OR_DIE(m_shader != nullptr, "Map shader was null");

	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->BindShader(m_shader);
	g_engine->m_renderer->BindTexture(const_cast<Texture*>(m_texture));
	g_engine->m_renderer->DrawIndexedVertexBuffer(m_vertexBuffer, m_indexBuffer, (unsigned int)m_indexes.size());
	
	// Revert back
	g_engine->m_renderer->BindShader(m_shader);
	g_engine->m_renderer->BindTexture(const_cast<Texture*>(m_texture));
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);

	for (Actor* actor : m_actors)
	{
		if (actor)
		{
			actor->Render();
		}
	}
	g_engine->m_renderer->SetBindings(nullptr, nullptr);
	g_engine->m_renderer->SetDepthMode(DepthMode::DISABLED);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);

	/*g_engine->m_renderer->BeginCamera(*m_game->m_screenCamera);
	RenderPlayerUI();
	g_engine->m_renderer->EndCamera(*m_game->m_screenCamera);*/
}

//--------------------------------------------------------------------------------------------------------------
void Map::RenderPlayerUI() const
{
	if (m_actors.empty())	return;

	std::vector<Vertex> verts;
	
	int playerIndex = -1;
	for (int actorIndex = 0; actorIndex < (int)m_actors.size(); actorIndex++)
	{
		Actor* actor = m_actors[actorIndex];
		
		if (actor == nullptr)
		{
			continue;
		}

		Player* playerController = dynamic_cast<Player*>(actor->m_controller);
		if (playerController != nullptr)
		{
			playerIndex = actorIndex;
			break;
		}
	}
}

//--------------------------------------------------------------------------------------------------------------
RaycastResult3D Map::RaycastVsActors(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, Actor const* actorToIgnore) const
{
	RaycastResult3D closestResult;
	float closestDist = rayLength;

	for (Actor* actor : m_actors)
	{
		if (actor == nullptr || actor == actorToIgnore)
		{
			continue;
		}

		RaycastResult3D result = RaycastVsSingleActor(rayStart, rayForwardNormal, rayLength, actor);
		if (result.m_didImpact && result.m_impactDist < closestDist)
		{
			closestResult = result;
			closestDist = result.m_impactDist;
		}
	}
	if (m_game && m_game->m_projectileActor && m_game->m_projectileActor != actorToIgnore)
	{
		RaycastResult3D result = RaycastVsSingleActor(rayStart, rayForwardNormal, rayLength, m_game->m_projectileActor);
		if (result.m_didImpact && result.m_impactDist < closestDist)
		{
			closestResult = result;
			closestDist = result.m_impactDist;
		}
	}
	return closestResult;
}

//--------------------------------------------------------------------------------------------------------------
RaycastResult3D Map::RaycastVsSingleActor(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, Actor const* actor, Actor const* actorToIgnore) const
{
	RaycastResult3D closestResult;
	float closestDist = rayLength;

	if (actor == nullptr || actor == actorToIgnore)
	{
		return closestResult;
	}
	if (!actor->m_isAlive || actor->m_isDestroyed)
	{
		return closestResult;
	}
	if (!actor->m_actorDefinition->m_isVisible)
	{
		return closestResult;
	}

	Vec3 fwd = rayForwardNormal.GetNormalized();

	Vec3 actorPos = actor->GetPosition();
	Vec2 actorCenterXY(actorPos.x, actorPos.y);
	float actorRadius = actor->GetPhysicsRadius();
	float actorMinZ = actorPos.z;
	float actorMaxZ = actorPos.z + actor->GetPhysicsHeight();
	FloatRange actorMinMaxZ(actorMinZ, actorMaxZ);

	// Side of cylinder
	RaycastResult3D sideResult = RaycastVsZCylinder3D(rayStart, fwd, rayLength, actorCenterXY, actorRadius, actorMinMaxZ);
	if (sideResult.m_didImpact && sideResult.m_impactDist < closestDist)
	{
		closestResult = sideResult;
		closestDist = sideResult.m_impactDist;
	}

	return closestResult;
}

//--------------------------------------------------------------------------------------------------------------
RaycastResult3D Map::RaycastVsActorCaps(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, Vec2 const& actorCenterXY, float actorRadius, float actorMinZ, float actorMaxZ) const
{
	RaycastResult3D closestResult;
	float closestDist = rayLength;

	if (rayForwardNormal.z == 0.f)
	{
		return closestResult;
	}

	// --------------------------------------------------
	// Top cap
	float tTop = (actorMaxZ - rayStart.z) / rayForwardNormal.z;
	if (tTop >= 0.f && tTop <= rayLength)
	{
		Vec3 impactPos = rayStart + (rayForwardNormal * tTop);
		Vec2 impactXY(impactPos.x, impactPos.y);
		Vec2 displacement = impactXY - actorCenterXY;

		if (displacement.GetLengthSquared() <= (actorRadius * actorRadius))
		{
			closestResult.m_didImpact = true;
			closestResult.m_impactDist = tTop;
			closestResult.m_impactPos = impactPos;
			closestResult.m_impactNormal = Vec3(0.f, 0.f, 1.f);
			closestDist = tTop;
		}
	}

	// --------------------------------------------------
	// Bottom cap
	float tBottom = (actorMinZ - rayStart.z) / rayForwardNormal.z;
	if (tBottom >= 0.f && tBottom <= rayLength)
	{
		Vec3 impactPos = rayStart + (rayForwardNormal * tBottom);
		Vec2 impactXY(impactPos.x, impactPos.y);
		Vec2 displacement = impactXY - actorCenterXY;

		if (displacement.GetLengthSquared() <= (actorRadius * actorRadius))
		{
			if (!closestResult.m_didImpact || tBottom < closestDist)
			{
				closestResult.m_didImpact = true;
				closestResult.m_impactDist = tBottom;
				closestResult.m_impactPos = impactPos;
				closestResult.m_impactNormal = Vec3(0.f, 0.f, -1.f);
				closestDist = tBottom;
			}
		}
	}

	return closestResult;
}

//-----------------------------------------------------------------------------------------------
RaycastResult3D Map::RaycastVsWorldGrid(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength) const
{
	RaycastResult3D result;
	Vec3 fwd = rayForwardNormal.GetNormalized();

	GridRaycastStepInfo stepInfo;
	if (!IsInitializeGridRaycastStepInfoSuccessful(rayStart, fwd, stepInfo))
	{
		return result;
	}

	result = GetGridRaycastStartHitIfInsideSolid(rayStart, fwd, stepInfo);
	if (result.m_didImpact)
	{
		return result;
	}

	const float epsilon = 0.00001f;
	int maxTraversalSteps = m_dimensions.x + m_dimensions.y + 1;

	for (int stepIndex = 0; stepIndex < maxTraversalSteps; stepIndex++)
	{
		if (!CanContinueWorldGridRaycast(stepInfo, rayLength))
		{
			return RaycastResult3D();
		}

		result = PerformNextWorldGridRaycastStep(rayStart, fwd, rayLength, epsilon, stepInfo);
		if (result.m_didImpact)
		{
			return result;
		}
	}

	return RaycastResult3D();
}

//--------------------------------------------------------------------------------------------------------------
RaycastResult3D Map::RaycastVsFloorAndCeiling(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength) const
{
	RaycastResult3D closestResult;
	float closestDist = rayLength;

	Vec3 fwd = rayForwardNormal.GetNormalized();

	//-------------------------------------------------------------------------------------------
	// Floor plane z = 0
	if (fwd.z != 0.f)
	{
		float tFloor = (0.f - rayStart.z) / fwd.z;
		if (tFloor >= 0.f && tFloor <= rayLength)
		{
			Vec3 impactPos = rayStart + (fwd * tFloor);

			if (IsPositionInBounds(impactPos))
			{
				RaycastResult3D floorResult;
				floorResult.m_didImpact = true;
				floorResult.m_impactDist = tFloor;
				floorResult.m_impactPos = impactPos;
				floorResult.m_impactNormal = Vec3(0.f, 0.f, 1.f);

				closestResult = floorResult;
				closestDist = tFloor;
			}
		}
	}

	// Ceiling plane z = 1
	if (fwd.z != 0.f)
	{
		float tCeiling = (1.f - rayStart.z) / fwd.z;
		if (tCeiling >= 0.f && tCeiling <= rayLength)
		{
			Vec3 impactPos = rayStart + (fwd * tCeiling);

			if (IsPositionInBounds(impactPos) && tCeiling < closestDist)
			{
				RaycastResult3D ceilingResult;
				ceilingResult.m_didImpact = true;
				ceilingResult.m_impactDist = tCeiling;
				ceilingResult.m_impactPos = impactPos;
				ceilingResult.m_impactNormal = Vec3(0.f, 0.f, -1.f);

				closestResult = ceilingResult;
				closestDist = tCeiling;
			}
		}
	}

	return closestResult;
}

//--------------------------------------------------------------------------------------------------------------
RaycastResult3D Map::RaycastAll(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, Actor const* actorToIgnore) const
{
	RaycastResult3D bestResult;
	float bestDist = rayLength;

	RaycastResult3D actorResult = RaycastVsActors(rayStart, rayForwardNormal, rayLength, actorToIgnore);
	if (actorResult.m_didImpact && actorResult.m_impactDist < bestDist)
	{
		bestResult = actorResult;
		bestDist = actorResult.m_impactDist;
	}

	RaycastResult3D worldResult = RaycastVsWorldGrid(rayStart, rayForwardNormal, rayLength);
	if (worldResult.m_didImpact && worldResult.m_impactDist < bestDist)
	{
		bestResult = worldResult;
		bestDist = worldResult.m_impactDist;
	}

	RaycastResult3D floorCeilingResult = RaycastVsFloorAndCeiling(rayStart, rayForwardNormal, rayLength);
	if (floorCeilingResult.m_didImpact && floorCeilingResult.m_impactDist < bestDist)
	{
		bestResult = floorCeilingResult;
		bestDist = floorCeilingResult.m_impactDist;
	}

	return bestResult;
}

//--------------------------------------------------------------------------------------------------------------
void Map::CollideActorWithFloorAndCeiling(Actor* actor) const
{
	if (actor == nullptr || actor->m_actorDefinition == nullptr)
	{
		return;
	}

	Vec3 oldPosition = actor->GetPosition();
	Vec3 newPosition = oldPosition;

	float floorZ = GetFloorHeightForActor(*actor);
	float ceilingZ = GetCeilingHeightForActor(*actor);

	actor->m_isOnGround = false;

	float const FLOOR_SNAP_EPSILON = 0.05f;

	bool isFallingOrResting = actor->m_velocity.z <= 0.f;
	bool isCloseEnoughToLand = newPosition.z <= floorZ + FLOOR_SNAP_EPSILON;
	bool isNotBelowFloorByTooMuch = newPosition.z >= floorZ - FLOOR_SNAP_EPSILON;

	if (isFallingOrResting && isCloseEnoughToLand && isNotBelowFloorByTooMuch)
	{
		newPosition.z = floorZ;
		actor->m_velocity.z = 0.f;
		actor->m_isOnGround = true;
	}

	float actorTopZ = newPosition.z + actor->GetPhysicsHeight();
	if (actorTopZ > ceilingZ)
	{
		newPosition.z -= actorTopZ - ceilingZ;

		if (actor->m_velocity.z > 0.f)
		{
			actor->m_velocity.z = 0.f;
		}
	}

	actor->SetPosition(newPosition);

	bool collidedWithFloorOrCeiling =
		(newPosition.x != oldPosition.x) ||
		(newPosition.y != oldPosition.y) ||
		(newPosition.z != oldPosition.z);

	if (collidedWithFloorOrCeiling && actor->m_actorDefinition->m_canDieOnCollision)
	{
		actor->m_isAlive = false;
		actor->m_corpseTimer = 0.f;
	}
}

//-----------------------------------------------------------------------------------------------
void Map::DebugRenderRaycastResult(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, RaycastResult3D const& result)
{
	Vec3 fwd = rayForwardNormal.GetNormalized();
	Vec3 rayEnd = rayStart + (fwd * rayLength);

	float debugDuration = 10.f;
	float cylinderRadius = 0.01f;
	DebugAddWorldCylinder(rayStart, rayEnd, cylinderRadius, debugDuration, Rgba8::WHITE, Rgba8::WHITE, DebugRenderMode::X_RAY);

	if (!result.m_didImpact)
	{
		return;
	}

	// Impact sphere and arrow
	Vec3 arrowEnd = result.m_impactPos + (result.m_impactNormal * 0.3f);
	float sphereRadius = 0.06f;
	float arrowRadius = 0.03f;

	DebugAddWorldSphere(result.m_impactPos, sphereRadius, debugDuration, Rgba8::WHITE, Rgba8::WHITE,DebugRenderMode::USE_DEPTH);
	DebugAddWorldArrow(result.m_impactPos, arrowEnd, arrowRadius, debugDuration, Rgba8::BLUE, Rgba8::BLUE, DebugRenderMode::USE_DEPTH);
}

//-----------------------------------------------------------------------------------------------
bool Map::IsInitializeGridRaycastStepInfoSuccessful(Vec3 const& rayStart, Vec3 const& rayForwardNormal, GridRaycastStepInfo& stepInfo) const
{
	if (rayForwardNormal.x == 0.f && rayForwardNormal.y == 0.f)
	{
		return false;
	}

	stepInfo.m_tileX = RoundDownToInt(rayStart.x);
	stepInfo.m_tileY = RoundDownToInt(rayStart.y);

	// X setup
	if (rayForwardNormal.x > 0.f)
	{
		stepInfo.m_stepX = 1;
		stepInfo.m_tDeltaX = 1.f / rayForwardNormal.x;
		float nextBoundaryX = static_cast<float>(stepInfo.m_tileX + 1);
		stepInfo.m_tMaxX = (nextBoundaryX - rayStart.x) / rayForwardNormal.x;
	}
	else if (rayForwardNormal.x < 0.f)
	{
		stepInfo.m_stepX = -1;
		stepInfo.m_tDeltaX = 1.f / -rayForwardNormal.x;
		float nextBoundaryX = static_cast<float>(stepInfo.m_tileX);
		stepInfo.m_tMaxX = (rayStart.x - nextBoundaryX) / -rayForwardNormal.x;
	}

	// Y setup
	if (rayForwardNormal.y > 0.f)
	{
		stepInfo.m_stepY = 1;
		stepInfo.m_tDeltaY = 1.f / rayForwardNormal.y;
		float nextBoundaryY = static_cast<float>(stepInfo.m_tileY + 1);
		stepInfo.m_tMaxY = (nextBoundaryY - rayStart.y) / rayForwardNormal.y;
	}
	else if (rayForwardNormal.y < 0.f)
	{
		stepInfo.m_stepY = -1;
		stepInfo.m_tDeltaY = 1.f / -rayForwardNormal.y;
		float nextBoundaryY = static_cast<float>(stepInfo.m_tileY);
		stepInfo.m_tMaxY = (rayStart.y - nextBoundaryY) / -rayForwardNormal.y;
	}

	return true;
}

//-----------------------------------------------------------------------------------------------
RaycastResult3D Map::GetGridRaycastStartHitIfInsideSolid(Vec3 const& rayStart, Vec3 const& rayForwardNormal, GridRaycastStepInfo& stepInfo) const
{
	RaycastResult3D result;

	Tile const* startTile = GetTile(stepInfo.m_tileX, stepInfo.m_tileY);
	if (startTile && startTile->IsSolid() && rayStart.z >= 0.f && rayStart.z <= 1.f)
	{
		result.m_didImpact = true;
		result.m_impactDist = 0.f;
		result.m_impactPos = rayStart;
		result.m_impactNormal = -rayForwardNormal;
	}

	return result;
}

//-----------------------------------------------------------------------------------------------
RaycastResult3D Map::GetValidWallHitResult(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float hitT, float rayLength, int tileX, int tileY, Vec3 const& hitNormal) const
{
	RaycastResult3D result;

	if (hitT < 0.f || hitT > rayLength)		return result;
	if (!AreCoordsInBounds(tileX, tileY))	return result;
	if (!IsSolidTile(tileX, tileY))			return result;

	Vec3 impactPos = rayStart + (rayForwardNormal * hitT);
	AABB3 tileBounds = GetTileBounds(tileX, tileY);
	if (impactPos.z < tileBounds.m_mins.z || impactPos.z > tileBounds.m_maxs.z)
	{
		return result;
	}

	result.m_didImpact = true;
	result.m_impactDist = hitT;
	result.m_impactPos = impactPos;
	result.m_impactNormal = hitNormal;
	return result;
}

//-----------------------------------------------------------------------------------------------
RaycastResult3D Map::SingleStepInXGrid(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, GridRaycastStepInfo& stepInfo) const
{
	stepInfo.m_tileX += stepInfo.m_stepX;
	float hitT = stepInfo.m_tMaxX;
	stepInfo.m_tMaxX += stepInfo.m_tDeltaX;

	Vec3 hitNormal = (stepInfo.m_stepX > 0) ? Vec3(-1.f, 0.f, 0.f) : Vec3(1.f, 0.f, 0.f);
	return GetValidWallHitResult(rayStart, rayForwardNormal, hitT, rayLength, stepInfo.m_tileX, stepInfo.m_tileY, hitNormal);
}

//-----------------------------------------------------------------------------------------------
RaycastResult3D Map::SingleStepInYGrid(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, GridRaycastStepInfo& stepInfo) const
{
	stepInfo.m_tileY += stepInfo.m_stepY;
	float hitT = stepInfo.m_tMaxY;
	stepInfo.m_tMaxY += stepInfo.m_tDeltaY;

	Vec3 hitNormal = (stepInfo.m_stepY > 0) ? Vec3(0.f, -1.f, 0.f) : Vec3(0.f, 1.f, 0.f);

	return GetValidWallHitResult(rayStart, rayForwardNormal, hitT, rayLength, stepInfo.m_tileX, stepInfo.m_tileY, hitNormal);
}

//-----------------------------------------------------------------------------------------------
RaycastResult3D Map::RaycastVsCornerTile(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, GridRaycastStepInfo& stepInfo) const
{
	RaycastResult3D result;

	float hitT = stepInfo.m_tMaxX; // equal to tMaxY within epsilon
	int nextTileX = stepInfo.m_tileX + stepInfo.m_stepX;
	int nextTileY = stepInfo.m_tileY + stepInfo.m_stepY;

	if (hitT < 0.f || hitT > rayLength)	return result;

	Vec3 impactPos = rayStart + (rayForwardNormal * hitT);
	if (impactPos.z < 0.f || impactPos.z > 1.f)
	{
		stepInfo.m_tileX = nextTileX;
		stepInfo.m_tileY = nextTileY;
		stepInfo.m_tMaxX += stepInfo.m_tDeltaX;
		stepInfo.m_tMaxY += stepInfo.m_tDeltaY;
		return result;
	}

	Vec3 xHitNormal = (stepInfo.m_stepX > 0) ? Vec3(-1.f, 0.f, 0.f) : Vec3(1.f, 0.f, 0.f);
	RaycastResult3D xHit = GetValidWallHitResult(rayStart, rayForwardNormal, hitT,rayLength, nextTileX, stepInfo.m_tileY, xHitNormal);

	if (xHit.m_didImpact)
	{
		return xHit;
	}

	Vec3 yHitNormal = (stepInfo.m_stepY > 0) ? Vec3(0.f, -1.f, 0.f) : Vec3(0.f, 1.f, 0.f);
	RaycastResult3D yHit = GetValidWallHitResult(rayStart, rayForwardNormal, hitT, rayLength, stepInfo.m_tileX, nextTileY, yHitNormal);

	if (yHit.m_didImpact)
	{
		return yHit;
	}

	// Use X
	Vec3 hitNormal = (stepInfo.m_stepX > 0) ? Vec3(-1.f, 0.f, 0.f) : Vec3(1.f, 0.f, 0.f);
	RaycastResult3D diagonalHit = GetValidWallHitResult(rayStart, rayForwardNormal, hitT, rayLength, nextTileX, nextTileY, hitNormal);

	if (diagonalHit.m_didImpact)
	{
		return diagonalHit;
	}

	stepInfo.m_tileX = nextTileX;
	stepInfo.m_tileY = nextTileY;
	stepInfo.m_tMaxX += stepInfo.m_tDeltaX;
	stepInfo.m_tMaxY += stepInfo.m_tDeltaY;

	return result;
}

//-----------------------------------------------------------------------------------------------
bool Map::CanContinueWorldGridRaycast(GridRaycastStepInfo const& stepInfo, float rayLength) const
{
	float nextCrossingT = GetMin(stepInfo.m_tMaxX, stepInfo.m_tMaxY);
	if (nextCrossingT > rayLength)
	{
		return false;
	}

	return true;
}

//-----------------------------------------------------------------------------------------------
RaycastResult3D Map::PerformNextWorldGridRaycastStep(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength, float epsilon, GridRaycastStepInfo& stepInfo) const
{
	if (stepInfo.m_tMaxX < stepInfo.m_tMaxY - epsilon)
	{
		return SingleStepInXGrid(rayStart, rayForwardNormal, rayLength, stepInfo);
	}
	if (stepInfo.m_tMaxY < stepInfo.m_tMaxX - epsilon)
	{
		return SingleStepInYGrid(rayStart, rayForwardNormal, rayLength, stepInfo);
	}
	return RaycastVsCornerTile(rayStart, rayForwardNormal, rayLength, stepInfo);
}

//-------------------------------------------------------------------------
Rgba8 Map::GetHeightColorFromHeightMap(int x, int y) const
{
	if (m_mapDefinition == nullptr || !m_mapDefinition->HasHeightImage())
	{
		return Rgba8::BLACK;
	}

	Image const& heightImage = m_mapDefinition->GetHeightImage();

	int flippedY = (m_dimensions.y - 1) - y;
	IntVec2 imageCoords(x, flippedY);

	Rgba8 heightColor = heightImage.GetTexelColor(imageCoords);
	return heightColor;
}

//-------------------------------------------------------------------------
int Map::ConvertHeightTexelToColumnHeight(Rgba8 const& color) const
{
	float grayShade = (float)color.r / 255.f;

	int maxColumnHeight = MAX_HEIGHT_LIMIT;
	int columnHeight = RoundDownToInt((grayShade * (float)maxColumnHeight) + 0.5f);
	
	int clampedColumnHeight = GetClamped(columnHeight, 0, maxColumnHeight);
	return clampedColumnHeight;
}

//-------------------------------------------------------------------------
int Map::GetColumnHeightAtTile(int x, int y) const
{
	Tile const* tile = GetTile(x, y);
	if (!tile) return 0;

	int columnHeight = tile->m_columnHeight;
	return columnHeight;
}

//-------------------------------------------------------------------------
float Map::GetWalkableFloorHeightAtPosition(Vec3 const& position) const
{
	int tileX = RoundDownToInt(position.x);
	int tileY = RoundDownToInt(position.y);

	Tile const* tile = GetTile(tileX, tileY);
	if (tile == nullptr)
	{
		return 0.f;
	}
	float walkableFloorHeight = (float)tile->m_columnHeight;
	return walkableFloorHeight;
}