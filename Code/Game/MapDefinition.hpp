#pragma once

#include "Game/Game.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/Image.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Renderer/Shader.hpp"
#include "Engine/Renderer/Texture.hpp"
#include "Engine/Core/XmlUtils.hpp"

#include <string>

class SpawnInfo;

//------------------------------------------------------------------------------------------------
class MapDefinition
{
public:
	MapDefinition() = default;
	MapDefinition(XmlElement const& element);
	~MapDefinition();

	void			ParseSpawnInfo(XmlElement const& element);

	std::string		GetName() const;
	Shader*			GetShader() const;
	Image const&	GetImage() const;
	IntVec2			GetSpriteSheetCellCount() const;
	Texture*		GetSpriteSheetTexture() const;
	
	bool			HasHeightImage() const;
	Image const&	GetHeightImage() const;

	std::vector<SpawnInfo> const& GetSpawnInfos() const;

public:
	static void InitializeMapDefinitions(char const* xmlFilePath);
	static MapDefinition* GetByName(std::string const& name);

protected:
	std::string m_name;
	Image m_image;
	Shader* m_shader				= nullptr;
	Texture* m_spriteSheetTexture	= nullptr;
	IntVec2 m_spriteSheetCellCount;
	std::vector<SpawnInfo> m_spawnInfos;

	Image m_heightImage;
	bool m_hasHeightImage = false;

protected:
	static std::vector<MapDefinition*> s_definitions;
};