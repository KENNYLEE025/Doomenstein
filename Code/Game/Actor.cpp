
#include "Game/Actor.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/Mat44.hpp"
#include "Engine/Renderer/DebugRenderer.hpp"

#include <Vector>
#include "Engine/Core/Engine.hpp"

Actor::Actor()
{

}

//-------------------------------------------------------------------------
Actor::Actor(Map* owner)
	: m_map(owner)
{
}

//-------------------------------------------------------------------------
Actor::Actor(Map* owner, const SpawnInfo& spawnInfo)
	: m_map(owner)
{
	// Create all weapons in our actor definition, add them to our inventory, 
	// and set our equipped weapon to be the first one in the list. 
	// Create an AI controller if we are AI enabled. Create geometry if we are visible.
	m_position = spawnInfo.m_position;
	m_velocity = spawnInfo.m_velocity;
	m_orientation = spawnInfo.m_orientation;
	m_actorDefinition = spawnInfo.m_definition;

	GUARANTEE_OR_DIE(m_actorDefinition != nullptr, "Actor spawned with null definition");

	m_health = m_actorDefinition->m_health;

	for (std::string const& weaponName : m_actorDefinition->m_weaponNames)
	{
		WeaponDefinition const* weaponDef = WeaponDefinition::GetByName(weaponName);
		if (weaponDef == nullptr)
		{
			continue;
		}

		Weapon* weapon = new Weapon();
		weapon->m_weaponDefinition = const_cast<WeaponDefinition*>(weaponDef);
		m_weapons.push_back(weapon);
	}

	if (!m_weapons.empty())
	{
		m_activeWeapon = m_weapons[0];
	}

	m_isAlive = true;
	m_isDestroyed = false;

	AssignActorDebugColor();

	if (m_actorDefinition->m_isAIEnabled)
	{
		
	}
}

//-------------------------------------------------------------------------
Actor::~Actor()
{
	for (Weapon* weapon : m_weapons)
	{
		delete weapon;
	}
	m_weapons.clear();

	m_activeWeapon = nullptr;
	m_actorDefinition = nullptr;
}

void Actor::AssignActorDebugColor()
{
	if (m_actorDefinition->m_faction == DEMON)
	{
		m_debugActorColor = Rgba8::RED;
	}
	else if (m_actorDefinition->m_faction == MARINE)
	{
		m_debugActorColor = Rgba8::LIME;
	}
	else if (m_actorDefinition->m_faction == NEUTRAL)
	{
		m_debugActorColor = Rgba8::BLUE;
	}
	else
	{
		m_debugActorColor = Rgba8::WHITE;
	}
}

//-------------------------------------------------------------------------
void Actor::Update([[maybe_unused]] float deltaSeconds)
{
	
}

void Actor::Attack()
{
	if (!m_isAlive || m_activeWeapon == nullptr)	return;
	m_activeWeapon->FireWeapon();
}

//-------------------------------------------------------------------------
void Actor::TakeDamage(Actor* damagedBy, float amount)
{
	if (!m_isAlive)	return;

	m_health -= (int)amount;

	if (m_controller != nullptr)
	{
		m_controller->DamagedBy(damagedBy, amount);
	}
	if (m_health <= 0)
	{
		m_health = 0;
		m_isAlive = false;
		m_actorDefinition->m_corpseLifetime = 0.f;
		m_velocity = Vec3::ZERO;
		m_acceleration = Vec3::ZERO;
	}
}

//-------------------------------------------------------------------------
void Actor::AddForce(Vec3 const& force)
{
	m_acceleration += force;
}

//-------------------------------------------------------------------------
void Actor::AddImpulse(Vec3 const& impulse)
{
	m_velocity += impulse;
}

//-------------------------------------------------------------------------
void Actor::Render() const
{
	if (!m_actorDefinition->m_isVisible) return;

	std::vector<Vertex> solidVerts;
	std::vector<Vertex> wireVerts;

	Vec3 bottom = m_position;
	Vec3 top = m_position + Vec3(0.f, 0.f, m_actorDefinition->m_physicsHeight);

	
	Rgba8 wireColor = m_debugActorColor;
	wireColor.r = (unsigned char)GetClamped((int)wireColor.r + 120, 0, 255);
	wireColor.g = (unsigned char)GetClamped((int)wireColor.g + 120, 0, 255);
	wireColor.b = (unsigned char)GetClamped((int)wireColor.b + 120, 0, 255);
	wireColor.a = 255;

	AddVertsForCylinder3D(solidVerts, bottom, top, m_actorDefinition->m_physicsRadius, m_debugActorColor);
	AddVertsForCylinder3D(wireVerts, bottom, top, m_actorDefinition->m_physicsRadius, wireColor);

	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->SetBindings(nullptr, nullptr);
	g_engine->m_renderer->SetBlendMode(BlendMode::OPAQUE);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);

	g_engine->m_renderer->DrawVertexArray((int)solidVerts.size(), solidVerts.data());
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::WIREFRAME_CULL_NONE);

	g_engine->m_renderer->DrawVertexArray((int)wireVerts.size(), wireVerts.data());
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
}

//-------------------------------------------------------------------------
Mat44 Actor::GetModelMatrix() const
{
	Mat44 model = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
	model.SetTranslation3D(m_position);
	return model;
}

//-------------------------------------------------------------------------
void Actor::SetPosition(Vec3 position)
{
	m_position = position;
}

//-------------------------------------------------------------------------
void Actor::SetOrientation(EulerAngles orientation)
{
	m_orientation = orientation;
}

//-------------------------------------------------------------------------
void Actor::SetColor(Rgba8 color)
{
	m_debugActorColor = color;
}

//-------------------------------------------------------------------------
void Actor::SetIsStatic(bool isStatic)
{
	m_isStatic = isStatic;
}

//-------------------------------------------------------------------------
Vec3 Actor::GetPosition() const
{
	return m_position;
}

//-------------------------------------------------------------------------
EulerAngles Actor::GetOrientation() const
{
	return m_orientation;
}

//-------------------------------------------------------------------------
Rgba8 Actor::GetColor() const
{
	return m_debugActorColor;
}

//-------------------------------------------------------------------------
bool Actor::IsStatic() const
{ 
	return m_isStatic;
}

//-------------------------------------------------------------------------
float Actor::getPhysicsRadius() const
{
	return m_actorDefinition->m_physicsRadius;
}

//-------------------------------------------------------------------------
float Actor::getPhysicsHeight() const
{
	return m_actorDefinition->m_physicsHeight;
}

//-------------------------------------------------------------------------
void Actor::OnPossessed()
{
}

//-------------------------------------------------------------------------
void Actor::OnUnpossessed()
{
}

void Actor::MoveInDirection(Vec3 direction, float moveSpeed)
{

	if (!m_isAlive || m_actorDefinition == nullptr)	return;

	direction.z = 0.f;
	if (direction.GetLengthSquared() <= 0.f)	return;

	direction.GetNormalized();

	float forceMagnitude = moveSpeed * m_actorDefinition->m_drag;
	AddForce(direction * forceMagnitude);
}
