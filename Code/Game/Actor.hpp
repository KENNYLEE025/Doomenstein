#pragma once

class Map;

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Math/Vec3.hpp"

//-------------------------------------------------------------------------
class Actor
{
public:
	Actor() = delete;
	Actor(Map* owner);
	Actor(Map* owner, float radius, float height, Vec3 position, EulerAngles orientation = EulerAngles(0.f, 0.f, 0.f), Rgba8 color = Rgba8::WHITE, bool isStatic = true);
	~Actor();
	
	void Update(float deltaSeconds);
	void Render() const;
	Mat44 GetModelMatrix() const;

	void SetPosition(Vec3 position);
	void SetOrientation(EulerAngles orientation);
	void SetColor(Rgba8 color);
	void SetIsStatic(bool isStatic);

	Vec3 GetPosition() const;
	EulerAngles GetOrientation() const;
	Rgba8 GetColor() const;
	bool IsStatic() const;

	float getPhysicsRadius() const;
	float getPhysicsHeight() const;

public:
	Map* m_map = nullptr;

protected:
	Vec3		m_position;
	EulerAngles m_orientation;
	Rgba8		m_actorColor			= Rgba8::WHITE;
	Rgba8		m_debugCylinderColor;
	bool		m_isStatic				= false;

	float        m_physicsRadius		= 0.5f;
	float        m_physicsHeight		= 1.0f;
};