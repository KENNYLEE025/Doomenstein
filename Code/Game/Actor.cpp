
#include "Game/Actor.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/Mat44.hpp"
#include "Engine/Renderer/DebugRenderer.hpp"

#include <Vector>
#include "Engine/Core/Engine.hpp"

//-------------------------------------------------------------------------
Actor::Actor(Map* owner)
	: m_map(owner)
{
}

//-------------------------------------------------------------------------
Actor::~Actor()
{
}

//-------------------------------------------------------------------------
void Actor::Update([[maybe_unused]] float deltaSeconds)
{

}

//-------------------------------------------------------------------------
void Actor::Render() const
{
	std::vector<Vertex> solidVerts;
	std::vector<Vertex> wireVerts;

	Vec3 bottom = m_position;
	Vec3 top = m_position + Vec3(0.f, 0.f, m_physicsHeight);

	// lighter color for wireframe
	Rgba8 lighterColor = m_actorColor;
	lighterColor.r = (unsigned char)GetClamped((int)lighterColor.r + 80, 0, 255);
	lighterColor.g = (unsigned char)GetClamped((int)lighterColor.g + 80, 0, 255);
	lighterColor.b = (unsigned char)GetClamped((int)lighterColor.b + 80, 0, 255);

	AddVertsForCylinder3D(solidVerts, bottom, top, m_physicsRadius, Rgba8::BLUE);
	DebugAddWorldWireCylinder(bottom, top, m_physicsRadius, -1.f, Rgba8::BLUE, Rgba8::BLUE, DebugRenderMode::USE_DEPTH);

	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->BindShader(nullptr);

	g_engine->m_renderer->DrawVertexArray((int)solidVerts.size(), solidVerts.data());
	g_engine->m_renderer->DrawVertexArray((int)wireVerts.size(), wireVerts.data());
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
bool Actor::GetIsStatic() const
{ 
	return m_isStatic;
}