#include "RakNetworkFactory.h"
#include "RakServerInterface.h"
#include "RakClientInterface.h"
#include "GetTime.h"
#include "PacketEnumerations.h"
#include "BitStream.h"
#include <cstdio>
#include <memory.h>
#include <cstring>
#include <stdlib.h>
#include <random>

static std::mt19937 randomGenerator;

static char *ReadLine(char *buffer, size_t size)
{
	if (!fgets(buffer, (int)size, stdin))
		return 0;
	buffer[strcspn(buffer, "\r\n")]=0;
	return buffer;
}


#ifdef _WIN32
#include <conio.h>
#include <windows.h> // Sleep
#else
#include <unistd.h> // usleep
#include <sys/select.h>

static int kbhit(void)
{
	fd_set readSet;
	struct timeval timeout = {0, 0};
	FD_ZERO(&readSet);
	FD_SET(0, &readSet);
	return select(1, &readSet, 0, 0, &timeout)>0;
}

#define getch getchar
#endif

int main(void)
{
	RakPeerInterface *sender, *receiver;
	unsigned int packetNumber[32], receivedPacketNumber, receivedTime;
	char str[256];
	char ip[32];
	RakNetTime sendInterval, nextSend, currentTime, quitTime;
	unsigned short remotePort, localPort;
	unsigned char streamNumber;
	RakNet::BitStream bitStream;
	Packet *packet;

	for (int i=0; i < 32; i++)
		packetNumber[i]=0;
	
	printf("This project tests RakNet's reliable ordered sending system.\n");
	printf("Difficulty: Beginner\n\n");

	printf("Act as (s)ender or (r)eceiver?\n");
	ReadLine(str, sizeof(str));
	if (str[0]==0)
		return 1;

	if (str[0]=='s' || str[0]=='S')
	{
		sender = RakNetworkFactory::GetRakPeerInterface();
		receiver = 0;

		printf("Enter number of ms to pass between sends: ");
		ReadLine(str, sizeof(str));
		if (str[0]==0)
			sendInterval=10;
		else
			sendInterval=atoi(str);

		printf("Enter remote IP: ");
		ReadLine(ip, sizeof(ip));
		if (ip[0]==0)
			strcpy(ip, "127.0.0.1");
		
		printf("Enter remote port: ");
		ReadLine(str, sizeof(str));
		if (str[0]==0)
			strcpy(str, "60000");
		remotePort=atoi(str);

		printf("Enter local port: ");
		ReadLine(str, sizeof(str));
		if (str[0]==0)
			strcpy(str, "0");
		localPort=atoi(str);


		printf("Connecting...\n");
		sender->Initialize(1, localPort, 0);
		sender->Connect(ip, remotePort, 0, 0);
	}
	else
	{
		receiver = RakNetworkFactory::GetRakPeerInterface();
		sender=0;

		printf("Enter local port: ");
		ReadLine(str, sizeof(str));
		if (str[0]==0)
			strcpy(str, "60000");
		localPort=atoi(str);

		printf("Waiting for connections...\n");
		receiver->Initialize(32, localPort, 0);
		receiver->SetMaximumIncomingConnections(32);
	}

	//if (sender)
	//	sender->ApplyNetworkSimulator(128000, 50, 100);
	//if (receiver)
		//receiver->ApplyNetworkSimulator(128000, 50, 100);

	
	printf("How long to run this test for, in seconds?\n");
	ReadLine(str, sizeof(str));
	if (str[0]==0)
		strcpy(str, "60");
	
	currentTime = RakNet::GetTime();
	quitTime = atoi(str) * 1000 + currentTime;

	nextSend=currentTime;

	printf("Test running.\n");

	while (currentTime < quitTime)
	{
		if (kbhit())
		{
			int ch=getch();
			if (ch=='q')
				return 1;
			else if (ch==' ')
			{
				RakNetStatisticsStruct *rss;
				char message[2048];
				if (sender)
					rss=sender->GetStatistics(sender->GetPlayerIDFromIndex(0));
				else
					rss=receiver->GetStatistics(receiver->GetPlayerIDFromIndex(0));
				StatisticsToString(rss, message, 2);
				printf("%s", message);
			}
		}
		if (sender)
		{
			packet = sender->Receive();
			while (packet)
			{
				// PARSE TYPES
				switch(packet->data[0])
				{
				case ID_CONNECTION_REQUEST_ACCEPTED:
					printf("ID_CONNECTION_REQUEST_ACCEPTED\n");
					break;
				case ID_NO_FREE_INCOMING_CONNECTIONS:
					printf("ID_NO_FREE_INCOMING_CONNECTIONS\n");
					break;
				case ID_DISCONNECTION_NOTIFICATION:
					printf("ID_DISCONNECTION_NOTIFICATION\n");
					break;
				case ID_CONNECTION_LOST:
					printf("ID_CONNECTION_LOST\n");
					break;
				case ID_CONNECTION_ATTEMPT_FAILED:
					printf("Connection attempt failed\n");
					break;
				}

				sender->DeallocatePacket(packet);
				packet = sender->Receive();
			}
			
			while (currentTime > nextSend)
			{
				streamNumber=0;
			//	streamNumber = randomGenerator() % 32;
				// Do the send
				bitStream.Reset();
				bitStream.Write((unsigned char) (ID_RESERVED9+1));
				bitStream.Write(packetNumber[streamNumber]++);
				bitStream.Write(streamNumber);
				bitStream.Write(currentTime);
				char *pad;
				int padLength = (randomGenerator() % 1000) + 1;
				pad = new char [padLength];
				bitStream.Write(pad, padLength);
				delete [] pad;
				// Send on a random priority with a random stream
				if (sender->Send(&bitStream, HIGH_PRIORITY, (PacketReliability) (RELIABLE + (randomGenerator() %2)) ,streamNumber, UNASSIGNED_PLAYER_ID, true)==false)
					packetNumber[streamNumber]--; // Didn't finish connecting yet?

				nextSend+=sendInterval;
			}
		}
		else
		{
			packet = receiver->Receive();
			while (packet)
			{
				switch(packet->data[0])
				{
				case ID_NEW_INCOMING_CONNECTION:
					printf("ID_NEW_INCOMING_CONNECTION\n");
					break;
				case ID_DISCONNECTION_NOTIFICATION:
					printf("ID_DISCONNECTION_NOTIFICATION\n");
					break;
				case ID_CONNECTION_LOST:
					printf("ID_CONNECTION_LOST\n");
					break;
				case ID_RESERVED9+1:
					bitStream.Reset();
					bitStream.Write((char*)packet->data, packet->length);
					bitStream.IgnoreBits(8); // Ignore ID_RESERVED9+1
					bitStream.Read(receivedPacketNumber);
					bitStream.Read(streamNumber);
					bitStream.Read(receivedTime);

					if (receivedPacketNumber!=packetNumber[streamNumber])
						printf("ERROR! Expecting %i got %i (channel %i).",packetNumber[streamNumber], receivedPacketNumber, streamNumber);
					else
						printf("Got %i.Channel %i.Len %i.", packetNumber[streamNumber], streamNumber, packet->length);

					printf("Sent=%u Received=%u Diff=%i.\n", receivedTime, currentTime, (int)currentTime - (int) receivedTime);

					packetNumber[streamNumber]++;
					break;
				}

				
				receiver->DeallocatePacket(packet);
				packet = receiver->Receive();
			}
		}

// DO NOT COMMENT OUT THIS SLEEP!
// This sleep keeps RakNet responsive
#ifdef _WIN32
		Sleep(0);
#else
		usleep(0);
#endif
		currentTime=RakNet::GetTime();
	}

	printf("Press any key to continue\n");
	ReadLine(str, sizeof(str));

	if (sender)
		RakNetworkFactory::DestroyRakPeerInterface(sender);
	if (receiver)
		RakNetworkFactory::DestroyRakPeerInterface(receiver);

	return 1;
}