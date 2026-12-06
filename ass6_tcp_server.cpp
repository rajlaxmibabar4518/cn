#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <cmath>
#include <iomanip>
#include <cctype>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

#define PORT 5000
#define BUFFER_SIZE 4096

bool sendAll(SOCKET s, const char* data, int len)
{
    int totalSent = 0;

    while (totalSent < len)
    {
        int sent = send(s, data + totalSent, len - totalSent, 0);

        if (sent == SOCKET_ERROR)
        {
            return false;
        }

        totalSent += sent;
    }

    return true;
}

bool sendLine(SOCKET s, const string& msg)
{
    string data = msg + "\n";
    return sendAll(s, data.c_str(), (int)data.length());
}

bool recvLine(SOCKET s, string& msg)
{
    msg.clear();
    char ch;

    while (true)
    {
        int received = recv(s, &ch, 1, 0);

        if (received <= 0)
        {
            return false;
        }

        if (ch == '\n')
        {
            break;
        }

        msg += ch;
    }

    return true;
}

void hello(SOCKET clientSocket)
{
    string message;

    if (!recvLine(clientSocket, message))
    {
        cout << "[ERROR] Could not receive HELLO message." << endl;
        return;
    }

    string response = "Hello Client! Welcome to TCP communication.";

    cout << endl;
    cout << "--------------------------------------------" << endl;
    cout << "[HELLO REQUEST]" << endl;
    cout << "Client Message : " << message << endl;

    sendLine(clientSocket, response);

    cout << "Server Response: " << response << endl;
    cout << "--------------------------------------------" << endl;
}

void arithmetic(SOCKET clientSocket)
{
    string input;

    if (!recvLine(clientSocket, input))
    {
        cout << "[ERROR] Could not receive arithmetic expression." << endl;
        return;
    }

    double a, b;
    char op;
    stringstream ss(input);

    if (!(ss >> a >> op >> b))
    {
        sendLine(clientSocket, "ERROR: Invalid arithmetic expression");
        cout << endl;
        cout << "[ARITHMETIC ERROR]" << endl;
        cout << "Invalid Expression: " << input << endl;
        return;
    }

    double result = 0;

    switch (op)
    {
        case '+':
            result = a + b;
            break;

        case '-':
            result = a - b;
            break;

        case '*':
            result = a * b;
            break;

        case '/':
            if (b == 0)
            {
                sendLine(clientSocket, "ERROR: Division by zero");
                cout << endl;
                cout << "[ARITHMETIC ERROR]" << endl;
                cout << "Division by zero is not allowed." << endl;
                return;
            }

            result = a / b;
            break;

        default:
            sendLine(clientSocket, "ERROR: Invalid operator");
            cout << endl;
            cout << "[ARITHMETIC ERROR]" << endl;
            cout << "Invalid Operator: " << op << endl;
            return;
    }

    cout << endl;
    cout << "--------------------------------------------" << endl;
    cout << "[ARITHMETIC REQUEST]" << endl;
    cout << "Expression: " << input << endl;
    cout << "Result    : " << result << endl;

    ostringstream output;
    output << setprecision(10) << result;

    sendLine(clientSocket, output.str());

    cout << "Result sent to client successfully." << endl;
    cout << "--------------------------------------------" << endl;
}

void trig(SOCKET clientSocket)
{
    string input;

    if (!recvLine(clientSocket, input))
    {
        cout << "[ERROR] Could not receive trigonometry request." << endl;
        return;
    }

    string functionName;
    double angle;
    stringstream ss(input);

    if (!(ss >> functionName >> angle))
    {
        sendLine(clientSocket, "ERROR: Invalid trigonometry request");
        cout << endl;
        cout << "[TRIG ERROR]" << endl;
        cout << "Invalid Request: " << input << endl;
        return;
    }

    for (char& c : functionName)
    {
        c = (char)tolower((unsigned char)c);
    }

    const double PI = 3.14159265358979323846;
    double radians = angle * PI / 180.0;
    double result;

    if (functionName == "sin")
    {
        result = sin(radians);
    }
    else if (functionName == "cos")
    {
        result = cos(radians);
    }
    else if (functionName == "tan")
    {
        result = tan(radians);
    }
    else
    {
        sendLine(clientSocket, "ERROR: Invalid trigonometric function");
        cout << endl;
        cout << "[TRIG ERROR]" << endl;
        cout << "Invalid Function: " << functionName << endl;
        return;
    }

    if (fabs(result) < 1e-10)
    {
        result = 0;
    }

    cout << endl;
    cout << "--------------------------------------------" << endl;
    cout << "[TRIGONOMETRY REQUEST]" << endl;
    cout << "Function: " << functionName << endl;
    cout << "Angle   : " << angle << " degrees" << endl;
    cout << "Result  : " << result << endl;

    ostringstream output;
    output << setprecision(10) << result;

    sendLine(clientSocket, output.str());

    cout << "Result sent to client successfully." << endl;
    cout << "--------------------------------------------" << endl;
}

void fileTransfer(SOCKET clientSocket)
{
    string filename;

    if (!recvLine(clientSocket, filename))
    {
        cout << "[ERROR] Could not receive filename." << endl;
        return;
    }

    cout << endl;
    cout << "--------------------------------------------" << endl;
    cout << "[FILE TRANSFER REQUEST]" << endl;
    cout << "Requested File: " << filename << endl;

    ifstream file(filename, ios::binary | ios::ate);

    if (!file)
    {
        cout << "Status: File not found." << endl;
        sendLine(clientSocket, "ERROR");
        sendLine(clientSocket, "File not found");
        cout << "--------------------------------------------" << endl;
        return;
    }

    streamsize fileSize = file.tellg();
    file.seekg(0, ios::beg);

    sendLine(clientSocket, "OK");
    sendLine(clientSocket, to_string(fileSize));

    cout << "File Size: " << fileSize << " bytes" << endl;
    cout << "Status: Sending file..." << endl;

    char buffer[BUFFER_SIZE];
    streamsize totalSent = 0;

    while (file)
    {
        file.read(buffer, BUFFER_SIZE);
        streamsize bytesRead = file.gcount();

        if (bytesRead <= 0)
        {
            break;
        }

        if (!sendAll(clientSocket, buffer, (int)bytesRead))
        {
            cout << "[ERROR] Failed while sending file." << endl;
            file.close();
            return;
        }

        totalSent += bytesRead;
    }

    file.close();

    cout << "File Transfer Completed." << endl;
    cout << "Total Sent: " << totalSent << " bytes" << endl;
    cout << "--------------------------------------------" << endl;
}

int main()
{
    WSADATA wsaData;

    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);

    if (result != 0)
    {
        cout << "WSAStartup failed." << endl;
        cout << "Error Code: " << result << endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed." << endl;
        cout << "Error Code: " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress;

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    if (bind(serverSocket, (sockaddr*)&serverAddress, sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Bind failed." << endl;
        cout << "Error Code: " << WSAGetLastError() << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, 5) == SOCKET_ERROR)
    {
        cout << "Listen failed." << endl;
        cout << "Error Code: " << WSAGetLastError() << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << endl;
    cout << "============================================" << endl;
    cout << "           TCP SERVER STARTED" << endl;
    cout << "============================================" << endl;
    cout << "Port: " << PORT << endl;
    cout << "Waiting for client connection..." << endl;
    cout << "============================================" << endl;

    sockaddr_in clientAddress;
    int clientAddressSize = sizeof(clientAddress);

    SOCKET clientSocket = accept(serverSocket, (sockaddr*)&clientAddress, &clientAddressSize);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Accept failed." << endl;
        cout << "Error Code: " << WSAGetLastError() << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << endl;
    cout << "============================================" << endl;
    cout << "          CLIENT CONNECTED" << endl;
    cout << "============================================" << endl;
    cout << "Client connected successfully." << endl;
    cout << "Client Port: " << ntohs(clientAddress.sin_port) << endl;
    cout << "============================================" << endl;

    while (true)
    {
        string command;

        if (!recvLine(clientSocket, command))
        {
            cout << endl;
            cout << "Client disconnected." << endl;
            break;
        }

        string upperCommand = command;

        for (char& c : upperCommand)
        {
            c = (char)toupper((unsigned char)c);
        }

        if (upperCommand == "HELLO")
        {
            hello(clientSocket);
        }
        else if (upperCommand == "FILE")
        {
            fileTransfer(clientSocket);
        }
        else if (upperCommand == "ARITHMETIC")
        {
            arithmetic(clientSocket);
        }
        else if (upperCommand == "TRIG")
        {
            trig(clientSocket);
        }
        else if (upperCommand == "EXIT")
        {
            cout << endl;
            cout << "============================================" << endl;
            cout << "Client requested EXIT." << endl;
            cout << "Closing client connection..." << endl;
            cout << "============================================" << endl;

            sendLine(clientSocket, "Goodbye!");
            break;
        }
        else
        {
            cout << endl;
            cout << "[ERROR] Unknown command: " << command << endl;
            sendLine(clientSocket, "ERROR: Unknown command");
        }
    }

    shutdown(clientSocket, SD_BOTH);
    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    cout << endl;
    cout << "============================================" << endl;
    cout << "          SERVER STOPPED" << endl;
    cout << "============================================" << endl;

    return 0;
}