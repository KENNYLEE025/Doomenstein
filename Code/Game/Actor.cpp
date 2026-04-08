
#include "Game/Actor.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/Mat44.hpp"
#include "Engine/Renderer/DebugRenderer.hpp"

#include <Vector>
#include "Engine/Core/Engine.hpp"

Actor::Actor()
{
	// Create all weapons in our actor definition, add them to our inventory, 
	// and set our equipped weapon to be the first one in the list. 
	// Create an AI controller if we are AI enabled. Create geometry if we are visible.
	ActorDefinition::InitializeDefinitions("Data/Definitions/ActorDefinitions.xml");

}

//-------------------------------------------------------------------------
Actor::Actor(Map* owner)
	: m_map(owner)
{
}

//-------------------------------------------------------------------------
Actor::Actor(Map* owner, float radius, float height, Vec3 position, EulerAngles orientation, Rgba8 color, bool isStatic)
	: m_map(owner)
	, m_position(position)
	, m_orientation(orientation)
	, m_actorColor(color)
	, m_isStatic(isStatic)
{
	m_actorDefinition = new ActorDefinition();
	m_actorDefinition->m_physicsRadius = radius;
	m_actorDefinition->m_physicsHeight = height;
}

//-------------------------------------------------------------------------
Actor::~Actor()
{
	delete m_actorDefinition;
	m_actorDefinition = nullptr;
}

//-------------------------------------------------------------------------
void Actor::Update([[maybe_unused]] float deltaSeconds)
{

}

void Actor::UpdatePhysics([[maybe_unused]] float deltaSeconds)
{

}

//-------------------------------------------------------------------------
void Actor::Render() const
{
	std::vector<Vertex> solidVerts;
	std::vector<Vertex> wireVerts;

	Vec3 bottom = m_position;
	Vec3 top = m_position + Vec3(0.f, 0.f, m_actorDefinition->m_physicsHeight);

	Rgba8 wireColor = m_actorColor;
	wireColor.r = (unsigned char)GetClamped((int)wireColor.r + 80, 0, 255);
	wireColor.g = (unsigned char)GetClamped((int)wireColor.g + 80, 0, 255);
	wireColor.b = (unsigned char)GetClamped((int)wireColor.b + 80, 0, 255);
	wireColor.a = 255;

	AddVertsForCylinder3D(solidVerts, bottom, top, m_actorDefinition->m_physicsRadius, m_actorColor);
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
	m_actorColor = color;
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
	return m_actorColor;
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