#include "Game/ActorDefinition.hpp"

#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/FileUtils.hpp"

#include <string>

std::vector<ActorDefinition*> ActorDefinition::s_definitions;

//------------------------------------------------------------------------------------------------------------------------------
ActorDefinition::~ActorDefinition()
{
}

//------------------------------------------------------------------------------------------------------------------------------
ActorDefinition::ActorDefinition(XmlElement const& element)
{
	
	ParseActorDefinitionAttributes(element);
	ParseCollision(element);
	ParsePhysics(element);
	ParseCamera(element);
	ParseAI(element);
	ParseVisuals(element);
	ParseActorSounds(element);
	ParseInventory(element);
}

//--------------------------------------------------------------------------------------------------------------
void ActorDefinition::ParseActorDefinitionAttributes(XmlElement const& element)
{
	m_name = ParseXmlAttribute(element, "name", "");
	m_isVisible = ParseXmlAttribute(element, "visible", false);
	m_health = ParseXmlAttribute(element, "health", 1);
	m_corpseLifetime = ParseXmlAttribute(element, "corpseLifetime", 0.f);
	m_faction = AssignFaction(element);
	m_canBePossessed = ParseXmlAttribute(element, "canBePossessed", false);
	m_canDieOnSpawn = ParseXmlAttribute(element, "dieOnSpawn", false);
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
	m_cameraFOVDegrees = ParseXmlAttribute(*cameraElement, "cameraFOV", 60.f);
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

//--------------------------------------------------------------------------------------------------------------
void ActorDefinition::ParseVisuals(XmlElement const& element)
{
	XmlElement const* visualElement = element.FirstChildElement("Visuals");
	if (visualElement == nullptr)
	{
		return;
	}
	
	m_actorSize = ParseXmlAttribute(*visualElement, "size", m_actorSize);
	m_actorPivot = ParseXmlAttribute(*visualElement, "pivot", m_actorPivot);
	
	std::string billboardTypeString = ParseXmlAttribute(*visualElement, "billboardType", "");
	m_billboardType = GetBillboardTypeByString(billboardTypeString);

	m_canRenderLit = ParseXmlAttribute(*visualElement, "renderLit", m_canRenderLit);
	m_canRenderRounded = ParseXmlAttribute(*visualElement, "renderRounded", m_canRenderRounded);

	std::string shaderPath = ParseXmlAttribute(*visualElement, "shader", "");
	if (shaderPath.empty() || shaderPath == "Default")
	{
		m_actorShader = nullptr;
	}
	else
	{
		std::string shaderSource;
		std::string shaderPathExtension = shaderPath + ".hlsl";

		int numBytesRead = FileUtils::FileReadToString(shaderSource, shaderPathExtension);
		GUARANTEE_OR_DIE(numBytesRead > 0, ("Failed to read shader source from [" + shaderPath + "]").c_str());

		m_actorShader = g_engine->m_renderer->CreateShader(shaderPath.c_str(), shaderSource.c_str(), Vertex_PCUTBN);
		GUARANTEE_OR_DIE(m_actorShader != nullptr, ("Failed to create shader [" + shaderPath + "]").c_str());
	}

	std::string spriteSheetPath = ParseXmlAttribute(*visualElement, "spriteSheet", "");
	GUARANTEE_OR_DIE(!spriteSheetPath.empty(), "MapDefinition sprite sheet texture path was empty");
	m_cellCount = ParseXmlAttribute(*visualElement, "cellCount", m_cellCount);
	Texture* spriteTexture = g_engine->m_renderer->CreateOrGetTextureFromFile(spriteSheetPath.c_str());
	m_actorSpriteSheet = new SpriteSheet(*spriteTexture, m_cellCount);

	ParseAnimationGroups(*visualElement);
}

//--------------------------------------------------------------------------------------------------------------
void ActorDefinition::ParseAnimationGroups(XmlElement const& element)
{
	XmlElement const* animationGroupElement = element.FirstChildElement("AnimationGroup");

	while (animationGroupElement != nullptr)
	{
		ParseEachAnimationGroup(*animationGroupElement);
		animationGroupElement = animationGroupElement->NextSiblingElement("AnimationGroup");
	}
}

//--------------------------------------------------------------------------------------------------------------
void ActorDefinition::ParseEachAnimationGroup(XmlElement const& element)
{
	ActorAnimationGroup animationGroup;

	std::string animationName = ParseXmlAttribute(element, "name", "");
	animationGroup.m_actorState = GetActorStateFromString(animationName);
	animationGroup.m_canScaleBySpeed = ParseXmlAttribute(element, "scaleBySpeed", false);
	animationGroup.m_secondsPerFrame = ParseXmlAttribute(element, "secondsPerFrame", 0.1f);

	std::string playbackModeString = ParseXmlAttribute(element, "playbackMode", "Once");
	animationGroup.m_playbackType = GetPlaybackTypeFromString(playbackModeString);

	XmlElement const* directionElement = element.FirstChildElement("Direction");
	while (directionElement != nullptr)
	{
		
		animationGroup.m_directions.push_back(ParseDirection(*directionElement));
		directionElement = directionElement->NextSiblingElement("Direction");
	}

	m_animationGroups.push_back(animationGroup);
}

//------------------------------------------------------------------------------------------------------------------------------
ActorAnimationDirection ActorDefinition::ParseDirection(XmlElement const& directionElement)
{
	ActorAnimationDirection direction;

	direction.m_facingVector = ParseXmlAttribute(directionElement, "vector", Vec3::ZERO);

	XmlElement const* animationElement = directionElement.FirstChildElement("Animation");
	if (animationElement != nullptr)
	{
		direction.m_startFrame = ParseXmlAttribute(*animationElement, "startFrame", 0);
		direction.m_endFrame = ParseXmlAttribute(*animationElement, "endFrame", 0);
	}

	return direction;
}

//------------------------------------------------------------------------------------------------------------------------------
void ActorDefinition::ParseActorSounds(XmlElement const& element)
{
	XmlElement const* soundsElement = element.FirstChildElement("Sounds");
	if (soundsElement == nullptr)
	{
		return;
	}

	XmlElement const* soundElement = soundsElement->FirstChildElement("Sound");
	while (soundElement != nullptr)
	{
		ActorSoundDefinition soundDef;

		soundDef.m_soundName = ParseXmlAttribute(*soundElement, "sound", "");
		soundDef.m_soundPath = ParseXmlAttribute(*soundElement, "name", "");

		if (!soundDef.m_soundName.empty() && !soundDef.m_soundPath.empty())
		{
			soundDef.m_soundID = g_engine->m_audio->CreateOrGetSound(soundDef.m_soundPath, THREE_DIMENSIONAL);
			m_sounds.push_back(soundDef);
		}

		soundElement = soundElement->NextSiblingElement("Sound");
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

//------------------------------------------------------------------------------------------------------------------------------
BillboardType ActorDefinition::GetBillboardTypeByString(std::string billboardType) const
{
	if (billboardType == "WorldUpFacing")	return BillboardType::WORLD_UP_FACING;
	if (billboardType == "WorldUpOpposing") return BillboardType::WORLD_UP_OPPOSING;
	if (billboardType == "FullFacing")		return BillboardType::FULL_FACING;
	if (billboardType == "FullOpposing")	return BillboardType::FULL_OPPOSING;

	return BillboardType::NONE;
}

//------------------------------------------------------------------------------------------------------------------------------
ActorState ActorDefinition::GetActorStateFromString(std::string actorState) const
{
	if (actorState == "Walk")	return ActorState::WALK;
	if (actorState == "Attack")	return ActorState::ATTACK;
	if (actorState == "Hurt")	return ActorState::HURT;
	if (actorState == "Death")	return ActorState::DEATH;
	if (actorState == "Idle")	return ActorState::IDLE;
	
	return ActorState::IDLE;
}

//------------------------------------------------------------------------------------------------------------------------------
SpriteAnimPlaybackType ActorDefinition::GetPlaybackTypeFromString(std::string playbackMode) const
{
	if (playbackMode == "Loop")		return SpriteAnimPlaybackType::LOOP;
	if (playbackMode == "Once")		return SpriteAnimPlaybackType::ONCE;
	if (playbackMode == "PingPong")	return SpriteAnimPlaybackType::PINGPONG;

	return SpriteAnimPlaybackType::ONCE;
}

//------------------------------------------------------------------------------------------------------------------------------
SoundID ActorDefinition::GetSoundByName(std::string const& name) const
{
	for (ActorSoundDefinition const& sound : m_sounds)
	{
		if (sound.m_soundName == name)
		{
			return sound.m_soundID;
		}
	}
	return MISSING_SOUND_ID;
}