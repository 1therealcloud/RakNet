#include "RakServer.h"
#include "RakClient.h"
#include "RakNetworkFactory.h"
#include "BitStream.h"
#include "NetworkTypes.h"
#include <chrono>
#include <thread>
#include <stdio.h>
#include <string.h>

static char *ReadLine(char *buffer, size_t size)
{
	if (!fgets(buffer, (int)size, stdin))
		return 0;
	buffer[strcspn(buffer, "\r\n")]=0;
	return buffer;
}

using namespace RakNet;

RakClientInterface *rakClient;
RakServerInterface *rakServer;
bool quit;
char serverRpcId=101;
char clientRpcId=102;

void serverRPC(RPCParameters *rpcParameters)
{
	if (rpcParameters->input)
		printf("In serverRPC Message = %s\n", rpcParameters->input);
	else
		printf("In serverRPC no input");

	rakServer->RPC(&clientRpcId, "From serverRPC", (int) (strlen("From serverRPC")+1)*8, HIGH_PRIORITY, RELIABLE, 0, rpcParameters->sender, false, false, UNASSIGNED_NETWORK_ID, 0);
	std::this_thread::sleep_for( std::chrono::milliseconds( 1000 ) );
	quit=true;
}

void clientRPC(RPCParameters *rpcParameters)
{
	if (rpcParameters->input)
		printf("In clientRPC Message = %s\n", rpcParameters->input);
	else
		printf("In clientRPC no input");
	quit=true;
}

int main(void)
{
	bool isServer;
	//int state=1;
	char str[256];
	//RakNetTime nextActionTime;

	printf("A sample of how to use remote procedure calls.\n");
	printf("This only demonstrates calling C style functions. See 'ObjectMemberRPC'\n");
	printf("to call class instance member functions.\n");
	printf("Difficulty: Intermediate\n\n");

	printf("Act as (s)erver or (c)lient?\n");
	ReadLine(str, sizeof(str));
	if (str[0]==0)
		return 1;

	if (str[0]=='s' || str[0]=='S')
	{
		isServer=true;
	}
	else
	{
		isServer=false;
	}

	if (isServer)
	{
		rakServer=RakNetworkFactory::GetRakServerInterface();
		rakServer->RegisterAsRemoteProcedureCall(&serverRpcId, serverRPC);
		rakServer->Start(32,0,30,2000);
	}
	else
	{
		rakClient=RakNetworkFactory::GetRakClientInterface();

		// You can register a function anytime
		// Note that although you are passing a function pointer, the name you are passing matters.  The macro uses
		// this name as a unique identifier.  Don't do *f = clientRPC and then register f
		rakClient->RegisterAsRemoteProcedureCall(&clientRpcId, clientRPC);
		rakClient->Connect("127.0.0.1", 2000, 2100, 0, 30);
	}	
		

	printf("RPC demo\n");

	bool sent=false;
	quit=false;
	while (!quit)
	{
		if (isServer)
		{
			Packet *packet=rakServer->Receive();
			while (packet)
			{
				rakServer->DeallocatePacket(packet);
				packet=rakServer->Receive();
			}
		}
		else
		{
			Packet *packet=rakClient->Receive();
			while (packet)
			{
				rakClient->DeallocatePacket(packet);
				packet=rakClient->Receive();
			}
		}

		if (isServer==false && sent==false)
		{
			// This shows the first form of RPC, which is just sending a char* and the number of bits
			// used.
			char str[200];
			printf("Enter any text string to show on the server:\n");
			ReadLine(str, sizeof(str));
			// Don't forget that RPC takes bits as the data length, not bytes!
			rakClient->RPC(&serverRpcId,str, (int)((strlen(str)+1)*8), HIGH_PRIORITY, RELIABLE, 0, false, UNASSIGNED_NETWORK_ID,0);
			sent=true;
		}
	}


	printf("Example complete.  Press enter to quit\n");
	ReadLine(str, sizeof(str));

	if (isServer)
	{	rakServer->Disconnect(0);

		rakServer->UnregisterAsRemoteProcedureCall(&serverRpcId);
		RakNetworkFactory::DestroyRakServerInterface(rakServer);
	}
	else
	{
		rakClient->Disconnect(0);

		// This is not necessary since on shutdown everything is unregistered.  This is just here to show usage
		rakClient->UnregisterAsRemoteProcedureCall(&clientRpcId);
		RakNetworkFactory::DestroyRakClientInterface(rakClient);
	}
	

	return 0;
}

