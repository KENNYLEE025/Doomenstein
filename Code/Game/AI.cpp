#include "Game/AI.hpp"

#include "Game/Actor.hpp"
#include "Game/ActorHandle.hpp"

//------------------------------------------------------------------------------------------------
AI::AI()
{
}

//------------------------------------------------------------------------------------------------
void AI::Update([[maybe_unused]] float deltaSeconds)
{
	Actor* self = GetActor();
	if (self == nullptr)
	{
		return;
	}

	if (!self->m_isAlive || self->m_isDestroyed)
	{
		return;
	}
}

//------------------------------------------------------------------------------------------------
void AI::DamagedBy(Actor* damagedBy, [[maybe_unused]] float amount)
{
	if (damagedBy == nullptr)	return;
	m_targetActorHandle = damagedBy->m_handle;
}

//------------------------------------------------------------------------------------------------
Actor* AI::GetActor() const
{
	return nullptr;
}
