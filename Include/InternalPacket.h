/// \file
/// \brief \b [Internal] A class which stores a user message, and all information associated with sending and receiving that message.
///
/// This file is part of RakNet Copyright 2003 Kevin Jenkins.
///
/// Usage of RakNet is subject to the appropriate license agreement.
/// Creative Commons Licensees are subject to the
/// license found at
/// http://creativecommons.org/licenses/by-nc/2.5/
/// Single application licensees are subject to the license found at
/// http://www.rakkarsoft.com/SingleApplicationLicense.html
/// Custom license users are subject to the terms therein.
/// GPL license users are subject to the GNU General Public
/// License as published by the Free
/// Software Foundation; either version 2 of the License, or (at your
/// option) any later version.

#ifndef __INTERNAL_PACKET_H
#define __INTERNAL_PACKET_H

#include "NetworkTypes.h"
#include <assert.h>
#include <vector>


/// This is the counter used for holding ordered packet numbers, so we can detect out-of-order packets.  It should be large enough that if the variables
/// were to wrap, the newly wrapped values would no longer be in use.  Warning: Too large of a value wastes bandwidth!
typedef unsigned short OrderingIndexType;

typedef unsigned short SplitPacketIdType;
typedef unsigned int SplitPacketIndexType;


/// This is the counter used for holding packet numbers, so we can detect duplicate packets.  It should be large enough that if the variables
/// were to wrap, the newly wrapped values would no longer be in use.  Warning: Too large of a value wastes bandwidth!
/// Use the smallest possible value, such that you send no more than rangeof(MessageNumberType) / GetTimeoutTime() packets per second
/// For the default value of 10 seconds, this is
/// unsigned char - 25.5 packets per second
/// unsigned short - 6553.5 packets per second
/// unsigned int - You'll run out of memory first.
typedef unsigned short MessageNumberType;

/// Holds a user message, and related information
struct InternalPacket
{
	///A unique numerical identifier given to this user message
	MessageNumberType messageNumber;
	/// Used only for tracking packetloss and windowing internally, this is the aggreggate packet number that a message was last sent in
	unsigned packetNumber;
	///The priority level of this packet
	PacketPriority priority;
	///What type of reliability algorithm to use with this packet
	PacketReliability reliability;
	///What ordering channel this packet is on, if the reliability type uses ordering channels
	unsigned char orderingChannel;
	///The ID used as identification for ordering channels
	OrderingIndexType orderingIndex;
	///The ID of the split packet, if we have split packets.  This is the maximum number of split messages we can send simultaneously per connection.
	SplitPacketIdType splitPacketId;
	///If this is a split packet, the index into the array of subsplit packets
	SplitPacketIndexType splitPacketIndex;
	///The size of the array of subsplit packets
	SplitPacketIndexType splitPacketCount;
	///When this packet was created
	RakNetTimeNS creationTime;
	///When this packet was last sent
	RakNetTimeNS sendTime;
	///True when it was sent more than once, an acknowledgment doesn't tell for which time it is
	bool resent;
	///The next time to take action on this packet
	RakNetTimeNS nextActionTime;
	///How many bits the data is
	unsigned int dataBitLength;
	///Buffer is a pointer to the actual data, assuming this packet has data at all
	unsigned char *data;
	/// For checking packetloss at a particular send rate
	unsigned histogramMarker;
};

/// Handles of a pool of InternalPacket pointers.  This is only here for efficiency.
class InternalPacketPool
{

public:
	/// Constructor	
	InternalPacketPool()
	{
		// Speed things up by not reallocating at runtime when a mutex is locked.
		pool.reserve( 64 );

		for ( unsigned i = 0; i < 64; i++ )
			pool.push_back( new InternalPacket );
	}

	/// Destructor	
	~InternalPacketPool()
	{
		ClearPool();
	}

	/// Get an InternalPacket pointer.  Will either allocate a new one or return one from the pool
	/// \return An InternalPacket pointer.
	InternalPacket* GetPointer( void )
	{
		if ( pool.empty() )
			return new InternalPacket;

		InternalPacket *p = pool.back();
		pool.pop_back();
		return p;
	}

	/// Return an InternalPacket pointer to the pool.
	/// \param[in] p A pointer to an InternalPacket you no longer need.
	void ReleasePointer( InternalPacket *p )
	{
		if ( p == 0 )
		{
			// Releasing a null pointer?
#ifdef _DEBUG
			assert( 0 );
#endif
			return;
		}

#ifdef _DEBUG
		p->data=0;
#endif
		pool.push_back( p );
	}

	// Delete all InternalPacket pointers in the pool.	
	void ClearPool( void )
	{
		for ( InternalPacket *p : pool )
			delete p;

		pool.clear();
	}

private:
	/// Unused internal packets
	std::vector<InternalPacket*> pool;
};

#endif

