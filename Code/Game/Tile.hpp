#pragma once

#include "Game/Tile.hpp"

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

public:
	IntVec2				m_tileCoords;
	TileDefinition*		m_tileDefinition = nullptr;
};