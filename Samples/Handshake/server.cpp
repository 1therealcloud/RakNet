#include "BitStream.h"
#include "DatagramEncryption.h"
#include "PacketEnumerations.h"
#include "RakNetworkFactory.h"
#include "RakPeer.h"
#include "RakServerInterface.h"
#include "SocketLayer.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#define SleepMs( ms ) Sleep( ms )
#else
#include <unistd.h>
#define SleepMs( ms ) usleep( ( ms ) * 1000 )
#endif

// Everything up to main() is what RakNet built with SAMPSRV expects from the server code.

// Must match the declaration in RakPeer.cpp.
struct AuthKeyEntry
{
	char sendKey[ 32 ];
	char replyKey[ 64 ];
};

AuthKeyEntry AuthKeyTable[ 256 ] =
{
#include "authtable.inc"
};

static struct
{
	int messageHoleLimit;
	int messagesLimit;
	int acksLimit;
	int playerTimeout;
	int useConnectionCookies;
	int connectionCookieLogging;
	int minConnectionTime;
} settings =
{
	3000,  // messageholelimit
	500,   // messageslimit
	3000,  // ackslimit
	10000, // playertimeout
	1,     // conncookies
	0,     // cookielogging
	0      // minconnectiontime
};

int GetMessageHoleLimit() { return settings.messageHoleLimit; }
int GetMessagesLimit() { return settings.messagesLimit; }
int GetAcksLimit() { return settings.acksLimit; }
int GetPlayerTimeout() { return settings.playerTimeout; }
int GetUseConnectionCookies() { return settings.useConnectionCookies; }
int GetConnectionCookieLogging() { return settings.connectionCookieLogging; }
int GetMinConnectionTime() { return settings.minConnectionTime; }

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

static RakServerInterface *server = 0;
static unsigned char datagramKey = 0;
static unsigned char datagramDecryptionTable[ 256 ];

int ProcessQueryPacket( unsigned int binaryAddress, unsigned short port, char *data, int length, SOCKET s )
{
	// queries are not answered, just kept away from RakNet
	return length >= 4 && memcmp( data, "SAMP", 4 ) == 0;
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

static void InitDatagramDecryption( unsigned short port )
{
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
}

// remoteStateBytes[0] is the table index RakNet sent the client. NPCs are not handled.
void CheckAuthKeyReply( const char *data, int length, PlayerID playerId )
{
	RakPeer::RemoteSystemStruct *remoteSystem = server->GetRemoteSystemFromPlayerID( playerId );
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
	output.Write( ( PlayerIndex ) server->GetIndexFromPlayerID( playerId ) );
	output.Write( _uiRndSrvChallenge );
	server->Send( &output, SYSTEM_PRIORITY, RELIABLE, 0, playerId, false );
}

int main( int argc, char **argv )
{
	setvbuf( stdout, 0, _IONBF, 0 );

	unsigned short port = 7777;
	unsigned short maxPlayers = 50;
	if ( argc > 1 )
		port = ( unsigned short ) atoi( argv[ 1 ] );
	if ( argc > 2 )
		maxPlayers = ( unsigned short ) atoi( argv[ 2 ] );
	if ( port == 0 || maxPlayers == 0 )
	{
		printf( "Usage: HandshakeServer [port] [maxplayers]\n" );
		return 1;
	}

	srand( ( unsigned int ) time( 0 ) );
	_uiRndSrvCookieKey = ( ( unsigned int ) rand() << 16 ) ^ ( unsigned int ) rand();
	_uiRndSrvChallenge = ( ( unsigned int ) rand() << 16 ) ^ ( unsigned int ) rand();
	InitDatagramDecryption( port );

	server = RakNetworkFactory::GetRakServerInterface();
	if ( !server->Start( maxPlayers, 0, 5, port ) )
	{
		printf( "Cannot start the server on UDP port %u\n", ( unsigned int ) port );
		RakNetworkFactory::DestroyRakServerInterface( server );
		return 1;
	}
	printf( "Listening on UDP port %u, %u players. Ctrl+C to stop.\n", ( unsigned int ) port, ( unsigned int ) maxPlayers );

	for ( ;; )
	{
		Packet *packet;
		while ( ( packet = server->Receive() ) != 0 )
		{
			switch ( packet->data[ 0 ] )
			{
			case ID_OPEN_CONNECTION_REQUEST:
				printf( "[connection] incoming connection: %s\n", packet->playerId.ToString() );
				break;

			case ID_NEW_INCOMING_CONNECTION:
			{
				printf( "[join] player %u connected: %s\n", ( unsigned int ) packet->playerIndex, packet->playerId.ToString() );
				// a real server does this on the ClientJoin RPC, without it RakNet kicks the player after 30 seconds
				RakPeer::RemoteSystemStruct *remoteSystem = server->GetRemoteSystemFromPlayerID( packet->playerId );
				if ( remoteSystem )
					remoteSystem->remoteStateBytes[ 2 ] = 1;
				break;
			}

			case ID_DISCONNECTION_NOTIFICATION:
				printf( "[part] player %u left\n", ( unsigned int ) packet->playerIndex );
				break;

			case ID_CONNECTION_LOST:
				printf( "[part] player %u timed out\n", ( unsigned int ) packet->playerIndex );
				break;

			case ID_RECEIVED_STATIC_DATA:
				break;

			default:
				printf( "packet %u from player %u, %u bytes\n", ( unsigned int ) packet->data[ 0 ], ( unsigned int ) packet->playerIndex, ( unsigned int ) packet->length );
				break;
			}
			server->DeallocatePacket( packet );
		}
		SleepMs( 10 );
	}
}
