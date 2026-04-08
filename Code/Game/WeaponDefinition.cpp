#include "Game/WeaponDefinition.hpp"
#include "Game/ActorDefinition.hpp"

#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/NamedStrings.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Math/FloatRange.hpp"

std::vector<WeaponDefinition*> WeaponDefinition::s_definitions;

//--------------------------------------------------------------------------------------------------------------
WeaponDefinition::WeaponDefinition(XmlElement const& element)
{
	m_weaponName = ParseXmlAttribute(element, "name", "");
	m_refireRate = ParseXmlAttribute(element, "refireTime", 0.f);
	ParseRayGun(element);
	ParseProjectile(element);
	ParseMelee(element);
}

//--------------------------------------------------------------------------------------------------------------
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

//--------------------------------------------------------------------------------------------------------------
void WeaponDefinition::ParseProjectile(XmlElement const& element)
{
	m_projectileCount = ParseXmlAttribute(element, "projectileCount", 0);
	m_projectileCone = ParseXmlAttribute(element, "projectileCone", 0.f);
	m_projectileSpeed = ParseXmlAttribute(element, "projectileSpeed", 0.f);
	m_projectileActorName = ParseXmlAttribute(element, "projectileActor", "");
	m_projectileActor = nullptr;
}

//--------------------------------------------------------------------------------------------------------------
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

//--------------------------------------------------------------------------------------------------------------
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

//--------------------------------------------------------------------------------------------------------------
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

//--------------------------------------------------------------------------------------------------------------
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
