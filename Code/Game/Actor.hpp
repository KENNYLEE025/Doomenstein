#pragma once

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Math/Vec3.hpp"

//-------------------------------------------------------------------------
class Actor
{
public:
	Actor();
	~Actor();

	void Update();
	void Render() const;
	Mat44 GetModelMatrix() const;

	void SetPosition(Vec3 position);
	void SetOrientation(EulerAngles orientation);
	void SetColor(Rgba8 color);
	void SetIsStatic(bool isStatic);

	Vec3 GetPosition() const;
	EulerAngles GetOrientation() const;
	Rgba8 GetColor() const;
	bool GetIsStatic() const;

protected:
	Vec3		m_position;
	EulerAngles m_orientation;
	Rgba8		m_actorColor;
	Rgba8		m_debugCylinderColor;
	bool		m_isStatic;

};