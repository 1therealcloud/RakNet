#include "ServerHooks.h"
#include "BitStream.h"
#include "DatagramEncryption.h"
#include "PacketEnumerations.h"
#include "RakPeer.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Must match the declaration in RakPeer.cpp.
struct AuthKeyEntry
{
	char sendKey[ 32 ];
	char replyKey[ 64 ];
};

AuthKeyEntry AuthKeyTable[ 256 ] =
{
#include "../Handshake/authtable.inc"
};

ServerSettings serverSettings =
{
	3000,  // messageholelimit
	500,   // messageslimit
	3000,  // ackslimit
	10000, // playertimeout
	1,     // conncookies
	0,     // cookielogging
	0      // minconnectiontime
};

static RakServerInterface *hookedServer = 0;
static QueryHandler queryHandler = 0;
static unsigned char datagramKey = 0;
static unsigned char datagramDecryptionTable[ 256 ];

int GetMessageHoleLimit() { return serverSettings.messageHoleLimit; }
int GetMessagesLimit() { return serverSettings.messagesLimit; }
int GetAcksLimit() { return serverSettings.acksLimit; }
int GetPlayerTimeout() { return serverSettings.playerTimeout; }
int GetUseConnectionCookies() { return serverSettings.useConnectionCookies; }
int GetConnectionCookieLogging() { return serverSettings.connectionCookieLogging; }
int GetMinConnectionTime() { return serverSettings.minConnectionTime; }

void logprintf( char *format, ... )
{
	va_list args;
	va_start( args, format );
	vprintf( format, args );
	va_end( args );
	printf( "\n" );
}

unsigned int _uiRndSrvCookieKey = 0;
unsigned int _uiRndSrvChallenge = 0;

int ProcessQueryPacket( unsigned int binaryAddress, unsigned short port, char *data, int length, SOCKET s )
{
	if ( length < 4 || memcmp( data, "SAMP", 4 ) != 0 )
		return 0;

	if ( queryHandler )
	{
		sockaddr_in sender;
		memset( &sender, 0, sizeof( sender ) );
		sender.sin_family = AF_INET;
		sender.sin_addr.s_addr = binaryAddress;
		sender.sin_port = htons( port );
		queryHandler( s, data, length, sender );
	}
	return 1;
}

// The inverse of EncodeDatagram.
int DecodeDatagram( unsigned char *output, const char *data, int *length )
{
	const unsigned char *input = ( const unsigned char * ) data;
	int size = *length - 1;
	if ( size < 1 )
		return 0;

	unsigned char checksum = 0;
	for ( int i = 0; i < size; i++ )
	{
		unsigned char b = input[ 1 + i ];
		if ( i & 1 )
			b ^= datagramKey;
		output[ i ] = datagramDecryptionTable[ b ];
		checksum ^= output[ i ] & 0xAA;
	}
	if ( checksum != input[ 0 ] )
		return 0;

	*length = size;
	return 1;
}

// remoteStateBytes[0] is the table index RakNet sent the client. NPCs are not handled.
void CheckAuthKeyReply( const char *data, int length, PlayerID playerId )
{
	RakPeer::RemoteSystemStruct *remoteSystem = hookedServer->GetRemoteSystemFromPlayerID( playerId );
	if ( remoteSystem == 0 )
		return;

	RakNet::BitStream input( ( unsigned char * ) data, length, false );
	unsigned char packetId = 0, replyLength = 0;
	char reply[ 256 ];
	input.Read( packetId );
	input.Read( replyLength );
	if ( !input.Read( reply, replyLength ) )
		replyLength = 0;
	reply[ replyLength ] = 0;

	if ( strcmp( AuthKeyTable[ remoteSystem->remoteStateBytes[ 0 ] ].replyKey, reply ) != 0 )
	{
		logprintf( "[connection] %s sent a wrong auth key reply.", playerId.ToString() );
		remoteSystem->remoteStateBytes[ 1 ] = 0;
		remoteSystem->connectMode = RakPeer::RemoteSystemStruct::DISCONNECT_ASAP_SILENTLY;
		return;
	}
	remoteSystem->remoteStateBytes[ 1 ] = 1;

	remoteSystem->connectMode = RakPeer::RemoteSystemStruct::HANDLING_CONNECTION_REQUEST;

	RakNet::BitStream output;
	output.Write( ( unsigned char ) ID_CONNECTION_REQUEST_ACCEPTED );
	const PlayerID remotePlayerId = remoteSystem->playerId;
	output.Write( remotePlayerId.binaryAddress );
	output.Write( remotePlayerId.port );
	output.Write( ( PlayerIndex ) hookedServer->GetIndexFromPlayerID( playerId ) );
	output.Write( _uiRndSrvChallenge );
	hookedServer->Send( &output, SYSTEM_PRIORITY, RELIABLE, 0, playerId, false );
}

void InstallServerHooks( RakServerInterface *server, unsigned short port )
{
	hookedServer = server;
	datagramKey = ( unsigned char ) ( port ^ 0xCCCC );

	// the first payload byte is not XORed, so encoding it gives table[ value ]
	for ( int value = 0; value < 256; value++ )
	{
		char in = ( char ) value;
		unsigned char out[ 2 ];
		int length = 1;
		EncodeDatagram( out, &in, &length, port );
		datagramDecryptionTable[ out[ 1 ] ] = ( unsigned char ) value;
	}

	srand( ( unsigned int ) time( 0 ) );
	_uiRndSrvCookieKey = ( ( unsigned int ) rand() << 16 ) ^ ( unsigned int ) rand();
	_uiRndSrvChallenge = ( ( unsigned int ) rand() << 16 ) ^ ( unsigned int ) rand();
}

void SetQueryHandler( QueryHandler handler )
{
	queryHandler = handler;
}

bool SetPlayerJoined( PlayerID playerId )
{
	RakPeer::RemoteSystemStruct *remoteSystem = hookedServer->GetRemoteSystemFromPlayerID( playerId );
	if ( remoteSystem == 0 )
		return false;
	remoteSystem->remoteStateBytes[ 2 ] = 1;
	return true;
}
