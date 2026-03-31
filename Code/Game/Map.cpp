#include "Game/Map.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/DefaultShader.hpp"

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
	// m_shader = g_engine->m_renderer->CreateShader("Default", g_defaultShaderSource, VertexType::Vertex_PCUTBN);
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

	for (int y = 0; y < m_dimensions.y; ++y)
	{
		for (int x = 0; x < m_dimensions.x; ++x)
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
}

//--------------------------------------------------------------------------------------------------------------
void Map::CreateEachTile(Image const& mapImage, int x, int y)
{
	IntVec2 currentCoords(x, y);
	Rgba8 pixelColor = mapImage.GetTexelColor(currentCoords);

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
		ERROR_AND_DIE("No TileDefinition matches map pixel color");
	}

	m_tiles.push_back(Tile(currentCoords, matchingDefinition));
}

//--------------------------------------------------------------------------------------------------------------
void Map::CreateGeometry()
{
	m_vertexes.clear();
	m_indexes.clear();
	for (int y = 0; y < m_dimensions.y; y++)
	{
		for (int x = 0; x < m_dimensions.x; x++)
		{
			Tile const* tile = GetTile(x, y);
			GUARANTEE_OR_DIE(tile != nullptr, "Invalid tile in CreateGeometry");

			TileDefinition* tileDef = tile->m_tileDefinition;
			GUARANTEE_OR_DIE(tileDef != nullptr, "TileDefinition is null in CreateGeometry");

			AABB3 tileBounds = GetTileBounds(x, y);

			AABB2 floorUVs = GetUVsForSpriteCoords(tileDef->m_floorCoords);
			AABB2 ceilingUVs = GetUVsForSpriteCoords(tileDef->m_ceilingCoords);

			AddGeometryForFloor(tileBounds, floorUVs);
			AddGeometryForCeiling(tileBounds, ceilingUVs);


			if (tile->IsSolid())
			{
				AABB2 wallUVs = GetUVsForSpriteCoords(tileDef->m_wallCoords);

				Tile const* northTile = GetTile(x, y + 1);
				Tile const* southTile = GetTile(x, y - 1);
				Tile const* eastTile = GetTile(x + 1, y);
				Tile const* westTile = GetTile(x - 1, y);

				// Create walls only if theres no solid wall adjacent
				if (northTile == nullptr || northTile->IsSolid() == false)
				{
					AddNorthWall(tileBounds, wallUVs);
				}

				if (southTile == nullptr || southTile->IsSolid() == false)
				{
					AddSouthWall(tileBounds, wallUVs);
				}

				if (eastTile == nullptr || eastTile->IsSolid() == false)
				{
					AddEastWall(tileBounds, wallUVs);
				}

				if (westTile == nullptr || westTile->IsSolid() == false)
				{
					AddWestWall(tileBounds, wallUVs);
				}
			}

		}
	}
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddGeometryForWall(const AABB3& bounds, const AABB2& UVs)
{
	AddNorthWall(bounds, UVs);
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
}

//--------------------------------------------------------------------------------------------------------------
void Map::CollideActors(Actor* actorA, Actor* actorB)
{
	actorA, actorB;
}

//--------------------------------------------------------------------------------------------------------------
void Map::CollideActorsWithMap()
{
}

//--------------------------------------------------------------------------------------------------------------
void Map::CollideActorsWithMap(Actor* actor)
{
	actor;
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
	float minsV = ((float)spriteCoords.y * vPerCell);
	float maxsV = minsV + vPerCell;

	return AABB2(minsU, minsV, maxsU, maxsV);
}

//--------------------------------------------------------------------------------------------------------------
AABB3 Map::GetTileBounds(int x, int y) const
{
	return AABB3(Vec3((float)x, (float)y, 0.0f), Vec3((float)(x + 1), (float)(y + 1), 1.0f));
}

//--------------------------------------------------------------------------------------------------------------
void Map::CreateActors()
{
	float radius = 0.35f;
	float height = 0.75;
	Rgba8 color = Rgba8::RED;
	bool isStatic = false;

	Vec3 actorPositionA = Vec3(7.5f, 8.5f, 0.25f);
	Vec3 actorPositionB = Vec3(8.5f, 8.5f, 0.125f);
	Vec3 actorPositionC = Vec3(9.5f, 8.5f, 0.f);

	m_actors.push_back(new Actor(this, radius, height, actorPositionA, EulerAngles(), color, isStatic));
	m_actors.push_back(new Actor(this, radius, height, actorPositionB, EulerAngles(), color, isStatic));
	m_actors.push_back(new Actor(this, radius, height, actorPositionC, EulerAngles(), color, isStatic));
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
	Vec3 p0(bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z);
	Vec3 p1(bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z);
	Vec3 p2(bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_maxs.z);
	Vec3 p3(bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z);

	AddQuadToBuffers(p0, p1, p2, p3, UVs);
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddSouthWall(AABB3 const& bounds, AABB2 const& UVs)
{
	Vec3 p0(bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z);
	Vec3 p1(bounds.m_mins.x, bounds.m_mins.y, bounds.m_mins.z);
	Vec3 p2(bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z);
	Vec3 p3(bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z);

	AddQuadToBuffers(p0, p1, p2, p3, UVs);
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddEastWall(AABB3 const& bounds, AABB2 const& UVs)
{
	Vec3 p0(bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z);
	Vec3 p1(bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z);
	Vec3 p2(bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z);
	Vec3 p3(bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_maxs.z);

	AddQuadToBuffers(p0, p1, p2, p3, UVs);
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddWestWall(AABB3 const& bounds, AABB2 const& UVs)
{
	Vec3 p0(bounds.m_mins.x, bounds.m_mins.y, bounds.m_mins.z);
	Vec3 p1(bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z);
	Vec3 p2(bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z);
	Vec3 p3(bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z);

	AddQuadToBuffers(p0, p1, p2, p3, UVs);
}

//--------------------------------------------------------------------------------------------------------------
void Map::Render() const
{
	GUARANTEE_OR_DIE(m_vertexBuffer != nullptr, "Map vertex buffer was null");
	GUARANTEE_OR_DIE(m_indexBuffer != nullptr, "Map index buffer was null");
	GUARANTEE_OR_DIE(m_texture != nullptr, "Map texture was null");
	GUARANTEE_OR_DIE(m_shader != nullptr, "Map shader was null");

	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->BindShader(m_shader);
	g_engine->m_renderer->BindTexture(const_cast<Texture*>(m_texture));
	g_engine->m_renderer->DrawIndexedVertexBuffer(m_vertexBuffer, m_indexBuffer, (unsigned int)m_indexes.size());
	
	// Revert back
	g_engine->m_renderer->BindShader(nullptr);
	g_engine->m_renderer->BindTexture(nullptr);

	for (Actor* actor : m_actors)
	{
		if (actor)
		{
			actor->Render();
		}
	}

}