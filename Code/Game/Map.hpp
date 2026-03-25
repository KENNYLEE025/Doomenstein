#pragma once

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


class Map
{
public:
	Map() = delete;
	Map(Game* owner, MapDefinition* mapDefinition);
	~Map();

	void CreateTiles();
	void CreateGeometry();
	void AddGeometryForWall(const AABB3& bounds, const AABB2& UVs);
	void AddGeometryForFloor(const AABB3& bounds, const AABB2& UVs);
	void AddGeometryForCeiling(const AABB3& bounds, const AABB2& UVs);
	void CreateBuffers();

	// --------------------------------------------------------------------------------------------------------------
	// Bounds Check and Tiles Functions
	bool IsPositionInBounds(const Vec3& position) const;
	bool AreCoordsInBounds(int x, int y) const;
	const Tile* GetTile(int x, int y) const;

	// --------------------------------------------------------------------------------------------------------------
	// Map Updates
	void Update();
	void CollideActors();
	// void CollideActors(Actor* actorA, Actor* actorB);
	void CollideActorsWithMap();
	// void CollideActorsWithMap(Actor* actor);

	void Render() const;

	// --------------------------------------------------------------------------------------------------------------
	// Raycast Functions

public:
	Game* m_game = nullptr;

protected:
	MapDefinition* m_mapDefinition = nullptr;
	IntVec2 m_dimensions;

	std::vector<unsigned int> m_indexes;
	const Texture* m_texture = nullptr;
	Shader* m_shader = nullptr;
	VertexBuffer* m_vertexBuffer = nullptr;
	IndexBuffer* m_indexBuffer = nullptr;

	std::vector<Tile> m_tiles;
};