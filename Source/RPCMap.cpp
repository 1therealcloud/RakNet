/// \file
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

#include "RPCMap.h"
#include <string.h>

RPCMap::RPCMap()
{
	memset( rpcSet, 0, sizeof( rpcSet ) );
}

RPCNode *RPCMap::GetNode( unsigned char uniqueIdentifier )
{
	return rpcSet[ uniqueIdentifier ].functionPointer ? &rpcSet[ uniqueIdentifier ] : 0;
}

void RPCMap::AddIdentifierWithFunction( unsigned char uniqueIdentifier, void *functionPointer, bool isPointerToMember )
{
	RPCNode &node = rpcSet[ uniqueIdentifier ];
	node.uniqueIdentifier = uniqueIdentifier;
	node.functionPointer = functionPointer;
	node.isPointerToMember = isPointerToMember;
}
