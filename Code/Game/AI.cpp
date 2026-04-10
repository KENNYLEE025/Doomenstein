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
}

//------------------------------------------------------------------------------------------------
void AI::DamagedBy(float damageAmount, Actor* actor)
{

}
