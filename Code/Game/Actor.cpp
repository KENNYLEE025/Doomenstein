#include "Game/Actor.hpp"

#include "Game/App.hpp"
#include "Game/Player.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/Mat44.hpp"

#include <Vector>

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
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
	m_owner = spawnInfo.m_owner;
	GUARANTEE_OR_DIE(m_actorDefinition != nullptr, "Actor spawned with null definition");
	m_health = m_actorDefinition->m_health;

	AssignWeaponsToActor();
	SetActorLiveState();
	AssignActorSpawnState();		// Blood splatter will override SetActorLiveStates()
	AssignActorDebugColor();
	AssignAIIfEnabled();
	SetActorSFXVolume();
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
Actor::~Actor()
{
	for (Weapon* weapon : m_weapons)
	{
		delete weapon;
	}
	m_weapons.clear();

	delete m_aiController;
	m_aiController = nullptr;

	m_activeWeapon = nullptr;
	m_actorDefinition = nullptr;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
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

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::AssignWeaponsToActor()
{
	for (std::string const& weaponName : m_actorDefinition->m_weaponNames)
	{
		WeaponDefinition const* weaponDef = WeaponDefinition::GetByName(weaponName);
		if (weaponDef == nullptr)
		{
			continue;
		}

		Weapon* weapon = new Weapon();
		weapon->m_weaponDefinition = const_cast<WeaponDefinition*>(weaponDef);
		weapon->m_owner = this;
		m_weapons.push_back(weapon);
	}

	if (!m_weapons.empty())
	{
		m_activeWeapon = m_weapons[0];
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::AssignActorSpawnState()
{
	if (m_owner != nullptr)
	{
		m_currentState = WALK;
	}
	else
	{
		m_currentState = WALK;
		m_animationTime = 0.f;
	}

	if (m_actorDefinition->m_canDieOnSpawn)
	{
		m_isAlive = false;
		m_corpseTimer = 0.f;
		m_currentState = DEATH;
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::SetActorLiveState()
{
	m_isAlive = true;
	m_isDestroyed = false;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::AssignAIIfEnabled()
{
	if (m_actorDefinition->m_isAIEnabled)
	{
		m_aiController = new AI();
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::SetActorSFXVolume()
{
	if (g_app == nullptr || g_app->m_game == nullptr)
	{
		return;
	}

	if (g_app->m_game->m_isSFXVolumeModified)
	{
		m_soundFXVolume = g_app->m_game->m_adjustedSFXVolume;

		for (Weapon* weapon : m_weapons)
		{
			if (weapon == nullptr)
			{
				continue;
			}

			weapon->m_soundFXVolume = g_app->m_game->m_adjustedSFXVolume;
		}
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::Update(float deltaSeconds)
{
	if (m_isDestroyed || m_actorDefinition == nullptr)
	{
		return;
	}

	if (!m_isAlive)
	{
		UpdateActor_OnDeath(deltaSeconds);
		return;
	}

	UpdateActor_Lifetime(deltaSeconds);

	if (!m_isAlive || m_isDestroyed)
	{
		return;
	}

	UpdateActor_AI(deltaSeconds);
	UpdateActor_Weapon(deltaSeconds);
	UpdateActor_Physics(deltaSeconds);
	UpdateActor_Animations(deltaSeconds);
	UpdateActor_OnVoidLevelZ();
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::UpdateActor_AI(float deltaSeconds)
{
	if (m_controller != nullptr)
	{
		AI* aiController = dynamic_cast<AI*>(m_controller);
		if (aiController != nullptr)
		{
			aiController->Update(deltaSeconds);
		}
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::UpdateActor_Weapon(float deltaSeconds)
{
	if (m_activeWeapon != nullptr)
	{
		m_activeWeapon->Update(deltaSeconds);
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::UpdateActor_Animations(float deltaSeconds)
{
	ActorState previousState = m_currentState;

	bool isWeaponFiring = (m_activeWeapon != nullptr && m_activeWeapon->m_currentState == WEAPON_ATTACK);

	if (isWeaponFiring)
	{
		if (m_currentState != ATTACK)
		{
			m_currentState = ATTACK;
			m_animationTime = 0.f;
		}
	}
	else if (m_currentState == ATTACK)
	{
		UpdateActor_AttackAnimation(deltaSeconds);
	}
	else if (m_velocity.GetLengthSquared() > 0.01f)
	{
		m_currentState = WALK;
	}
	else
	{
		m_currentState = WALK;
		m_animationTime = 0.f;
	}

	if (m_currentState != previousState)
	{
		m_animationTime = 0.f;
	}

	float timeScale = 1.f;
	if (m_currentState == WALK && m_actorDefinition->m_runSpeed > 0.f)
	{
		timeScale = m_velocity.GetLength() / m_actorDefinition->m_runSpeed;
	}

	m_animationTime += deltaSeconds * timeScale;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::UpdateActor_AttackAnimation(float deltaSeconds)
{
	UNUSED(deltaSeconds);

	// Stay in ATTACK until animation completes
	ActorAnimationGroup const* group = nullptr;

	for (auto const& animationGroup : m_actorDefinition->m_animationGroups)
	{
		if (animationGroup.m_actorState == ATTACK)
		{
			group = &animationGroup;
			break;
		}
	}

	if (group == nullptr) return;

	float duration = (group->m_directions[0].m_endFrame - group->m_directions[0].m_startFrame + 1) * group->m_secondsPerFrame;

	if (m_animationTime >= duration)
	{
		if (m_velocity.GetLengthSquared() > 0.01f)
		{
			m_currentState = WALK;
		}
		else
		{
			m_currentState = IDLE;
		}

		m_animationTime = 0.f;
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::UpdateActor_OnDeath(float deltaSeconds)
{
	m_corpseTimer += deltaSeconds;
	m_velocity = Vec3::ZERO;
	m_acceleration = Vec3::ZERO;

	if (m_corpseTimer >= m_actorDefinition->m_corpseLifetime)
	{
		m_isDestroyed = true;
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::UpdateActor_OnVoidLevelZ()
{
	if (!m_isAlive || m_isDestroyed)	return;

	if (IsActorOutOfWorld())
	{
		UpdateKillDeathCountersFromOtherPlayers(this);
		SetActorDeathStates();
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::UpdateActor_Lifetime(float deltaSeconds)
{
	if (m_actorDefinition == nullptr)
	{
		return;
	}

	// Projectiles have an owner. Marines/demons/world actors do not.
	if (m_owner == nullptr)
	{
		return;
	}

	if (m_actorDefinition->m_name != "PlasmaProjectile")
	{
		return;
	}

	m_lifetimeTimer += deltaSeconds;

	if (m_lifetimeTimer >= 20.f)
	{
		m_isDestroyed = true;
		m_isAlive = false;
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::UpdateActor_Physics(float deltaSeconds)
{
	if (m_actorDefinition == nullptr)
	{
		return;
	}

	if (!m_actorDefinition->m_isPhysicsSimulated)
	{
		m_acceleration = Vec3::ZERO;
		return;
	}

	if (m_jumpCooldownSeconds > 0.f)
	{
		m_jumpCooldownSeconds -= deltaSeconds;
		if (m_jumpCooldownSeconds < 0.f)
		{
			m_jumpCooldownSeconds = 0.f;
		}
	}

	if (m_wantsToJump)
	{
		Jump();
	}
	m_wantsToJump = false;

	Vec3 horizontalVelocity = Vec3(m_velocity.x, m_velocity.y, 0.f);
	Vec3 dragForce = -horizontalVelocity * m_actorDefinition->m_drag;
	AddForce(dragForce);

	if (!m_actorDefinition->m_isFlying)
	{
		float const GRAVITY_ACCELERATION = -24.f;
		AddForce(Vec3(0.f, 0.f, GRAVITY_ACCELERATION));
	}

	m_velocity += m_acceleration * deltaSeconds;
	m_position += m_velocity * deltaSeconds;

	m_acceleration = Vec3::ZERO;
	m_previousVelocity = m_velocity;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::Attack([[maybe_unused]] float deltaSeconds)
{
	UNUSED(deltaSeconds);

	if (!m_isAlive || m_activeWeapon == nullptr)
	{
		return;
	}

	m_activeWeapon->FireWeapon();

	if (m_activeWeapon->m_currentState == WEAPON_ATTACK)
	{
		m_currentState = ATTACK;
	}

}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::TakeDamage(Actor* damagedBy, float amount)
{
	if (!m_isAlive || m_isDestroyed || m_actorDefinition == nullptr)
	{
		return;
	}

	m_health -= (int)amount;
	
	if (m_controller != nullptr)
	{
		m_controller->DamagedBy(damagedBy, amount);
	}
	if (m_health <= 0)
	{
		UpdateKillDeathCountersFromOtherPlayers(damagedBy);
		SetActorDeathStates();	
		return;
	}
	SoundID hurtSound = m_actorDefinition->GetSoundByName("Hurt");
	if (hurtSound != MISSING_SOUND_ID)
	{
		g_engine->m_audio->StartSoundAt(hurtSound, m_position, false, m_soundFXVolume);
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::UpdateKillDeathCountersFromOtherPlayers(Actor* damagedBy)
{
	if (m_actorDefinition == nullptr)
	{
		return;
	}

	Player* deadPlayer = dynamic_cast<Player*>(m_controller);

	Player* killerPlayer = nullptr;
	if (damagedBy != nullptr)
	{
		killerPlayer = dynamic_cast<Player*>(damagedBy->m_controller);
	}

	bool deadActorIsDemon = (m_actorDefinition->m_faction == DEMON);
	bool deadActorIsMarine = (m_actorDefinition->m_faction == MARINE);

	bool killerActorIsDemon = false;
	bool killerActorIsMarine = false;

	if (damagedBy != nullptr && damagedBy->m_actorDefinition != nullptr)
	{
		killerActorIsDemon = (damagedBy->m_actorDefinition->m_faction == DEMON);
		killerActorIsMarine = (damagedBy->m_actorDefinition->m_faction == MARINE);
	}

	// Player killed a demon
	if (deadActorIsDemon && killerPlayer != nullptr)
	{
		killerPlayer->m_numKills++;
		return;
	}

	// Demon killed a player
	if (deadPlayer != nullptr && killerActorIsDemon)
	{
		deadPlayer->m_numDeaths++;
		return;
	}

	// Player killed another player
	if (deadPlayer != nullptr && killerPlayer != nullptr && deadPlayer != killerPlayer)
	{
		deadPlayer->m_numDeaths++;
		killerPlayer->m_numKills++;
		return;
	}

	// Player killed themselves / environmental death caused by own actor.
	if (deadPlayer != nullptr && damagedBy == this)
	{
		deadPlayer->m_numDeaths++;
		return;
	}

	UNUSED(deadActorIsMarine);
	UNUSED(killerActorIsMarine);
	
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::SetActorDeathStates()
{
	m_health = 0;
	m_isAlive = false;
	m_currentState = DEATH;
	m_animationTime = 0.f;
	m_corpseTimer = 0.f;
	m_velocity = Vec3::ZERO;
	m_acceleration = Vec3::ZERO;
	SoundID deathSound = m_actorDefinition->GetSoundByName("Death");
	if (deathSound != MISSING_SOUND_ID)
	{
		g_engine->m_audio->StartSoundAt(deathSound, m_position, false, m_soundFXVolume);

		if (dynamic_cast<Player*>(m_controller))
		{
			g_app->m_game->GenerateRandomDeathMessage();
		}
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::AddForce(Vec3 const& force)
{
	m_acceleration += force;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::AddImpulse(Vec3 const& impulse)
{
	m_velocity += impulse;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::Render() const
{
	if (m_actorDefinition == nullptr)			return;
	if (!m_actorDefinition->m_isVisible)		return;

	Player const* renderingPlayer = g_app->m_game->m_renderingPlayer;
	if (renderingPlayer == nullptr)				return;
	if (renderingPlayer->GetPlayerMode() == PLAYER_MODE_ACTOR && renderingPlayer->GetActor() == this)
	{
		return;
	}

    Render_ActorBillboard();
	// RenderDebugActor();
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
Mat44 Actor::GetModelMatrix() const
{
	Mat44 model = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
	model.SetTranslation3D(m_position);
	return model;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::SetPosition(Vec3 position)
{
	m_position = position;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::SetOrientation(EulerAngles orientation)
{
	m_orientation = orientation;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::SetColor(Rgba8 color)
{
	m_debugActorColor = color;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::RenderDebugActor() const
{
	std::vector<Vertex> solidVerts;
	std::vector<Vertex> wireVerts;
	std::vector<Vertex> beakVerts;

	Vec3 bottom = m_position;
	Vec3 top = m_position + Vec3(0.f, 0.f, m_actorDefinition->m_physicsHeight);

	Rgba8 wireColor = m_debugActorColor;
	wireColor.r = (unsigned char)GetClamped((int)wireColor.r + 120, 0, 255);
	wireColor.g = (unsigned char)GetClamped((int)wireColor.g + 120, 0, 255);
	wireColor.b = (unsigned char)GetClamped((int)wireColor.b + 120, 0, 255);
	wireColor.a = 255;

	Vec3 forward = m_orientation.GetForwardDir_IFwd_JLeft_KUp();
	forward.z = 0.f;

	float angularOffsetDegrees = 0.f;

	if (forward.GetLengthSquared() > 0.f)
	{
		forward = forward.GetNormalized();
		angularOffsetDegrees = Atan2Degrees(forward.y, forward.x);
	}
	else
	{
		forward = Vec3(1.f, 0.f, 0.f);
	}

	int numSlices = 32;

	Rgba8 solidColor = m_debugActorColor;
	if (!m_isAlive)
	{
		solidColor.r = (unsigned char)(solidColor.r * 0.4f);
		solidColor.g = (unsigned char)(solidColor.g * 0.4f);
		solidColor.b = (unsigned char)(solidColor.b * 0.4f);
	}

	AddVertsForHitbox3D(solidVerts, bottom, top, m_actorDefinition->m_physicsRadius, solidColor, AABB2::ZERO_TO_ONE, numSlices, angularOffsetDegrees);
	AddVertsForHitbox3D(wireVerts, bottom, top, m_actorDefinition->m_physicsRadius, wireColor, AABB2::ZERO_TO_ONE, numSlices, angularOffsetDegrees);

	bool isProjectile = (m_owner != nullptr);
	if (!isProjectile)
	{
		float eyeHeight = m_actorDefinition->m_eyeHeight;
		float bodyRadius = m_actorDefinition->m_physicsRadius;

		// Beak dimensions
		float beakRadius = bodyRadius * 0.22f;
		float beakLength = bodyRadius * 1.10f;

		// Start the beak fully outside the cylinder
		Vec3 eyePos = m_position + Vec3(0.f, 0.f, eyeHeight);
		Vec3 beakStart = eyePos + forward * bodyRadius;
		Vec3 beakEnd = beakStart + forward * (beakLength * 0.5f);

		AddVertsForBeak3D(solidVerts, beakStart, beakEnd, beakRadius, m_debugActorColor, AABB2::ZERO_TO_ONE, numSlices, angularOffsetDegrees);
		AddVertsForBeak3D(wireVerts, beakStart, beakEnd, beakRadius, wireColor, AABB2::ZERO_TO_ONE, numSlices, angularOffsetDegrees);
	}

	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->SetBindings(nullptr, nullptr);
	g_engine->m_renderer->SetBlendMode(BlendMode::OPAQUE);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);

	g_engine->m_renderer->DrawVertexArray((int)solidVerts.size(), solidVerts.data());
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::WIREFRAME_CULL_NONE);

	g_engine->m_renderer->DrawVertexArray((int)wireVerts.size(), wireVerts.data());
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::Render_ActorBillboard() const
{
	if (m_actorDefinition == nullptr)					  return;
	if (!m_actorDefinition->m_isVisible)				  return;
	if (m_actorDefinition->m_actorSpriteSheet == nullptr) return;

	Player const* player = g_app->m_game->m_renderingPlayer;
	if (player == nullptr) return;

	Mat44 cameraTransform	 = player->GetCamera().GetCameraToWorldTransform();
	Mat44 billboardTransform = GetBillboardTransform(m_actorDefinition->m_billboardType, cameraTransform, m_position, Vec2(1.f, 1.f));

	Vec3 iBasis = billboardTransform.GetIBasis3D();
	Vec3 jBasis = billboardTransform.GetJBasis3D();
	Vec3 kBasis = billboardTransform.GetKBasis3D();

	Vec2 size = m_actorDefinition->m_actorSize;
	Vec2 pivot = m_actorDefinition->m_actorPivot;

	float left			= -pivot.x * size.x;
	float right			= left + size.x;
	float bottom		= -pivot.y * size.y;
	float top			= bottom + size.y;

	Vec3 bottomLeft		= m_position + jBasis * left  + kBasis * bottom;
	Vec3 bottomRight	= m_position + jBasis * right + kBasis * bottom;
	Vec3 topRight		= m_position + jBasis * right + kBasis * top;
	Vec3 topLeft		= m_position + jBasis * left  + kBasis * top;

	std::vector<VertexPCUTBN> verts;
	AABB2 uvs = GetSpriteUVsForCurrentAnimation();

	AddVertsForBillboardQuad3D(verts, bottomLeft, bottomRight, topRight, topLeft, Rgba8::WHITE, uvs);

	Texture& texture = m_actorDefinition->m_actorSpriteSheet->GetTexture();
	Shader* shader = m_actorDefinition->m_actorShader;

	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
	g_engine->m_renderer->SetBindings(&texture, shader);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());

	g_engine->m_renderer->SetBindings(nullptr, nullptr);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
AABB2 Actor::GetSpriteUVsForCurrentAnimation() const
{
	if (m_actorDefinition == nullptr || m_actorDefinition->m_actorSpriteSheet == nullptr)
	{
		return AABB2::ZERO_TO_ONE;
	}

	ActorState desiredState = m_currentState;

	if (!m_isAlive)
	{
		desiredState = DEATH;
	}

	ActorAnimationGroup const* animationGroup = nullptr;

	for (ActorAnimationGroup const& group : m_actorDefinition->m_animationGroups)
	{
		if (group.m_actorState == desiredState)
		{
			animationGroup = &group;
			break;
		}
	}

	if (animationGroup == nullptr && !m_actorDefinition->m_animationGroups.empty())
	{
		animationGroup = &m_actorDefinition->m_animationGroups[0];
	}

	if (animationGroup == nullptr || animationGroup->m_directions.empty())
	{
		return AABB2::ZERO_TO_ONE;
	}

	Vec3 worldViewDirection = m_position - g_app->m_game->m_renderingPlayer->GetCamera().GetPosition();
	worldViewDirection.z = 0.f;

	if (worldViewDirection.GetLengthSquared() > 0.f)
	{
		worldViewDirection = worldViewDirection.GetNormalized();
	}

	Mat44 actorWorldToLocal = GetModelMatrix().GetOrthonormalInverse();
	Vec3 localViewDirection = actorWorldToLocal.TransformVectorQuantity3D(worldViewDirection);
	localViewDirection.z = 0.f;

	if (localViewDirection.GetLengthSquared() > 0.f)
	{
		localViewDirection = localViewDirection.GetNormalized();
	}

	ActorAnimationDirection const* bestDirection = nullptr;
	float bestDotProduct = -999.f;

	for (ActorAnimationDirection const& direction : animationGroup->m_directions)
	{
		Vec3 facingDirection = direction.m_facingVector;
		facingDirection.z = 0.f;

		if (facingDirection.GetLengthSquared() <= 0.f)
		{
			continue;
		}

		facingDirection = facingDirection.GetNormalized();

		float dot = DotProduct3D(localViewDirection, facingDirection);
		if (dot > bestDotProduct)
		{
			bestDotProduct = dot;
			bestDirection = &direction;
		}
	}

	if (bestDirection == nullptr)
	{
		return AABB2::ZERO_TO_ONE;
	}

	int startFrame = bestDirection->m_startFrame;
	int endFrame = bestDirection->m_endFrame;
	int frameCount = endFrame - startFrame + 1;

	if (frameCount <= 0)
	{
		return AABB2::ZERO_TO_ONE;
	}

	float secondsPerFrame = animationGroup->m_secondsPerFrame;
	if (secondsPerFrame <= 0.f)
	{
		secondsPerFrame = 1.f;
	}

	float time = (!m_isAlive) ? m_corpseTimer : m_animationTime;

	int frameIndex = (int)(time / secondsPerFrame);

	if (animationGroup->m_playbackType == SpriteAnimPlaybackType::LOOP)
	{
		frameIndex %= frameCount;
	}
	else
	{
		frameIndex = GetClamped(frameIndex, 0, frameCount - 1);
	}

	int xmlSpriteIndex = startFrame + frameIndex;

	int columns = m_actorDefinition->m_cellCount.x;
	int rows = m_actorDefinition->m_cellCount.y;

	int xmlX = xmlSpriteIndex % columns;
	int xmlY = xmlSpriteIndex / columns;

	// Convert XML/image top-to-bottom index into SpriteSheet's bottom-to-top UV convention.
	int spriteIndex = xmlX + ((rows - 1 - xmlY) * columns);

	static int frameCounter = 0;
	frameCounter++;
	if (m_actorDefinition->m_name != "Marine" && m_actorDefinition->m_name != "PlasmaProjectile" && m_handle.GetIndex() == 4 && frameCounter % 10 == 0)
		DebuggerPrintf(
			"[ANIM] name=%s uid=%u index=%u pos=(%.2f, %.2f, %.2f) "
			"alive=%d state=%d desired=%d start=%d end=%d frame=%d sprite=%d "
			"localView=(%.2f, %.2f) dot=%.2f\n",
			m_actorDefinition->m_name.c_str(),
			m_handle.GetUID(),
			m_handle.GetIndex(),
			m_position.x, m_position.y, m_position.z,
			m_isAlive ? 1 : 0,
			(int)m_currentState,
			(int)desiredState,
			startFrame,
			endFrame,
			frameIndex,
			spriteIndex,
			localViewDirection.x,
			localViewDirection.y,
			bestDotProduct
		);

	return m_actorDefinition->m_actorSpriteSheet->GetUVsForSprite(spriteIndex);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::AddVertsForHitbox3D(std::vector<Vertex>& verts, Vec3 const& start, Vec3 const& end, float radius, Rgba8 const& color, AABB2 const& UVs, int numSlices, float angularOffsetDegrees) const
{
	if (numSlices < 3 || radius <= 0.f)		return;

	Vec3 axis = end - start;
	float height = axis.GetLength();

	if (height <= 0.f)	return;

	Vec3 I = axis / height;

	// Reference axis to determine if I is nearly parallel to the world Z-axis
	Vec3 referenceAxis;
	if (fabsf(I.z) < 0.999f)
	{
		referenceAxis = Vec3(0.f, 0.f, 1.f);
	}
	else
	{
		referenceAxis = Vec3(0.f, 1.f, 0.f);
	}

	Vec3 J = CrossProduct3D(referenceAxis, I).GetNormalized();
	Vec3 K = CrossProduct3D(I, J);

	Vec3 bottomCenter = start;
	Vec3 topCenter = end;

	float degreesPerSlice = 360.f / (float)numSlices;

	
	for (int sliceCount = 0; sliceCount < numSlices; sliceCount++)
	{
		float theta0 = angularOffsetDegrees + degreesPerSlice * (float)sliceCount;
		float theta1 = angularOffsetDegrees + degreesPerSlice * (float)(sliceCount + 1);

		float cos0 = CosDegrees(theta0);
		float sin0 = SinDegrees(theta0);
		float cos1 = CosDegrees(theta1);
		float sin1 = SinDegrees(theta1);

		Vec3 left = (J * (radius * CosDegrees(theta0))) + (K * (radius * SinDegrees(theta0)));
		Vec3 right = (J * (radius * CosDegrees(theta1))) + (K * (radius * SinDegrees(theta1)));

		Vec3 bottomLeft = bottomCenter + left;
		Vec3 bottomRight = bottomCenter + right;
		Vec3 topLeft = topCenter + left;
		Vec3 topRight = topCenter + right;

		// Cap UVs: radial mapping into [0,1]
		Vec2 centerUV = Vec2(0.5f * (UVs.m_mins.x + UVs.m_maxs.x), 0.5f * (UVs.m_mins.y + UVs.m_maxs.y));
		Vec2 bottomLeftUV(RangeMapClamped(cos0, -1.f, 1.f, UVs.m_mins.x, UVs.m_maxs.x), RangeMapClamped(-sin0, -1.f, 1.f, UVs.m_mins.y, UVs.m_maxs.y));
		Vec2 bottomRightUV(RangeMapClamped(cos1, -1.f, 1.f, UVs.m_mins.x, UVs.m_maxs.x), RangeMapClamped(-sin1, -1.f, 1.f, UVs.m_mins.y, UVs.m_maxs.y));
		Vec2 topLeftUV(RangeMapClamped(cos0, -1.f, 1.f, UVs.m_mins.x, UVs.m_maxs.x), RangeMapClamped(sin0, -1.f, 1.f, UVs.m_mins.y, UVs.m_maxs.y));
		Vec2 topRightUV(RangeMapClamped(cos1, -1.f, 1.f, UVs.m_mins.x, UVs.m_maxs.x), RangeMapClamped(sin1, -1.f, 1.f, UVs.m_mins.y, UVs.m_maxs.y));

		// Side UVs: wrap once around the cylinder
		float u0 = RangeMapClamped((float)sliceCount, 0.f, (float)numSlices, UVs.m_mins.x, UVs.m_maxs.x);
		float u1 = RangeMapClamped((float)(sliceCount + 1), 0.f, (float)numSlices, UVs.m_mins.x, UVs.m_maxs.x);

		float vBottom = UVs.m_mins.y;
		float vTop = UVs.m_maxs.y;

		// --- Bottom cylinder cap
		verts.push_back(Vertex(bottomCenter, color, centerUV));
		verts.push_back(Vertex(bottomRight, color, bottomRightUV));
		verts.push_back(Vertex(bottomLeft, color, bottomLeftUV));

		// --- Cylinder sides 
		verts.push_back(Vertex(bottomLeft, color, Vec2(u0, vBottom)));
		verts.push_back(Vertex(bottomRight, color, Vec2(u1, vBottom)));
		verts.push_back(Vertex(topRight, color, Vec2(u1, vTop)));

		verts.push_back(Vertex(bottomLeft, color, Vec2(u0, vBottom)));
		verts.push_back(Vertex(topRight, color, Vec2(u1, vTop)));
		verts.push_back(Vertex(topLeft, color, Vec2(u0, vTop)));

		// --- Top cylinder cap
		verts.push_back(Vertex(topCenter, color, centerUV));
		verts.push_back(Vertex(topLeft, color, topLeftUV));
		verts.push_back(Vertex(topRight, color, topRightUV));
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::AddVertsForBeak3D(std::vector<Vertex>& verts, Vec3 const& start, Vec3 const& end, float radius, Rgba8 const& color, AABB2 const& UVs, int numSlices, float angularOffsetDegrees) const
{
	UNUSED(UVs);

	if (radius <= 0.f || numSlices < 3) return;

	Vec3 axis = end - start;
	float height = axis.GetLength();
	if (height <= 0.f) return;

	Vec3 I = axis / height;

	Vec3 referenceAxis = (fabsf(I.z) < 0.999f) ? Vec3(0.f, 0.f, 1.f) : Vec3(0.f, 1.f, 0.f);

	Vec3 J = CrossProduct3D(referenceAxis, I).GetNormalized();
	Vec3 K = CrossProduct3D(I, J);

	float degreesPerSlice = 360.f / (float)numSlices;

	for (int i = 0; i < numSlices; i++)
	{
		float theta0 = angularOffsetDegrees + degreesPerSlice * i;
		float theta1 = angularOffsetDegrees + degreesPerSlice * (i + 1);

		float cos0 = CosDegrees(theta0);
		float sin0 = SinDegrees(theta0);
		float cos1 = CosDegrees(theta1);
		float sin1 = SinDegrees(theta1);

		Vec3 left = (J * (radius * cos0)) + (K * (radius * sin0));
		Vec3 right = (J * (radius * cos1)) + (K * (radius * sin1));

		Vec3 bottomLeft = start + left;
		Vec3 bottomRight = start + right;

		// base
		verts.push_back(Vertex(start, color, Vec2(0, 0)));
		verts.push_back(Vertex(bottomRight, color, Vec2(1, 0)));
		verts.push_back(Vertex(bottomLeft, color, Vec2(0, 0)));

		// sides
		verts.push_back(Vertex(end, color, Vec2(0, 1)));
		verts.push_back(Vertex(bottomLeft, color, Vec2(0, 0)));
		verts.push_back(Vertex(bottomRight, color, Vec2(1, 0)));
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
Vec3 Actor::GetPosition() const
{
	return m_position;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
EulerAngles Actor::GetOrientation() const
{
	return m_orientation;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
Rgba8 Actor::GetColor() const
{
	return m_debugActorColor;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
bool Actor::IsStatic() const
{
	return m_isStatic;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
float Actor::GetPhysicsRadius() const
{
	return m_actorDefinition->m_physicsRadius;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
float Actor::GetPhysicsHeight() const
{
	return m_actorDefinition->m_physicsHeight;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::RequestJump()
{
	m_wantsToJump = true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::Jump()
{
	if (!m_isOnGround)
	{
		return;
	}

	if (m_jumpCooldownSeconds > 0.f)
	{
		return;
	}

	// Use existing physics velocity, not separate m_verticalVelocity.
	m_velocity.z = 8.4f; // roughly 0.42 blocks/tick * 20 ticks/sec
	m_isOnGround = false;
	m_jumpCooldownSeconds = JUMP_COOLDOWN_SECONDS;

	SoundID hurtSound = m_actorDefinition->GetSoundByName("Jump");
	if (hurtSound != MISSING_SOUND_ID)
	{
		float balance = 1.f;
		float randomPitch = g_rng->RollRandomFloatInRange(0.8f, 1.2f);
		g_engine->m_audio->StartSoundAt(hurtSound, m_position, false, m_soundFXVolume, balance, randomPitch);
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::UpdateVerticalPhysics(float deltaSeconds)
{
	if (m_jumpCooldownSeconds > 0.f)
	{
		m_jumpCooldownSeconds -= deltaSeconds;
		if (m_jumpCooldownSeconds < 0.f)
		{
			m_jumpCooldownSeconds = 0.f;
		}
	}

	if (m_wantsToJump)
	{
		Jump();
	}
	m_wantsToJump = false;

	static constexpr float FIXED_VERTICAL_STEP_SECONDS = 1.f / 20.f;

	float remainingSeconds = deltaSeconds;

	while (remainingSeconds > 0.f)
	{
		float stepSeconds = FIXED_VERTICAL_STEP_SECONDS;
		if (remainingSeconds < stepSeconds)
		{
			stepSeconds = remainingSeconds;
		}

		float tickFraction = stepSeconds / FIXED_VERTICAL_STEP_SECONDS;

		// Move first, Minecraft-style.
		float deltaZ = m_verticalVelocity * tickFraction;
		MoveVerticallyAndCollide(deltaZ);

		// If collision stopped vertical movement, do not keep applying old velocity.
		if (!m_isOnGround)
		{
			m_verticalVelocity -= GRAVITY_PER_TICK * tickFraction;
			m_verticalVelocity *= VERTICAL_DRAG;
		}

		if (fabsf(m_verticalVelocity) < VERTICAL_STOP_EPSILON)
		{
			m_verticalVelocity = 0.f;
		}

		remainingSeconds -= stepSeconds;
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::MoveVerticallyAndCollide(float deltaZ)
{
	if (m_map == nullptr || m_actorDefinition == nullptr)
	{
		m_position.z += deltaZ;
		return;
	}

	m_isOnGround = false;

	float oldZ = m_position.z;
	float newZ = oldZ + deltaZ;

	float floorZ = m_map->GetFloorHeightForActor(*this);
	float ceilingZ = m_map->GetCeilingHeightForActor(*this);

	float actorHeight = GetPhysicsHeight();

	if (deltaZ <= 0.f)
	{
		if (newZ <= floorZ)
		{
			newZ = floorZ;
			m_velocity.z = 0.f;
			m_isOnGround = true;
		}
	}
	else
	{
		if (newZ + actorHeight >= ceilingZ)
		{
			newZ = ceilingZ - actorHeight;
			m_velocity.z = 0.f;
		}
	}

	m_position.z = newZ;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
bool Actor::IsActorOutOfWorld() const
{
	if (m_position.z < 0.6f)	return true;
	return false;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::OnCollide(Actor* collidedActor)
{
	float const MAX_DAMAGE = 999999.f;

	if (m_owner == collidedActor)
	{
		return;

	}
	if (collidedActor == nullptr || !m_isAlive || m_actorDefinition == nullptr)
	{
		return;
	}

	if (m_actorDefinition->m_canDieOnCollision)
	{
		TakeDamage(collidedActor, MAX_DAMAGE);
	}

	// Take damage
	if (m_actorDefinition->m_damageOnCollision.m_max > 0.f)
	{
		FloatRange randomDamageAmount = m_actorDefinition->m_damageOnCollision;
		float damage = g_rng->RollRandomFloatInRange(randomDamageAmount.m_min, randomDamageAmount.m_max);
		Actor* damageSource = (m_owner != nullptr) ? m_owner : this;
		collidedActor->TakeDamage(damageSource, damage);
	}

	// Add impulse
	if (m_actorDefinition->m_impulseOnCollision > 0.f)
	{
		Vec3 forward = m_orientation.GetForwardDir_IFwd_JLeft_KUp();
		collidedActor->AddImpulse(forward * m_actorDefinition->m_impulseOnCollision);
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::OnPossessed()
{
	Player* playerController = dynamic_cast<Player*>(m_controller);
	if (playerController != nullptr)
	{
		// Player movement
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::OnUnpossessed()
{
	if (!m_isAlive || m_isDestroyed)
	{
		return;
	}

	if (m_aiController != nullptr && m_controller == nullptr)
	{
		if (m_controller == nullptr)
		{
			m_aiController->m_map = m_map;
			m_aiController->Possess(this);
		}
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::MoveInDirection(Vec3 direction, float moveSpeed)
{
	if (!m_isAlive || m_actorDefinition == nullptr)	return;
	if (direction.GetLengthSquared() <= 0.f)	return;
	
	if (!m_actorDefinition->m_isFlying)
	{
		direction.z = 0.f;
	}

	direction = direction.GetNormalized();
	float forceMagnitude = moveSpeed * m_actorDefinition->m_drag;
	AddForce(direction * forceMagnitude);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::TurnInDirection(Vec3 direction, float turnSpeed)
{
	if (direction.GetLengthSquared() <= 0.f)	return;
	direction.z = 0.f;

	if (direction.GetLengthSquared() <= 0.f)	return;

	direction = direction.GetNormalized();

	float goalYaw = Atan2Degrees(direction.y, direction.x);
	float currentYaw = m_orientation.m_yawDegrees;
	float distanceToGoalYawDegrees = GetShortestAngularDispDegrees(currentYaw, goalYaw);
	float clampedDistanceToGoalYawDegrees = GetClamped(distanceToGoalYawDegrees, -turnSpeed, turnSpeed);

	m_orientation.m_yawDegrees += clampedDistanceToGoalYawDegrees;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
int Actor::GetActiveWeaponIndex() const
{
	for (int i = 0; i < (int)m_weapons.size(); i++)
	{
		if (m_weapons[i] == m_activeWeapon)
		{
			return i;
		}
	}
	return -1;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::EquipWeapon(Weapon* weapon)
{
	if (weapon == nullptr)	return;

	for (Weapon* inventoryWeapon : m_weapons)
	{
		if (inventoryWeapon == weapon)
		{
			m_activeWeapon = weapon;
			return;
		}
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::EquipWeapon(int weaponIndex)
{
	if (weaponIndex < 0 || weaponIndex >= (int)m_weapons.size())
	{
		return;
	}

	m_activeWeapon = m_weapons[weaponIndex];
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::EquipNextWeapon()
{
	if (m_weapons.empty())
	{
		return;
	}

	int currentIndex = GetActiveWeaponIndex();
	if (currentIndex < 0)
	{
		m_activeWeapon = m_weapons[0];
		return;
	}

	int nextIndex = (currentIndex + 1) % (int)m_weapons.size();
	m_activeWeapon = m_weapons[nextIndex];
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void Actor::EquipPreviousWeapon()
{
	if (m_weapons.empty())
	{
		return;
	}

	int currentIndex = GetActiveWeaponIndex();
	if (currentIndex < 0)
	{
		m_activeWeapon = m_weapons[0];
		return;
	}

	int prevIndex = currentIndex - 1;
	if (prevIndex < 0)
	{
		prevIndex = (int)m_weapons.size() - 1;
	}

	m_activeWeapon = m_weapons[prevIndex];
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
float Map::GetFloorHeightForActor(Actor const& actor) const
{
	Vec3 actorPosition = actor.GetPosition();
	float radius = actor.GetPhysicsRadius();

	float actorFeetZ = actorPosition.z;
	float const MAX_SNAP_UP_DISTANCE = 0.05f;

	float highestValidFloorZ = 0.f;

	Vec2 samplePositions[5] =
	{
		Vec2(actorPosition.x, actorPosition.y),
		Vec2(actorPosition.x + radius, actorPosition.y),
		Vec2(actorPosition.x - radius, actorPosition.y),
		Vec2(actorPosition.x, actorPosition.y + radius),
		Vec2(actorPosition.x, actorPosition.y - radius)
	};

	for (int sampleIndex = 0; sampleIndex < 5; sampleIndex++)
	{
		int tileX = RoundDownToInt(samplePositions[sampleIndex].x);
		int tileY = RoundDownToInt(samplePositions[sampleIndex].y);

		float floorZ = GetFloorHeightForTile(tileX, tileY);

		if (floorZ > actorFeetZ + MAX_SNAP_UP_DISTANCE)
		{
			continue;
		}

		if (floorZ > highestValidFloorZ)
		{
			highestValidFloorZ = floorZ;
		}
	}

	return highestValidFloorZ;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
float Map::GetCeilingHeightForActor(Actor const& actor) const
{
	Vec3 actorPosition = actor.GetPosition();
	float radius = actor.GetPhysicsRadius();

	// Heightmap maps are currently open-air.
	if (m_mapDefinition != nullptr && m_mapDefinition->HasHeightImage())
	{
		return 999999.f;
	}

	float lowestCeilingZ = 1.f;

	Vec2 samplePositions[5] =
	{
		Vec2(actorPosition.x, actorPosition.y),
		Vec2(actorPosition.x + radius, actorPosition.y),
		Vec2(actorPosition.x - radius, actorPosition.y),
		Vec2(actorPosition.x, actorPosition.y + radius),
		Vec2(actorPosition.x, actorPosition.y - radius)
	};

	for (int sampleIndex = 0; sampleIndex < 5; sampleIndex++)
	{
		int tileX = RoundDownToInt(samplePositions[sampleIndex].x);
		int tileY = RoundDownToInt(samplePositions[sampleIndex].y);

		Tile const* tile = GetTile(tileX, tileY);
		if (tile == nullptr)
		{
			continue;
		}

		if (tile->m_hasCeiling)
		{
			if (1.f < lowestCeilingZ)
			{
				lowestCeilingZ = 1.f;
			}
		}
	}

	return lowestCeilingZ;
}