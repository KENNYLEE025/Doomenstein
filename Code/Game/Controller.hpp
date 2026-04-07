#pragma once

class Actor;
class Map;

struct ActorHandle;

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
	virtual bool IsPlayerController() const;
	virtual bool IsAIController() const;
	virtual ControllerType GetType() const;

public:
	ActorHandle* m_actorHandle = nullptr;				// Handle of our currently possessed actor or INVALID if no actor is possessed.
	Map* m_map = nullptr;								// Reference to the current map for purposes of dereferencing actor handles.
};