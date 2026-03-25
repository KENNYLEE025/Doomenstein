#include "Game/Map.hpp"

#include "Engine/Core/ErrorWarningAssert.hpp"

//--------------------------------------------------------------------------------------------------------------
Map::Map(Game* owner, MapDefinition* mapDefinition)
	: m_game(owner)
	, m_mapDefinition(mapDefinition)
{
}

//--------------------------------------------------------------------------------------------------------------
Map::~Map()
{
}

//--------------------------------------------------------------------------------------------------------------
void Map::CreateTiles()
{
	for (int y = 0; y < m_dimensions.y; y++)
	{
		for (int x = 0; x < m_dimensions.x; x++)
		{
			IntVec2 currentCoords = IntVec2(x, y);
			Rgba8 pixelColor = m_mapDefinition->GetImage().GetTexelColor(currentCoords);

			TileDefinition* matchingDefinition = nullptr;
			for (auto const& pair : TileDefinition::s_tileDefinitions)
			{
				if (pair.second && pair.second->m_color == pixelColor)
				{
					matchingDefinition = pair.second;
					break;
				}
			}
			GUARANTEE_OR_DIE(matchingDefinition != nullptr, "No TileDefinition matches map pixel color");

			Tile tile(IntVec2(x, y), matchingDefinition);
			m_tiles.push_back(tile);
		}
	}
}

//--------------------------------------------------------------------------------------------------------------
void Map::CreateGeometry()
{
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddGeometryForWall(const AABB3& bounds, const AABB2& UVs)
{
	bounds;
	UVs;
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddGeometryForFloor(const AABB3& bounds, const AABB2& UVs)
{
	bounds;
	UVs;
}

//--------------------------------------------------------------------------------------------------------------
void Map::AddGeometryForCeiling(const AABB3& bounds, const AABB2& UVs)
{
	bounds;
	UVs;
}

//--------------------------------------------------------------------------------------------------------------
void Map::CreateBuffers()
{
}

//--------------------------------------------------------------------------------------------------------------
bool Map::IsPositionInBounds(const Vec3& position) const
{
	position;
	return false;
}

//--------------------------------------------------------------------------------------------------------------
bool Map::AreCoordsInBounds(int x, int y) const
{
	x; y;
	return false;
}

//--------------------------------------------------------------------------------------------------------------
const Tile* Map::GetTile(int x, int y) const
{
	x; y;
	return nullptr;
}

//--------------------------------------------------------------------------------------------------------------
void Map::CollideActors()
{
}

//--------------------------------------------------------------------------------------------------------------
void Map::CollideActorsWithMap()
{
}