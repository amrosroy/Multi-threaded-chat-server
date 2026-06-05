#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>

using namespace std;

int main()
{
    int serverSocket;

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr;

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket,
         (sockaddr*)&serverAddr,
         sizeof(serverAddr));

    listen(serverSocket, 5);

    cout << "Server waiting...\n";

    sockaddr_in clientAddr;
    socklen_t clientSize = sizeof(clientAddr);

    int clientSocket =
        accept(serverSocket,
               (sockaddr*)&clientAddr,
               &clientSize);

    cout << "Client Connected!\n";

    char buffer[1024];

    recv(clientSocket,
         buffer,
         sizeof(buffer),
         0);

    cout << "Message: " << buffer << endl;

    close(clientSocket);
    close(serverSocket);

    return 0;
}