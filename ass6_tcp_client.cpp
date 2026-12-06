#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

#define PORT 5000
#define BUFFER_SIZE 4096

bool sendAll(SOCKET s, const char *data, int len)
{
    int total = 0;

    while (total < len)
    {
        int n = send(s, data + total, len - total, 0);

        if (n == SOCKET_ERROR)
        {
            return false;
        }

        total += n;
    }

    return true;
}

bool sendLine(SOCKET s, const string &msg)
{
    string data = msg + "\n";
    return sendAll(s, data.c_str(), static_cast<int>(data.size()));
}

bool recvLine(SOCKET s, string &msg)
{
    char c;
    msg.clear();

    while (true)
    {
        int n = recv(s, &c, 1, 0);

        if (n <= 0)
        {
            return false;
        }

        if (c == '\n')
        {
            break;
        }

        msg += c;
    }

    return true;
}

void hello(SOCKET s)
{
    if (!sendLine(s, "HELLO"))
    {
        cout << "Failed to send command." << endl;
        return;
    }

    if (!sendLine(s, "Hello Server!"))
    {
        cout << "Failed to send message." << endl;
        return;
    }

    string response;

    if (recvLine(s, response))
    {
        cout << "Server says: " << response << endl;
    }
    else
    {
        cout << "Failed to receive response." << endl;
    }
}

void arithmetic(SOCKET s)
{
    double a;
    double b;
    char op;

    cout << "Enter first number: ";
    cin >> a;

    cout << "Enter operator (+, -, *, /): ";
    cin >> op;

    cout << "Enter second number: ";
    cin >> b;

    if (!sendLine(s, "ARITHMETIC"))
    {
        cout << "Failed to send command." << endl;
        return;
    }

    string expression = to_string(a) + " " + string(1, op) + " " + to_string(b);

    if (!sendLine(s, expression))
    {
        cout << "Failed to send expression." << endl;
        return;
    }

    string response;

    if (recvLine(s, response))
    {
        cout << "Server: " << response << endl;
    }
    else
    {
        cout << "Failed to receive result." << endl;
    }
}

void trig(SOCKET s)
{
    string functionName;
    double angle;

    cout << "Enter function (sin/cos/tan): ";
    cin >> functionName;

    cout << "Enter angle in degrees: ";
    cin >> angle;

    if (!sendLine(s, "TRIG"))
    {
        cout << "Failed to send command." << endl;
        return;
    }

    string request = functionName + " " + to_string(angle);

    if (!sendLine(s, request))
    {
        cout << "Failed to send request." << endl;
        return;
    }

    string response;

    if (recvLine(s, response))
    {
        cout << "Server: " << response << endl;
    }
    else
    {
        cout << "Failed to receive result." << endl;
    }
}

void receiveFile(SOCKET s)
{
    string fileName;

    cout << "Enter filename: ";
    cin >> fileName;

    if (!sendLine(s, "FILE"))
    {
        cout << "Failed to send FILE command." << endl;
        return;
    }

    if (!sendLine(s, fileName))
    {
        cout << "Failed to send filename." << endl;
        return;
    }

    string status;

    if (!recvLine(s, status))
    {
        cout << "Failed to receive file status." << endl;
        return;
    }

    if (status == "ERROR")
    {
        string errorMessage;

        if (recvLine(s, errorMessage))
        {
            cout << "Server: " << errorMessage << endl;
        }

        return;
    }

    if (status != "OK")
    {
        cout << "Unexpected response from server." << endl;
        return;
    }

    string sizeText;

    if (!recvLine(s, sizeText))
    {
        cout << "Failed to receive file size." << endl;
        return;
    }

    long long fileSize;

    try
    {
        fileSize = stoll(sizeText);
    }
    catch (...)
    {
        cout << "Invalid file size received." << endl;
        return;
    }

    string outputFileName = "received_" + fileName;
    ofstream outputFile(outputFileName, ios::binary);

    if (!outputFile)
    {
        cout << "Could not create output file." << endl;
        return;
    }

    char buffer[BUFFER_SIZE];
    long long totalReceived = 0;

    cout << "Receiving file..." << endl;

    while (totalReceived < fileSize)
    {
        long long remaining = fileSize - totalReceived;
        int bytesToReceive = static_cast<int>(min(static_cast<long long>(BUFFER_SIZE), remaining));
        int bytesReceived = recv(s, buffer, bytesToReceive, 0);

        if (bytesReceived <= 0)
        {
            cout << "File transfer interrupted." << endl;
            outputFile.close();
            return;
        }

        outputFile.write(buffer, bytesReceived);
        totalReceived += bytesReceived;
    }

    outputFile.close();

    cout << "File received successfully!" << endl;
    cout << "Saved as: " << outputFileName << endl;
}

int main()
{
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "WSAStartup failed." << endl;
        return 1;
    }

    SOCKET client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (client == INVALID_SOCKET)
    {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};

    server.sin_family = AF_INET;

    const char *SERVER_IP = "10.48.199.56";

    server.sin_addr.s_addr = inet_addr(SERVER_IP);

    if (server.sin_addr.s_addr == INADDR_NONE)
    {
        cout << "Invalid server IP address." << endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    server.sin_port = htons(PORT);

    cout << "Connecting to server..." << endl;

    if (connect(client, reinterpret_cast<sockaddr *>(&server), sizeof(server)) == SOCKET_ERROR)
    {
        cout << "Connection failed." << endl;
        cout << "Check:" << endl;
        cout << "1. Server is running." << endl;
        cout << "2. Server IP address is correct." << endl;
        cout << "3. Port number is 5000." << endl;
        cout << "4. Firewall allows the connection." << endl;

        closesocket(client);
        WSACleanup();
        return 1;
    }

    cout << "====================================" << endl;
    cout << "     CONNECTED TO TCP SERVER" << endl;
    cout << "====================================" << endl;

    int choice;

    while (true)
    {
        cout << endl;
        cout << "====================================" << endl;
        cout << "          TCP CLIENT MENU" << endl;
        cout << "====================================" << endl;
        cout << "1. Say Hello" << endl;
        cout << "2. File Transfer" << endl;
        cout << "3. Arithmetic" << endl;
        cout << "4. Trigonometry" << endl;
        cout << "5. Exit" << endl;
        cout << "------------------------------------" << endl;
        cout << "Enter choice: ";
        cin >> choice;

        if (choice == 1)
        {
            hello(client);
        }
        else if (choice == 2)
        {
            receiveFile(client);
        }
        else if (choice == 3)
        {
            arithmetic(client);
        }
        else if (choice == 4)
        {
            trig(client);
        }
        else if (choice == 5)
        {
            sendLine(client, "EXIT");
            cout << "Disconnecting from server..." << endl;
            break;
        }
        else
        {
            cout << "Invalid choice." << endl;
        }
    }

    shutdown(client, SD_BOTH);
    closesocket(client);
    WSACleanup();

    cout << "Client shut down successfully." << endl;

    return 0;
}