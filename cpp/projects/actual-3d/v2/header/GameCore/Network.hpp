#pragma once
#include <iostream>
#include <SDL2/SDL_net.h>
#include <cstring>

IPaddress serverIp;
TCPsocket server;
TCPsocket client;
const char* serverText = "Hello Client!!!\n";
const int SERVER_TCP_PORT = 12345;
const char* SERVER_IP_ADDRESS = "localhost";
bool IsServer = false;

//Server
void StartServer() {
	SDLNet_ResolveHost(&serverIp, NULL, SERVER_TCP_PORT);
	server = SDLNet_TCP_Open(&serverIp);
	LogConsole("Server started on port " + to_string(SERVER_TCP_PORT));
}

void UpdateServer() {
	client = SDLNet_TCP_Accept(server);
	if (client) {
		SDLNet_TCP_Send(client, serverText, strlen(serverText) + 1);
		SDLNet_TCP_Close(client);
	}
}

void EndServer() {
	SDLNet_TCP_Close(server);
}

//Client
IPaddress clientIp;
TCPsocket connection;
char clientText[100];

void StartClient() {
	SDLNet_ResolveHost(&clientIp, SERVER_IP_ADDRESS, SERVER_TCP_PORT);
	connection = SDLNet_TCP_Open(&clientIp);
}

void UpdateClient() {
	if (connection) {
		SDLNet_TCP_Recv(connection, clientText, 100);
		LogConsole(clientText);
	}
}

void EndClient() {
	SDLNet_TCP_Close(connection);
}


//Network
void StartNetwork() {
	if (SDLNet_Init() != 0) 
	{ 
		LogConsole("SDLNet_Init Error: " + string(SDLNet_GetError()));
	}
	StartClient();
	if (!connection) {
		StartServer();
		IsServer = true;
	}
}

void UpdateNetwork(){
	if (IsServer)
		UpdateServer();
	else
		UpdateClient();
}

void EndNetwork() {
	if (IsServer)
		EndServer();
	else
		EndClient();
	SDLNet_Quit();
}