#pragma once

#include "Game/ActorHandle.hpp"

class Actor;
class Map;


enum ControllerType
{
	PLAYER,
	COMPUTER,
	CONTROLLER_TYPE
};

class Controller
{
public:
	Controller() = default;
	virtual ~Controller() = default;

	virtual void Update(float deltaSeconds) = 0;

	virtual void Possess(Actor* actor);					// Unpossess any currently possessed actor and possess a new one. Notify each actor so it can check for restoring AI controllers or handle other change of possession logic.
	virtual Actor* GetActor() const;					// Returns the currently possessed actor or null if no actor is possessed.
	virtual void DamagedBy(Actor* damagedBy, float amount);

public:
	ActorHandle m_actorHandle = ActorHandle::INVALID;				// Handle of our currently possessed actor or INVALID if no actor is possessed.
	Map* m_map = nullptr;								// Reference to the current map for purposes of dereferencing actor handles.
};