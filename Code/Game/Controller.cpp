#include "Game/Controller.hpp"

#include "Game/ActorHandle.hpp"
#include "Game/Map.hpp"

//--------------------------------------------------------------------------------------------
void Controller::Possess(Actor* actor)
{
	Actor* currentActor = GetActor();
	if (currentActor == actor)	return;

	if (currentActor != nullptr)
	{
		currentActor->m_controller = nullptr;
		currentActor->OnUnpossessed();
	}

	m_actorHandle = ActorHandle::INVALID;

	if (actor != nullptr)
	{
		m_actorHandle = actor->m_handle;
		actor->m_controller = this;
		actor->OnPossessed();
	}
}

//--------------------------------------------------------------------------------------------
Actor* Controller::GetActor() const
{
	if (m_map == nullptr || !m_actorHandle.IsValid())
	{
		return nullptr;
	}

	return m_map->GetActorByHandle(m_actorHandle);
}

void Controller::DamagedBy(Actor* damagedBy, float amount)
{
	damagedBy, amount; 
}