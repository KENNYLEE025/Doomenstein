#include "Game/TileDefinition.hpp"

#include "Engine/Core/ErrorWarningAssert.hpp"

std::map<std::string, TileDefinition*> TileDefinition::s_tileDefinitions;

//-------------------------------------------------------------------------
TileDefinition::TileDefinition(XmlElement const& element)
{
	ImportTileDefinitionFromXML(element);	
}

//-------------------------------------------------------------------------
void TileDefinition::ImportTileDefinitionFromXML(XmlElement const& element)
{
	m_name = ParseXmlAttribute(element, "name", m_name);
	m_isSolid = ParseXmlAttribute(element, "isSolid", m_isSolid);
	m_color = ParseXmlAttribute(element, "mapImagePixelColor", m_color);
	m_floorCoords = ParseXmlAttribute(element, "floorSpriteCoords", m_floorCoords);
	m_ceilingCoords = ParseXmlAttribute(element, "ceilingSpriteCoords", m_ceilingCoords);
	m_wallCoords = ParseXmlAttribute(element, "wallSpriteCoords", m_wallCoords);
}

//-------------------------------------------------------------------------
void TileDefinition::InitializeTileDefinitions(char const* xmlFilePath)
{
	XmlDocument doc;
	doc.LoadFile(xmlFilePath);

	XmlElement const* root = doc.RootElement();
	GUARANTEE_OR_DIE(root != nullptr, "Unable to load TileDefinitions.xml");

	XmlElement const* element = root->FirstChildElement("TileDefinition");
	while (element)
	{
		TileDefinition* definition = new TileDefinition(*element);
		s_tileDefinitions[definition->m_name] = definition;
		element = element->NextSiblingElement("TileDefinition");
	}
}