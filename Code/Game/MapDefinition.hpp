#pragma once

#include "Game/Game.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/Image.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Renderer/Shader.hpp"
#include "Engine/Core/XmlUtils.hpp"

#include <string>

//------------------------------------------------------------------------------------------------
class MapDefinition
{
public:
	MapDefinition() = default;
	MapDefinition(XmlElement const& element);
	~MapDefinition();

	std::string GetName() const;
	Shader* GetShader() const;
	Image GetImage() const;
	IntVec2 GetSpriteSheetCellCount() const;

protected:
	std::string m_name;
	Image m_image;
	Shader* m_shader				= nullptr;
	Texture* m_spriteSheetTexture	= nullptr;
	IntVec2 m_spriteSheetCellCount;

protected:
	static std::vector<MapDefinition*> s_definitions;
};