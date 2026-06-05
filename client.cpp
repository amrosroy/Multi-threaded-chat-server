#include <iostream>
#include <thread>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>

using namespace std;

bool connected = true;

void receiveMessages(int clientSocket)
{
    char buffer[1024];

    while (connected)
    {
        memset(buffer, 0, sizeof(buffer));

        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);

        if (bytesReceived == 0)
        {
            cout << "\nDisconnected from server." << endl;
            connected = false;
            break;
        }

        if (bytesReceived < 0)
        {
            perror("recv failed");
            connected = false;
            break;
        }

        cout << "\n" << buffer << endl;
    }
}

int main()
{
    int clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket < 0)
    {
        perror("socket failed");
        return 1;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0)
    {
        perror("connect failed");
        return 1;
    }

    string username;

    while (true)
    {
        cout << "Enter your name: ";
        getline(cin, username);

        send(clientSocket, username.c_str(), username.size() + 1, 0);
        if (!connected)
            break;

        char response[100] = {0};
        recv(clientSocket, response, sizeof(response), 0);

        if (string(response) == "USERNAME_EMPTY")
        {
            cout << "Username cannot be empty.\n";
            continue;
        }

        if (string(response) == "USERNAME_OK")
            break;

        cout << "Username already exists. Try again.\n";
    }

    cout << "\nConnected to server." << endl;
    cout << "Commands:\n";
    cout << "/users\n";
    cout << "/msg username message\n";
    cout << "/exit\n\n";

    thread receiver(receiveMessages, clientSocket);

    string msg;

    while (true)
    {
        getline(cin, msg);

        send(clientSocket, msg.c_str(), msg.size() + 1, 0);

        if (!connected){
            break;
        }
        
        if (msg == "/exit"){
            break;
        }
    }

    close(clientSocket);
    receiver.join();

    return 0;
}