#include "Game/ActorHandle.hpp"

const ActorHandle ActorHandle::INVALID = ActorHandle(0x0000ffffu, 0x0000ffffu);

//-------------------------------------------------------------------------
ActorHandle::ActorHandle()
{
}

//-------------------------------------------------------------------------
ActorHandle::ActorHandle(unsigned int uid, unsigned int index)
{
	//Mask out the left-most 16 bits on the index.
	//Shift the uid left 16 bits.
	// Bitwise-or the masked index and shifted uid and set it as our data.
	m_data = (uid << 16) | (0x0000FFFFu & index);
}

//-------------------------------------------------------------------------
bool ActorHandle::IsValid() const
{
	return (*this) != ActorHandle::INVALID;
}

//-------------------------------------------------------------------------
unsigned int ActorHandle::GetIndex() const
{
	// Mask out the left 16 bits of our data and return it.
	return m_data & 0x0000FFFFu;
}

//-------------------------------------------------------------------------
unsigned int ActorHandle::GetUID() const
{
	return (m_data >> 16) & 0x0000FFFFu;
}

//-------------------------------------------------------------------------
bool ActorHandle::operator==(const ActorHandle& other) const
{
	return other.m_data == m_data;
}

//-------------------------------------------------------------------------
bool ActorHandle::operator!=(const ActorHandle& other) const
{
	return other.m_data != m_data;
}