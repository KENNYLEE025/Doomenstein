#include "Game/AI.hpp"

#include "Game/Actor.hpp"
#include "Game/ActorHandle.hpp"

AI::AI()
{
}

void AI::Update(float deltaSeconds)
{
	Actor* self = GetActor();
	if (self == nullptr)
	{
		return;
	}
}

void AI::DamagedBy(float damageAmount, Actor* actor)
{
	if (actor == nullptr)
	{
		m_targetActorHandle = ActorHandle::INVALID;
		return;
	}

	m_targetActorHandle = actor->m_handle;
}
