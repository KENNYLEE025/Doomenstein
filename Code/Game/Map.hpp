#pragma once

#include "Game/Actor.hpp"
#include "Game/MapDefinition.hpp"
#include "Game/Tile.hpp"

#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Renderer/Texture.hpp"
#include "Engine/Renderer/Shader.hpp"
#include "Engine/Renderer/VertexBuffer.hpp"
#include "Engine/Renderer/IndexBuffer.hpp"

#include <vector>

class Game;

struct VertexPCUTBN;

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
class Map
{
public:
	Map() = delete;
	Map(Game* owner, MapDefinition* mapDefinition);
	~Map();

	// --------------------------------------------------------------------------------------------------------------
	// Map Creation Functions
	void CreateTiles();
	void CreateEachTile(Image const& mapImage, int x, int y);
	void CreateGeometry();
	void AddGeometryForWall(const AABB3& bounds, const AABB2& UVs);
	void AddGeometryForFloor(const AABB3& bounds, const AABB2& UVs);
	void AddGeometryForCeiling(const AABB3& bounds, const AABB2& UVs);
	
	// --------------------------------------------------------------------------------------------------------------
	// Tile Helper Functions
	IntVec2 GetTileCoordsFromIndex(int index) const;
	int		GetIndexFromTileCoords(IntVec2 tileCoords) const;
	Tile const* GetTile(int x, int y) const;
	AABB3	GetTileBounds(int x, int y) const;

	// --------------------------------------------------------------------------------------------------------------
	// Actors Creation Funcitons
	void CreateActors();

	// --------------------------------------------------------------------------------------------------------------
	// Buffer Creation Functions
	void CreateBuffers();

	// --------------------------------------------------------------------------------------------------------------
	// Bounds Check and Tiles Functions
	bool IsPositionInBounds(const Vec3& position) const;
	bool AreCoordsInBounds(int x, int y) const;

	// --------------------------------------------------------------------------------------------------------------
	// Map Updates
	void Update(float deltaSeconds);
	void CollideActors();
	void CollideActors(Actor* actorA, Actor* actorB);
	void CollideActorsWithMap();
	void CollideActorsWithMap(Actor* actor);

	void Render() const;

	// --------------------------------------------------------------------------------------------------------------
	// Raycast Functions

public:
	Game* m_game = nullptr;

	std::vector<Actor*> m_actors;

protected:
	MapDefinition*				m_mapDefinition = nullptr;
	IntVec2						m_dimensions;
	std::vector<unsigned int>	m_indexes;
	const Texture*				m_texture = nullptr;
	Shader*						m_shader = nullptr;
	VertexBuffer*				m_vertexBuffer = nullptr;
	IndexBuffer*				m_indexBuffer = nullptr;
	std::vector<Tile>			m_tiles;
	std::vector<VertexPCUTBN>	m_vertexes;

private:
	AABB2	GetUVsForSpriteCoords(IntVec2 const& spriteCoords) const;
	void	AddQuadToBuffers(Vec3 const& p0, Vec3 const& p1, Vec3 const& p2, Vec3 const& p3, AABB2 const& UVs);

	void AddNorthWall(AABB3 const& bounds, AABB2 const& UVs);
	void AddSouthWall(AABB3 const& bounds, AABB2 const& UVs);
	void AddEastWall(AABB3 const& bounds, AABB2 const& UVs);
	void AddWestWall(AABB3 const& bounds, AABB2 const& UVs);
};