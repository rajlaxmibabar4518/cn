#include <iostream>
#include <string>
#include <winsock2.h>

using namespace std;

#define PORT 8080

string XOR(string a, string b)
{
    string result = "";

    for (int i = 1; i < b.length(); i++)
        result += (a[i] == b[i]) ? '0' : '1';

    return result;
}

string calculateCRC(string data, string divisor)
{
    int n = divisor.length();

    string temp = data.substr(0, n);
    int index = n;

    while (index < data.length())
    {
        if (temp[0] == '1')
            temp = XOR(divisor, temp);
        else
            temp = XOR(string(n, '0'), temp);

        temp += data[index];
        index++;
    }

    if (temp[0] == '1')
        temp = XOR(divisor, temp);
    else
        temp = XOR(string(n, '0'), temp);

    return temp;
}

// --------------------------------------------------
// Receive complete string
// --------------------------------------------------
bool receiveString(SOCKET socket, string &data)
{
    int length;

    // Receive length
    int received = recv(
        socket,
        (char*)&length,
        sizeof(length),
        0
    );

    if (received <= 0)
        return false;

    data.resize(length);

    int totalReceived = 0;

    while (totalReceived < length)
    {
        int bytes = recv(
            socket,
            &data[totalReceived],
            length - totalReceived,
            0
        );

        if (bytes <= 0)
            return false;

        totalReceived += bytes;
    }

    return true;
}

int main()
{
    cout << "=====================================\n";
    cout << "          CRC RECEIVER\n";
    cout << "=====================================\n\n";

    // ------------------------------------------------
    // Initialize Winsock
    // ------------------------------------------------
    WSADATA w;

    if (WSAStartup(
            MAKEWORD(2, 2),
            &w) != 0)
    {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    // ------------------------------------------------
    // Create server socket
    // ------------------------------------------------
    SOCKET serverSocket = socket(
        AF_INET,
        SOCK_STREAM,
        0
    );

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed!\n";

        WSACleanup();
        return 1;
    }

    // ------------------------------------------------
    // Server address
    // ------------------------------------------------
    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    // ------------------------------------------------
    // Bind
    // ------------------------------------------------
    if (bind(
            serverSocket,
            (sockaddr*)&serverAddress,
            sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Bind failed!\n";

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    // ------------------------------------------------
    // Listen
    // ------------------------------------------------
    if (listen(serverSocket, 1) == SOCKET_ERROR)
    {
        cout << "Listen failed!\n";

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    cout << "Waiting for Sender...\n";

    // ------------------------------------------------
    // Accept sender
    // ------------------------------------------------
    sockaddr_in clientAddress{};
    int clientSize = sizeof(clientAddress);

    SOCKET clientSocket = accept(
        serverSocket,
        (sockaddr*)&clientAddress,
        &clientSize
    );

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Accept failed!\n";

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    cout << "Sender connected!\n";

    // ------------------------------------------------
    // Receive generator polynomial
    // ------------------------------------------------
    string divisor;

    if (!receiveString(
            clientSocket,
            divisor))
    {
        cout << "Failed to receive divisor!\n";

        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    // ------------------------------------------------
    // Receive transmitted code
    // ------------------------------------------------
    string received;

    if (!receiveString(
            clientSocket,
            received))
    {
        cout << "Failed to receive data!\n";

        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    // ------------------------------------------------
    // Display received information
    // ------------------------------------------------
    cout << "\n=====================================\n";
    cout << "         RECEIVED DATA\n";
    cout << "=====================================\n";

    cout << "Generator Polynomial: "
         << divisor << endl;

    cout << "Received Code: "
         << received << endl;

    // ------------------------------------------------
    // Receiver side CRC calculation
    // ------------------------------------------------
    string remainder =
        calculateCRC(received, divisor);

    cout << "\nCRC Remainder: "
         << remainder << endl;

    // ------------------------------------------------
    // Check remainder
    // ------------------------------------------------
    bool error = false;

    for (char bit : remainder)
    {
        if (bit == '1')
        {
            error = true;
            break;
        }
    }

    // ------------------------------------------------
    // Display result
    // ------------------------------------------------
    cout << "\n=====================================\n";

    if (error)
    {
        cout << "       ERROR DETECTED!\n";
        cout << "=====================================\n";

        cout << "\nReceived data is corrupted.\n";
        cout << "CRC remainder contains 1.\n";
    }
    else
    {
        cout << "       NO ERROR DETECTED!\n";
        cout << "=====================================\n";

        cout << "\nData received correctly.\n";
        cout << "CRC remainder is all zeros.\n";
    }

    closesocket(clientSocket);
    closesocket(serverSocket);

    WSACleanup();

    return 0;
}