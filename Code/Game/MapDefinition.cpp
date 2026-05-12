#include "Game/MapDefinition.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/FileUtils.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"

std::vector<MapDefinition*> MapDefinition::s_definitions;


//--------------------------------------------------------------------------------------------------------------
MapDefinition::MapDefinition(XmlElement const& element)
{
	m_name = ParseXmlAttribute(element, "name", m_name);
	std::string imagePath = ParseXmlAttribute(element, "image", "");
	std::string heightImagePath = ParseXmlAttribute(element, "heightImage", "");
	std::string shaderPath = ParseXmlAttribute(element, "shader", "");
	std::string spriteSheetPath  = ParseXmlAttribute(element, "spriteSheetTexture", "");


	m_spriteSheetCellCount = ParseXmlAttribute(element, "spriteSheetCellCount", IntVec2::ZERO);

	GUARANTEE_OR_DIE(!imagePath.empty(), ("MapDefinition [" + m_name + "] missing image path").c_str());	
	GUARANTEE_OR_DIE(!shaderPath.empty(), ("MapDefinition [" + m_name + "] missing shader path").c_str()); 
	GUARANTEE_OR_DIE(!spriteSheetPath.empty(), "MapDefinition sprite sheet texture path was empty");
	GUARANTEE_OR_DIE(m_spriteSheetCellCount.x > 0 && m_spriteSheetCellCount.y > 0, "Invalid spriteSheetCellCount");
	
	m_image = Image(imagePath.c_str());
	IntVec2 imageDimensions = m_image.GetDimensions();
	GUARANTEE_OR_DIE(imageDimensions.x > 0 && imageDimensions.y > 0, Stringf("Failed to load map image [%s]", imagePath.c_str()));

	if (!heightImagePath.empty())
	{
		m_heightImage = Image(heightImagePath.c_str());
		m_hasHeightImage = true;

		IntVec2 heightImageDimensions = m_heightImage.GetDimensions();

		GUARANTEE_OR_DIE(
			heightImageDimensions.x > 0 && heightImageDimensions.y > 0,
			Stringf("Failed to load map height image [%s]", heightImagePath.c_str())
		);

		if (heightImageDimensions != imageDimensions)
		{
			ERROR_AND_DIE(Stringf(
				"Map height image dimensions and original image dimensions are different\n"
				"Height Dimensions: (%i x %i), Image Dimensions: (%i x %i)",
				heightImageDimensions.x, heightImageDimensions.y, imageDimensions.x, imageDimensions.y
			));
		}
	}


	std::string shaderSource;
	std::string shaderPathExtension = shaderPath + ".hlsl";

	int numBytesRead = FileUtils::FileReadToString(shaderSource, shaderPathExtension);
	GUARANTEE_OR_DIE(numBytesRead > 0, ("Failed to read shader source from [" + shaderPath + "]").c_str());

	m_shader = g_engine->m_renderer->CreateShader(shaderPath.c_str(), shaderSource.c_str(), VertexType::Vertex_PCUTBN);
	GUARANTEE_OR_DIE(m_shader != nullptr, ("Failed to create shader [" + shaderPath + "]").c_str());

	m_spriteSheetTexture = g_engine->m_renderer->CreateOrGetTextureFromFile(spriteSheetPath.c_str());

	ParseSpawnInfo(element);
}

//--------------------------------------------------------------------------------------------------------------
MapDefinition::~MapDefinition()
{
}

//-----------------------------------------------------------------------------------------------
Image const& MapDefinition::GetImage() const
{
	return m_image;
}

//-----------------------------------------------------------------------------------------------
IntVec2 MapDefinition::GetSpriteSheetCellCount() const
{
	return m_spriteSheetCellCount;
}

//-----------------------------------------------------------------------------------------------
Texture* MapDefinition::GetSpriteSheetTexture() const
{
	return m_spriteSheetTexture;
}

//-----------------------------------------------------------------------------------------------
bool MapDefinition::HasHeightImage() const
{
	return m_hasHeightImage;
}

//-----------------------------------------------------------------------------------------------
Image const& MapDefinition::GetHeightImage() const
{
	return m_heightImage;
}

//-----------------------------------------------------------------------------------------------
std::vector<SpawnInfo> const& MapDefinition::GetSpawnInfos() const
{
	return m_spawnInfos;
}

//-----------------------------------------------------------------------------------------------
void MapDefinition::InitializeMapDefinitions(char const* xmlFilePath)
{
	XmlDocument doc;
	doc.LoadFile(xmlFilePath);

	XmlElement const* root = doc.RootElement();
	GUARANTEE_OR_DIE(root != nullptr, "Unable to load MapDefinitions.xml");

	XmlElement const* element = root->FirstChildElement("MapDefinition");
	while (element != nullptr)
	{
		MapDefinition* definition = new MapDefinition(*element);
		s_definitions.push_back(definition);
		element = element->NextSiblingElement("MapDefinition");
	}
}

//-----------------------------------------------------------------------------------------------
MapDefinition* MapDefinition::GetByName(std::string const& name)
{
	for (int definitionIndex = 0; definitionIndex < (int)s_definitions.size(); definitionIndex++)
	{
		MapDefinition* definition = s_definitions[definitionIndex];
		if (definition != nullptr && definition->m_name == name)
		{
			return definition;
		}
	}

	return nullptr;
}

//-----------------------------------------------------------------------------------------------
void MapDefinition::ParseSpawnInfo(XmlElement const& element)
{
	XmlElement const* spawnInfosElement = element.FirstChildElement("SpawnInfos");
	if (spawnInfosElement == nullptr)
	{
		return;
	}

	XmlElement const* spawnElement = spawnInfosElement->FirstChildElement("SpawnInfo");
	while (spawnElement != nullptr)
	{
		m_spawnInfos.emplace_back(*spawnElement);
		spawnElement = spawnElement->NextSiblingElement("SpawnInfo");
	}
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