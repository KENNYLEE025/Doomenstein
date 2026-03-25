
#include "Game/Actor.hpp"
#include "Game/Game.hpp"

//-------------------------------------------------------------------------
Actor::Actor()
{
}

//-------------------------------------------------------------------------
Actor::~Actor()
{
}

//-------------------------------------------------------------------------
void Actor::Update()
{

}

//-------------------------------------------------------------------------
void Actor::Render() const
{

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