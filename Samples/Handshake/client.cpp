#include "BitStream.h"
#include "DatagramEncryption.h"
#include "PacketEnumerations.h"
#include "RakClientInterface.h"
#include "RakNetworkFactory.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#define SleepMs( ms ) Sleep( ms )
#else
#include <unistd.h>
#define SleepMs( ms ) usleep( ( ms ) * 1000 )
#endif

static const struct
{
	const char *sendKey;
	const char *replyKey;
} authKeyTable[] =
{
#include "authtable.inc"
};

static const char *FindAuthKeyReply( const char *sendKey )
{
	for ( unsigned int i = 0; i < sizeof( authKeyTable ) / sizeof( authKeyTable[ 0 ] ); i++ )
		if ( strcmp( authKeyTable[ i ].sendKey, sendKey ) == 0 )
			return authKeyTable[ i ].replyKey;
	return 0;
}

// The game computes the reply from GTA itself, here it comes from the table.
static void AnswerAuthKey( RakClientInterface *client, Packet *packet )
{
	RakNet::BitStream input( packet->data, ( int ) packet->length, false );
	unsigned char packetId = 0, keyLength = 0;
	char key[ 260 ];
	input.Read( packetId );
	input.Read( keyLength );
	input.Read( key, keyLength );
	key[ keyLength ] = 0;

	const char *reply = FindAuthKeyReply( key );
	if ( reply == 0 )
	{
		printf( "Unknown auth key %s\n", key );
		return;
	}
	printf( "Auth key %s, reply %s\n", key, reply );

	unsigned char replyLength = ( unsigned char ) strlen( reply );
	RakNet::BitStream output;
	output.Write( ( unsigned char ) ID_AUTH_KEY );
	output.Write( replyLength );
	output.Write( reply, replyLength );
	client->Send( &output, SYSTEM_PRIORITY, RELIABLE, 0 );
}

int main( int argc, char **argv )
{
	setvbuf( stdout, 0, _IONBF, 0 );

	const char *host = "127.0.0.1";
	unsigned short port = 7777;
	if ( argc > 1 )
		host = argv[ 1 ];
	if ( argc > 2 )
		port = ( unsigned short ) atoi( argv[ 2 ] );
	if ( port == 0 )
	{
		printf( "Usage: HandshakeClient [host] [port]\n" );
		return 1;
	}

	SetDatagramPort( port );

	RakClientInterface *client = RakNetworkFactory::GetRakClientInterface();
	if ( !client->Connect( host, port, 0, 0, 5 ) )
	{
		printf( "Cannot connect to %s:%u\n", host, ( unsigned int ) port );
		RakNetworkFactory::DestroyRakClientInterface( client );
		return 1;
	}
	printf( "Connecting to %s:%u...\n", host, ( unsigned int ) port );

	bool running = true;
	while ( running )
	{
		Packet *packet;
		while ( ( packet = client->Receive() ) != 0 )
		{
			switch ( packet->data[ 0 ] )
			{
			case ID_AUTH_KEY:
				AnswerAuthKey( client, packet );
				break;

			case ID_CONNECTION_REQUEST_ACCEPTED:
			{
				RakNet::BitStream input( packet->data, ( int ) packet->length, false );
				unsigned char packetId;
				unsigned int address, challenge;
				unsigned short remotePort;
				PlayerIndex playerIndex;
				input.Read( packetId );
				input.Read( address );
				input.Read( remotePort );
				input.Read( playerIndex );
				input.Read( challenge );
				printf( "Connected: player %u, challenge 0x%08x. Ctrl+C to quit.\n", ( unsigned int ) playerIndex, challenge );
				break;
			}

			case ID_CONNECTION_ATTEMPT_FAILED:
				printf( "The server did not answer.\n" );
				running = false;
				break;

			case ID_NO_FREE_INCOMING_CONNECTIONS:
				printf( "The server is full.\n" );
				running = false;
				break;

			case ID_CONNECTION_BANNED:
				printf( "Banned from the server.\n" );
				running = false;
				break;

			case ID_INVALID_PASSWORD:
				printf( "Wrong server password.\n" );
				running = false;
				break;

			case ID_DISCONNECTION_NOTIFICATION:
				printf( "The server closed the connection.\n" );
				running = false;
				break;

			case ID_CONNECTION_LOST:
				printf( "Lost the connection.\n" );
				running = false;
				break;

			case ID_RECEIVED_STATIC_DATA:
				break;

			default:
				printf( "packet %u, %u bytes\n", ( unsigned int ) packet->data[ 0 ], ( unsigned int ) packet->length );
				break;
			}
			client->DeallocatePacket( packet );
		}
		SleepMs( 10 );
	}

	client->Disconnect( 300 );
	RakNetworkFactory::DestroyRakClientInterface( client );
	return 0;
}
