#pragma once

#include "Game/TileDefinition.hpp"
#include "Engine/Math/IntVec2.hpp"

//-------------------------------------------------------------------------
class Tile
{
public:
	Tile() = default;
	Tile(IntVec2 tileCoords, TileDefinition* definition);
	~Tile();

	bool IsSolid() const;
	bool HasBlockAtHeight(int z) const;

public:
	IntVec2				m_tileCoords;
	TileDefinition*		m_tileDefinition = nullptr;

	int		m_columnHeight = 0;	// Walkable floor, 
	bool	m_hasCeiling = true;
};