#include "Game/Controller.hpp"

#include "Game/Map.hpp"

void Controller::Possess(Actor* actor)
{
	m_actorHandle = actor->m_handle;
}

Actor* Controller::GetActor() const
{
	return nullptr;
}
