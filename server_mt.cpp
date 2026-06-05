#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <cstring>
#include <algorithm>
#include <unordered_map>
#include <unistd.h>
#include <arpa/inet.h>
#include <cctype>

using namespace std;

vector<int> clients;
unordered_map<int, string> usernames;
unordered_map<string, int> userSockets;
mutex clientsMutex;

string trim(string s)
{
    size_t start = s.find_first_not_of(" \t\n\r");
    size_t end = s.find_last_not_of(" \t\n\r");

    if(start == string::npos)
        return "";

    return s.substr(start, end - start + 1);
}

void broadcastMessage(const string& message, int senderSocket)
{
    vector<int> clientsCopy;

    {
        lock_guard<mutex> lock(clientsMutex);
        clientsCopy = clients;
    }

    for (int client : clientsCopy)
    {
        if (client != senderSocket)
            send(client, message.c_str(), message.size() + 1, 0);
    }
}

void removeClient(int clientSocket)
{
    lock_guard<mutex> lock(clientsMutex);

    string username = usernames[clientSocket];

    clients.erase(remove(clients.begin(), clients.end(), clientSocket), clients.end());
    usernames.erase(clientSocket);
    userSockets.erase(username);
}

void sendUserList(int clientSocket)
{
    string list = "Online users:\n";

    lock_guard<mutex> lock(clientsMutex);

    for (auto &user : userSockets)
        list += "- " + user.first + "\n";

    send(clientSocket, list.c_str(), list.size() + 1, 0);
}

void sendPrivateMessage(const string& sender,
                        const string& receiver,
                        const string& message)
{
    lock_guard<mutex> lock(clientsMutex);

    auto receiverIt = userSockets.find(receiver);

    if (receiverIt == userSockets.end())
    {
        auto senderIt = userSockets.find(sender);

        if (senderIt != userSockets.end())
        {
            string error = "User not found.";
            send(senderIt->second, error.c_str(), error.size() + 1, 0);
        }

        return;
    }

    string privateMsg = "[Private] " + sender + ": " + message;

    send(receiverIt->second,
         privateMsg.c_str(),
         privateMsg.size() + 1,
         0);

    auto senderIt = userSockets.find(sender);

    if (senderIt != userSockets.end())
    {
        string confirmation = "[Private to " + receiver + "] " + message;

        send(senderIt->second,
             confirmation.c_str(),
             confirmation.size() + 1,
             0);
    }
}

void handleClient(int clientSocket, string username)
{
    char buffer[1024];

    string joinMsg = username + " joined the chat";
    cout << joinMsg << endl;
    broadcastMessage(joinMsg, clientSocket);

    while (true)
    {
        memset(buffer, 0, sizeof(buffer));

        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);

        if (bytesReceived == 0)
        {
            cout << username << " disconnected" << endl;
            break;
        }

        if (bytesReceived < 0)
        {
            perror("recv failed");
            break;
        }

        string msg(buffer);

        if (msg == "/exit")
            break;

        if (msg == "/users")
        {
            sendUserList(clientSocket);
            continue;
        }

        if (msg.rfind("/msg ", 0) == 0)
        {
            size_t secondSpace = msg.find(' ', 5);

            if (secondSpace == string::npos)
            {
                string error = "Usage: /msg username message";
                send(clientSocket, error.c_str(), error.size() + 1, 0);
                continue;
            }

            string targetUser = msg.substr(5, secondSpace - 5);
            string privateText = msg.substr(secondSpace + 1);

            if (targetUser == username)
            {
                string error = "You cannot message yourself.";
                send(clientSocket, error.c_str(), error.size() + 1, 0);
                continue;
            }

            sendPrivateMessage(username, targetUser, privateText);
            continue;
        }

        string finalMsg = username + ": " + msg;

        cout << finalMsg << endl;
        broadcastMessage(finalMsg, clientSocket);
    }

    string leaveMsg = username + " left the chat";
    cout << leaveMsg << endl;

    broadcastMessage(leaveMsg, clientSocket);
    removeClient(clientSocket);
    close(clientSocket);
}

int main()
{
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket < 0)
    {
        perror("socket failed");
        return 1;
    }

    int opt = 1;

    if (setsockopt(serverSocket,
                    SOL_SOCKET,
                    SO_REUSEADDR,
                    &opt,
                    sizeof(opt)) < 0)
    {
        perror("setsockopt failed");
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0)
    {
        perror("bind failed");
        return 1;
    }

    if (listen(serverSocket, 5) < 0)
    {
        perror("listen failed");
        return 1;
    }

    cout << "Server started on port 8080..." << endl;

    while (true)
    {
        sockaddr_in clientAddr;
        socklen_t clientSize = sizeof(clientAddr);

        int clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientSize);

        if (clientSocket < 0)
        {
            perror("accept failed");
            continue;
        }

        string username;

        while (true)
        {
            char nameBuffer[100] = {0};

            int bytesReceived = recv(clientSocket, nameBuffer, sizeof(nameBuffer), 0);

            if (bytesReceived <= 0)
            {
                close(clientSocket);
                username.clear();
                break;
            }

            username = trim(nameBuffer);

            if (username.empty())
            {
                string response = "USERNAME_EMPTY";
                send(clientSocket, response.c_str(), response.size() + 1, 0);
                continue;
            }

            bool exists;

            {
                lock_guard<mutex> lock(clientsMutex);
                exists = userSockets.find(username) != userSockets.end();
            }

            if (!exists)
            {
                send(clientSocket, "USERNAME_OK", 12, 0);

                {
                    lock_guard<mutex> lock(clientsMutex);
                    clients.push_back(clientSocket);
                    usernames[clientSocket] = username;
                    userSockets[username] = clientSocket;
                }

                break;
            }

            send(clientSocket, "USERNAME_TAKEN", 16, 0);
        }

        if (username.empty())
            continue;

        thread t(handleClient, clientSocket, username);
        t.detach();
    }

    close(serverSocket);
    return 0;
}