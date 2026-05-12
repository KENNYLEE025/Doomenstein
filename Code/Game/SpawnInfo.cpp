#include "Game/SpawnInfo.hpp"

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
SpawnInfo::~SpawnInfo()
{
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
SpawnInfo::SpawnInfo(XmlElement const& element)
{
	m_actorName = ParseXmlAttribute(element, "actor", "");
	m_position = ParseXmlAttribute(element, "position", Vec3::ZERO);
	m_orientation = ParseXmlAttribute(element, "orientation", EulerAngles());
	m_velocity = ParseXmlAttribute(element, "velocity", Vec3::ZERO);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void SpawnInfo::ResolveActorDefinition()
{
	m_definition = ActorDefinition::GetByName(m_actorName);
}
