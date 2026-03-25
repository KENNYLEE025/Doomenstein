#include "Game/MapDefinition.hpp"

#include "Engine/Core/Engine.hpp"

std::vector<MapDefinition*> MapDefinition::s_definitions;


//--------------------------------------------------------------------------------------------------------------
MapDefinition::MapDefinition(XmlElement const& element)
{
	m_name = ParseXmlAttribute(element, "name", m_name);
	std::string imagePath = ParseXmlAttribute(element, "image", "");
	std::string shaderPath = ParseXmlAttribute(element, "shader", "");
	std::string spriteSheetPath  = ParseXmlAttribute(element, "spriteSheet", "");
	m_spriteSheetCellCount = ParseXmlAttribute(element, "spriteSheetCellCount", IntVec2::ZERO);

	m_image = Image(imagePath.c_str());
	
	// TODO: Verify
	m_shader = g_engine->m_renderer->CreateShader(shaderPath.c_str(), nullptr);
	m_spriteSheetTexture = g_engine->m_renderer->CreateOrGetTextureFromFile(spriteSheetPath.c_str());

}

//--------------------------------------------------------------------------------------------------------------
MapDefinition::~MapDefinition()
{
}

//-----------------------------------------------------------------------------------------------
Image MapDefinition::GetImage() const
{
	return m_image;
}

//-----------------------------------------------------------------------------------------------
IntVec2 MapDefinition::GetSpriteSheetCellCount() const
{
	return m_spriteSheetCellCount;
}

//-----------------------------------------------------------------------------------------------
std::string MapDefinition::GetName() const
{
	return m_name;
}

//-----------------------------------------------------------------------------------------------
Shader* MapDefinition::GetShader() const
{
	return m_shader;
}
