/// \file
/// \brief \b [Internal] A container class for a list of RPCNodes
///
/// \ingroup RAKNET_RPC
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

#ifndef __RPC_MAP
#define __RPC_MAP

#include "NetworkTypes.h"
#include "Export.h"

/// \defgroup RAKNET_RPC Remote Procedure Call Subsystem
/// \brief A system to call C or object member procedures on remote systems.

struct RAK_DLL_EXPORT RPCNode
{
    unsigned char uniqueIdentifier;

    union
    {
        void ( *staticFunctionPointer ) ( RPCParameters *rpcParms );
#if (defined(__GNUC__) || defined(__GCCXML__))
        void (*memberFunctionPointer)(void* _this, RPCParameters *rpcParms);
#else
        void (__cdecl *memberFunctionPointer)(void* _this, RPCParameters *rpcParms);
#endif
        void *functionPointer;
    };

    bool isPointerToMember;
};

/// \ingroup RAKNET_RPC 
/// \internal
/// \brief RPC dispatch table for samp compatibility.
///
/// Handlers are indexed by a one-byte RPC id.
struct RAK_DLL_EXPORT RPCMap
{
public:
	RPCMap();

	/// \return 0 if nothing is registered with this id
	RPCNode *GetNode( unsigned char uniqueIdentifier );
	void AddIdentifierWithFunction( unsigned char uniqueIdentifier, void *functionPointer, bool isPointerToMember );
protected:
	RPCNode rpcSet[ 256 ];
};

#endif

