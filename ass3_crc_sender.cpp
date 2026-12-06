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
// Send complete string
// --------------------------------------------------
bool sendString(SOCKET socket, string data)
{
    int length = data.length();

    // First send length
    if (send(socket,
             (char*)&length,
             sizeof(length),
             0) == SOCKET_ERROR)
    {
        return false;
    }

    // Then send actual string
    int totalSent = 0;

    while (totalSent < length)
    {
        int sent = send(
            socket,
            data.c_str() + totalSent,
            length - totalSent,
            0
        );

        if (sent == SOCKET_ERROR)
            return false;

        totalSent += sent;
    }

    return true;
}

int main()
{
    cout << "=====================================\n";
    cout << "           CRC SENDER\n";
    cout << "=====================================\n\n";

    // ------------------------------------------------
    // Input data
    // ------------------------------------------------
    string data;
    string divisor;

    cout << "Enter data bits: ";
    cin >> data;

    cout << "Enter generator polynomial: ";
    cin >> divisor;

    // ------------------------------------------------
    // Adding zeros
    // ------------------------------------------------
    string appendedData =
        data + string(divisor.length() - 1, '0');

    // ------------------------------------------------
    // Calculate CRC
    // ------------------------------------------------
    string crc =
        calculateCRC(appendedData, divisor);

    cout << "\nCRC Remainder: "
         << crc << endl;

    // ------------------------------------------------
    // Create transmitted code
    // ------------------------------------------------
    string transmittedData =
        data + crc;

    cout << "Transmitted Code: "
         << transmittedData << endl;

    // ------------------------------------------------
    // Optional error introduction
    // ------------------------------------------------
    int choice;

    cout << "\nDo you want to introduce an error?\n";
    cout << "1. Yes\n";
    cout << "0. No\n";
    cout << "Enter choice: ";

    cin >> choice;

    if (choice == 1)
    {
        int position;

        cout << "Enter bit position to flip (1-"
             << transmittedData.length()
             << "): ";

        cin >> position;

        if (position >= 1 &&
            position <= transmittedData.length())
        {
            // Flip the selected bit
            if (transmittedData[position - 1] == '0')
                transmittedData[position - 1] = '1';
            else
                transmittedData[position - 1] = '0';

            cout << "\nError introduced at position "
                 << position << endl;

            cout << "Corrupted Code: "
                 << transmittedData << endl;
        }
        else
        {
            cout << "Invalid position!\n";
            return 0;
        }
    }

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
    // Create socket
    // ------------------------------------------------
    SOCKET clientSocket = socket(
        AF_INET,
        SOCK_STREAM,
        0
    );

    if (clientSocket == INVALID_SOCKET)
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
    serverAddress.sin_port = htons(PORT);

    serverAddress.sin_addr.s_addr =
        inet_addr("127.0.0.1");

    // ------------------------------------------------
    // Connect to receiver
    // ------------------------------------------------
    cout << "\nConnecting to Receiver...\n";

    while (connect(
        clientSocket,
        (sockaddr*)&serverAddress,
        sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Waiting for Receiver...\n";
        Sleep(1000);
    }

    cout << "Connected to Receiver!\n";

    // ------------------------------------------------
    // Send generator polynomial
    // ------------------------------------------------
    if (!sendString(clientSocket, divisor))
    {
        cout << "Failed to send divisor!\n";

        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    // ------------------------------------------------
    // Send transmitted code
    // ------------------------------------------------
    if (!sendString(clientSocket, transmittedData))
    {
        cout << "Failed to send transmitted code!\n";

        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    cout << "\n=====================================\n";
    cout << "   CRC DATA SENT SUCCESSFULLY\n";
    cout << "=====================================\n";

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}