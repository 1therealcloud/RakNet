#ifndef SAMP_SERVER_HOOKS_H
#define SAMP_SERVER_HOOKS_H

// Everything RakNet built with SAMPSRV expects from the server code.

#include "RakServerInterface.h"
#include "SocketLayer.h"

struct ServerSettings
{
	int messageHoleLimit;
	int messagesLimit;
	int acksLimit;
	int playerTimeout;
	int useConnectionCookies;
	int connectionCookieLogging;
	int minConnectionTime;
};

extern ServerSettings serverSettings;

// Called on the RakNet network thread.
typedef bool ( *QueryHandler )( SOCKET socket, const char *request, int length, const sockaddr_in &sender );

// Call before server->Start().
void InstallServerHooks( RakServerInterface *server, unsigned short port );

void SetQueryHandler( QueryHandler handler );

// Until this is called RakNet kicks the player after 30 seconds.
bool SetPlayerJoined( PlayerID playerId );

#endif
