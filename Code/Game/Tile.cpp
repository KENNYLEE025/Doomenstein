#include "Tile.hpp"

//-------------------------------------------------------------------------
Tile::Tile(IntVec2 tileCoords, TileDefinition* tileDefinition)
	: m_tileCoords(tileCoords)
	, m_tileDefinition(tileDefinition)
{
}

//-------------------------------------------------------------------------
Tile::~Tile()
{
}

//-------------------------------------------------------------------------
bool Tile::IsSolid() const
{
	if (m_columnHeight > 0)
	{
		return true;
	}

	if (m_tileDefinition)
	{
		return m_tileDefinition->m_isSolid;
	}

	return false;
}

//-------------------------------------------------------------------------
bool Tile::HasBlockAtHeight(int z) const
{
	if (z < 0)	return false;
	return z < m_columnHeight;
}