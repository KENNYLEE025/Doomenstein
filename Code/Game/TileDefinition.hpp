#pragma once

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Math/IntVec2.hpp"

#include <map>

//-------------------------------------------------------------------------
class TileDefinition
{
public:
	TileDefinition() = default;
	TileDefinition(XmlElement const& element);

	void ImportTileDefinitionFromXML(XmlElement const& element);
	
	// Helper functions
	std::string GetBlockByName(std::string name) const;
	int			GetBlockByID(int blockID)	const;


public:
	static void InitializeTileDefinitions(char const* xmlFilePath);

public:
	static std::map<std::string, TileDefinition*> s_tileDefinitions;

	std::string m_name;
	bool		m_isSolid		= false;
	Rgba8		m_color;
	IntVec2		m_floorCoords;
	IntVec2		m_ceilingCoords;
	IntVec2		m_wallCoords;
};