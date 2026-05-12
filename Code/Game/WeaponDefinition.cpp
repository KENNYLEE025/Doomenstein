#include "Game/WeaponDefinition.hpp"
#include "Game/ActorDefinition.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/FileUtils.hpp"
#include "Engine/Renderer/Shader.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Math/FloatRange.hpp"

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
std::vector<WeaponDefinition*> WeaponDefinition::s_definitions;

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
WeaponDefinition::WeaponDefinition(XmlElement const& element)
{
	m_weaponName = ParseXmlAttribute(element, "name", "");
	m_refireRate = ParseXmlAttribute(element, "refireTime", 0.f);
	ParseRayGun(element);
	ParseProjectile(element);
	ParseMelee(element);
	ParseHUD(element);
	ParseSounds(element);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void WeaponDefinition::ParseRayGun(XmlElement const& element)
{
	m_rayCount = ParseXmlAttribute(element, "rayCount", 0);
	m_rayCone = ParseXmlAttribute(element, "rayCone", 0.f);
	m_rayRange = ParseXmlAttribute(element, "rayRange", 0.f);

	m_rayDamage = FloatRange::ZERO_TO_ONE;
	std::string rayDamageText = ParseXmlAttribute(element, "rayDamage", "");
	Strings rayDamageRange = SplitStringOnDelimiter(rayDamageText, '~');

	float minDamage = 0.f;
	float maxDamage = 0.f;
	if (rayDamageRange.size() == 2)
	{
		minDamage = (float)(atof(rayDamageRange[0].c_str()));
		maxDamage = (float)(atof(rayDamageRange[1].c_str()));
	}
	
	m_rayDamage = FloatRange(minDamage, maxDamage);
	m_rayImpulse = ParseXmlAttribute(element, "rayImpulse", 0.f);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void WeaponDefinition::ParseProjectile(XmlElement const& element)
{
	m_projectileCount = ParseXmlAttribute(element, "projectileCount", 0);
	m_projectileCone = ParseXmlAttribute(element, "projectileCone", 0.f);
	m_projectileSpeed = ParseXmlAttribute(element, "projectileSpeed", 0.f);
	m_projectileActorName = ParseXmlAttribute(element, "projectileActor", "");
	m_projectileActor = nullptr;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void WeaponDefinition::ParseMelee(XmlElement const& element)
{
	m_meleeCount = ParseXmlAttribute(element, "meleeCount", 0);
	m_meleeRange = ParseXmlAttribute(element, "meleeRange", 0.f);
	m_meleeArc = ParseXmlAttribute(element, "meleeArc", 0.f);

	m_meleeDamage = FloatRange::ZERO_TO_ONE;
	std::string meleeDamageText = ParseXmlAttribute(element, "meleeDamage", "");
	Strings meleeDamageRange = SplitStringOnDelimiter(meleeDamageText, '~');
	
	float minDamage = 0.f;
	float maxDamage = 0.f;

	if (meleeDamageRange.size() == 2)
	{
		minDamage = (float)(atof(meleeDamageRange[0].c_str()));
		maxDamage = (float)(atof(meleeDamageRange[1].c_str()));
	}

	m_meleeDamage = FloatRange(minDamage, maxDamage);
	m_meleeImpulse = ParseXmlAttribute(element, "meleeImpulse", 0.f);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void WeaponDefinition::ParseSounds(XmlElement const& element)
{
	XmlElement const* soundsElement = element.FirstChildElement("Sounds");
	if (soundsElement == nullptr)
	{
		return;
	}

	XmlElement const* soundElement = soundsElement->FirstChildElement("Sound");
	while (soundElement != nullptr)
	{
		std::string soundType = ParseXmlAttribute(*soundElement, "sound", "");
		std::string soundPath = ParseXmlAttribute(*soundElement, "name", "");

		if (soundType == "Fire")
		{
			m_fireSound = g_engine->m_audio->CreateOrGetSound(soundPath, THREE_DIMENSIONAL);
		}

		soundElement = soundElement->NextSiblingElement("Sound");
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void WeaponDefinition::ParseHUD(XmlElement const& element)
{
	XmlElement const* hudElement = element.FirstChildElement("HUD");
	if (hudElement == nullptr)
	{
		return;
	}

	// Shader loading can be added later once you decide file-path format.
	std::string shaderPath = ParseXmlAttribute(*hudElement, "shader", "Default");

	if (shaderPath.empty() || shaderPath == "Default")
	{
		m_hudShader = nullptr;
	}
	else
	{
		std::string shaderSource;
		std::string shaderPathExtension = shaderPath + ".hlsl";

		int numBytesRead = FileUtils::FileReadToString(shaderSource, shaderPathExtension);
		GUARANTEE_OR_DIE(numBytesRead > 0, ("Failed to read HUD shader: " + shaderPathExtension).c_str());

		m_hudShader = g_engine->m_renderer->CreateShader(shaderPath.c_str(), shaderSource.c_str(), Vertex_PCU);
	}

	std::string baseTexturePath = ParseXmlAttribute(*hudElement, "baseTexture", "");
	if (!baseTexturePath.empty())
	{
		m_baseTexture = g_engine->m_renderer->CreateOrGetTextureFromFile(baseTexturePath.c_str());
	}

	std::string reticleTexturePath = ParseXmlAttribute(*hudElement, "reticleTexture", "");
	if (!reticleTexturePath.empty())
	{
		m_reticleTexture = g_engine->m_renderer->CreateOrGetTextureFromFile(reticleTexturePath.c_str());
	}

	m_reticleSize = ParseXmlAttribute(*hudElement, "reticleSize", Vec2(16.f, 16.f));
	m_spriteSize = ParseXmlAttribute(*hudElement, "spriteSize", Vec2(256.f, 256.f));
	m_spritePivot = ParseXmlAttribute(*hudElement, "spritePivot", Vec2(0.5f, 0.f));

	XmlElement const* animElement = hudElement->FirstChildElement("Animation");
	while (animElement != nullptr)
	{
		WeaponAnimationData anim;

		std::string animName = ParseXmlAttribute(*animElement, "name", "Idle");
		anim.m_state = (animName == "Attack") ? WEAPON_ATTACK : WEAPON_IDLE;

		// Leave shader null for now unless you implement shader file loading.
		anim.m_shader = nullptr;

		std::string spriteSheetPath = ParseXmlAttribute(*animElement, "spriteSheet", "");
		if (!spriteSheetPath.empty())
		{
			anim.m_texture = g_engine->m_renderer->CreateOrGetTextureFromFile(spriteSheetPath.c_str());
		}

		anim.m_cellCount = ParseXmlAttribute(*animElement, "cellCount", IntVec2(1, 1));
		anim.m_secondsPerFrame = ParseXmlAttribute(*animElement, "secondsPerFrame", 0.1f);
		anim.m_startFrame = ParseXmlAttribute(*animElement, "startFrame", 0);
		anim.m_endFrame = ParseXmlAttribute(*animElement, "endFrame", 0);

		if (anim.m_texture != nullptr)
		{
			anim.m_spriteSheet = new SpriteSheet(*anim.m_texture, anim.m_cellCount);

			SpriteAnimPlaybackType playbackType = (anim.m_state == WEAPON_IDLE)
				? SpriteAnimPlaybackType::LOOP
				: SpriteAnimPlaybackType::ONCE;

			anim.m_animationDefinition = new SpriteAnimDefinition(
				*anim.m_spriteSheet,
				anim.m_startFrame,
				anim.m_endFrame,
				anim.m_secondsPerFrame,
				playbackType
			);
		}

		m_animations.push_back(anim);
		animElement = animElement->NextSiblingElement("Animation");
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void WeaponDefinition::InitializeDefinitions(char const* xmlFilePath)
{
	XmlDocument doc;
	doc.LoadFile(xmlFilePath);

	XmlElement const* root = doc.RootElement();
	GUARANTEE_OR_DIE(root != nullptr, "Unable to load WeaponDefinitions.xml");

	XmlElement const* element = root->FirstChildElement("WeaponDefinition");
	while (element != nullptr)
	{
		WeaponDefinition* definition = new WeaponDefinition(*element);
		s_definitions.push_back(definition);
		element = element->NextSiblingElement("WeaponDefinition");
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
const WeaponDefinition* WeaponDefinition::GetByName(const std::string& name)
{
	for (int index = 0; index < static_cast<int>(s_definitions.size()); index++)
	{
		if (s_definitions[index]->m_weaponName == name)
		{
			return s_definitions[index];
		}
	}
	return nullptr;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void WeaponDefinition::ResolveReferences()
{
	for (WeaponDefinition * definition : s_definitions)
	{
		if (definition == nullptr)
		{
			continue;
		}

		if (!definition->m_projectileActorName.empty())
		{
			definition->m_projectileActor = ActorDefinition::GetByName(definition->m_projectileActorName);
			GUARANTEE_OR_DIE(definition->m_projectileActor != nullptr, "Missing projectile actor definition");
		}
	}
}
