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
	if (m_tileDefinition)
	{
		return m_tileDefinition->m_isSolid;
	}
	return false;
}