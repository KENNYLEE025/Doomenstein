#include "Game/ActorDefinition.hpp"

#include "Engine/Core/ErrorWarningAssert.hpp"

std::vector<ActorDefinition*> ActorDefinition::s_definitions;

//------------------------------------------------------------------------------------------------------------------------------
ActorDefinition::~ActorDefinition()
{
}

//------------------------------------------------------------------------------------------------------------------------------
ActorDefinition::ActorDefinition(XmlElement const& element)
{
	// ---------------------------------------------------------------------------------------------------------------------------------------
	// Base stats
	m_name = ParseXmlAttribute(element, "name", "");	
	m_isVisible = ParseXmlAttribute(element, "visible", false);
	m_health = ParseXmlAttribute(element, "health", 1);
	m_corpseLifetime = ParseXmlAttribute(element, "corpseLifetime", 0.f);
	m_faction = AssignFaction(element);
	m_canBePossessed = ParseXmlAttribute(element, "canBePossessed", false);

	ParseCollision(element);
	ParsePhysics(element);
	ParseCamera(element);
	ParseAI(element);
	ParseInventory(element);
}

//------------------------------------------------------------------------------------------------------------------------------
Faction ActorDefinition::AssignFaction(XmlElement const& element)
{
	std::string faction = ParseXmlAttribute(element, "faction", "Neutral");
	for (char& character : faction)
	{
		character = static_cast<unsigned char>(std::toupper(character));
	}

	if (faction == "MARINE")		return MARINE;
	if (faction == "DEMON")			return DEMON;
	if (faction == "NEUTRAL")		return NEUTRAL;
	
	return NEUTRAL;
}

//--------------------------------------------------------------------------------------------------------------
void ActorDefinition::ParseCollision(XmlElement const& element)
{
	XmlElement const* collisionElement = element.FirstChildElement("Collision");
	if (collisionElement == nullptr)
	{
		return;
	}

	m_physicsRadius = ParseXmlAttribute(*collisionElement, "radius", 0.f);
	m_physicsHeight = ParseXmlAttribute(*collisionElement, "height", 0.f);
	m_canCollideWithWorld = ParseXmlAttribute(*collisionElement, "collidesWithWorld", false);
	m_canCollideWithActors = ParseXmlAttribute(*collisionElement, "collidesWithActors", false);
	m_canDieOnCollision = ParseXmlAttribute(*collisionElement, "dieOnCollide", false);

	std::string damageText = ParseXmlAttribute(*collisionElement, "damageOnCollide", "");
	Strings damageRange = SplitStringOnDelimiter(damageText, '~');
	float minDamage = 0.f;
	float maxDamage = 0.f;
	if (damageRange.size() == 2)
	{
		minDamage = (float)atof(damageRange[0].c_str());
		maxDamage = (float)atof(damageRange[1].c_str());
	}
	m_damageOnCollision = FloatRange(minDamage, maxDamage);

	m_impulseOnCollision = ParseXmlAttribute(*collisionElement, "impulseOnCollide", 0.f);
}

//--------------------------------------------------------------------------------------------------------------
void ActorDefinition::ParsePhysics(XmlElement const& element)
{
	XmlElement const* physicsElement = element.FirstChildElement("Physics");
	if (physicsElement == nullptr)
	{
		return;
	}

	m_isPhysicsSimulated = ParseXmlAttribute(*physicsElement, "simulated", false);
	m_isFlying = ParseXmlAttribute(*physicsElement, "flying", false);
	m_walkSpeed = ParseXmlAttribute(*physicsElement, "walkSpeed", 0.f);
	m_runSpeed = ParseXmlAttribute(*physicsElement, "runSpeed", 0.f);
	m_drag = ParseXmlAttribute(*physicsElement, "drag", 0.f);
	m_turnSpeed = ParseXmlAttribute(*physicsElement, "turnSpeed", 0.f);
}

//--------------------------------------------------------------------------------------------------------------
void ActorDefinition::ParseCamera(XmlElement const& element)
{
	XmlElement const* cameraElement = element.FirstChildElement("Camera");
	if (cameraElement == nullptr)
	{
		return;
	}

	m_eyeHeight = ParseXmlAttribute(*cameraElement, "eyeHeight", 0.f);
	m_cameraFOVDegrees = ParseXmlAttribute(*cameraElement, "cameraFOV",
		ParseXmlAttribute(*cameraElement, "cameraFOVDegrees", 60.f));
}

//--------------------------------------------------------------------------------------------------------------
void ActorDefinition::ParseAI(XmlElement const& element)
{
	XmlElement const* aiElement = element.FirstChildElement("AI");
	if (aiElement == nullptr)
	{
		return;
	}

	m_isAIEnabled = ParseXmlAttribute(*aiElement, "aiEnabled", false);
	m_sightRadius = ParseXmlAttribute(*aiElement, "sightRadius", 0.f);
	m_sightAngle = ParseXmlAttribute(*aiElement, "sightAngle", 0.f);
}

//--------------------------------------------------------------------------------------------------------------
void ActorDefinition::ParseInventory(XmlElement const& element)
{
	XmlElement const* inventoryElement = element.FirstChildElement("Inventory");
	if (inventoryElement == nullptr)
	{
		return;
	}

	XmlElement const* weaponElement = inventoryElement->FirstChildElement("Weapon");
	while (weaponElement != nullptr)
	{
		std::string weaponName = ParseXmlAttribute(*weaponElement, "name", "");
		if (!weaponName.empty())
		{
			m_weaponNames.push_back(weaponName);
		}

		weaponElement = weaponElement->NextSiblingElement("Weapon");
	}
}


//------------------------------------------------------------------------------------------------------------------------------
void ActorDefinition::InitializeDefinitions(char const* xmlFilePath)
{
	XmlDocument doc;
	doc.LoadFile(xmlFilePath);

	XmlElement const* root = doc.RootElement();
	GUARANTEE_OR_DIE(root != nullptr, "Unable to load ActorDefinition.xml");

	XmlElement const* element = root->FirstChildElement("ActorDefinition");
	while (element != nullptr)
	{
		ActorDefinition* definition = new ActorDefinition(*element);
		s_definitions.push_back(definition);
		element = element->NextSiblingElement("ActorDefinition");
	}
}

//------------------------------------------------------------------------------------------------------------------------------
ActorDefinition* ActorDefinition::GetByName(const std::string& name)
{
	for (int index = 0; index < static_cast<int>(s_definitions.size()); index++)
	{
		if (s_definitions[index] && s_definitions[index]->m_name == name)
		{
			return s_definitions[index];
		}
	}
	return nullptr;
}
