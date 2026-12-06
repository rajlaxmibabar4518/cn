#include <iostream>
#include <winsock2.h>
#include <string>

using namespace std;

#define PORT 8080

// ----------------------------------------------------
// Calculate redundant bits
//
//              2^r >= m + r + 1
// ----------------------------------------------------
int calculateRedundantBits(int m)
{
    int r = 0;

    while ((1 << r) < (m + r + 1))
    {
        r++;
    }

    return r;
}

// ----------------------------------------------------
// Receive all data
// ----------------------------------------------------
bool recvAll(SOCKET s, char* data, int length)
{
    int totalReceived = 0;

    while (totalReceived < length)
    {
        int received = recv(
            s,
            data + totalReceived,
            length - totalReceived,
            0
        );

        if (received <= 0)
            return false;

        totalReceived += received;
    }

    return true;
}

// ----------------------------------------------------
// Detect error
//
// Syndrome = error position
// ----------------------------------------------------
int detectError(string code)
{
    int n = code.length();

    int errorPosition = 0;

    for (int p = 1; p <= n; p *= 2)
    {
        int parity = 0;

        for (int position = 1;
             position <= n;
             position++)
        {
            if (position & p)
            {
                parity ^= (code[position - 1] - '0');
            }
        }

        if (parity != 0)
        {
            errorPosition += p;
        }
    }

    return errorPosition;
}

// ----------------------------------------------------
// Remove parity bits
// ----------------------------------------------------
string extractData(string code)
{
    string data = "";

    for (int position = 1;
         position <= code.length();
         position++)
    {
        if ((position & (position - 1)) != 0)
        {
            data += code[position - 1];
        }
    }

    return data;
}

// ----------------------------------------------------
// Binary -> Decimal
// ----------------------------------------------------
int binaryToDecimal(string binary)
{
    int value = 0;

    for (char bit : binary)
    {
        value = value * 2 + (bit - '0');
    }

    return value;
}

int main()
{
    cout << "========================================\n";
    cout << "         HAMMING CODE RECEIVER\n";
    cout << "========================================\n\n";

    // ------------------------------------------------
    // Initialize Winsock
    // ------------------------------------------------
    WSADATA w;

    WSAStartup(
        MAKEWORD(2, 2),
        &w
    );

    // ------------------------------------------------
    // Create socket
    // ------------------------------------------------
    SOCKET server = socket(
        AF_INET,
        SOCK_STREAM,
        0
    );

    if (server == INVALID_SOCKET)
    {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    // ------------------------------------------------
    // Server address
    // ------------------------------------------------
    sockaddr_in address{};

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    // ------------------------------------------------
    // Bind
    // ------------------------------------------------
    if (bind(
        server,
        (sockaddr*)&address,
        sizeof(address)) == SOCKET_ERROR)
    {
        cout << "Bind failed!\n";

        closesocket(server);
        WSACleanup();

        return 1;
    }

    // ------------------------------------------------
    // Listen
    // ------------------------------------------------
    listen(server, 1);

    cout << "Waiting for Sender...\n";

    // ------------------------------------------------
    // Accept
    // ------------------------------------------------
    sockaddr_in client{};
    int clientSize = sizeof(client);

    SOCKET connection = accept(
        server,
        (sockaddr*)&client,
        &clientSize
    );

    if (connection == INVALID_SOCKET)
    {
        cout << "Accept failed!\n";

        closesocket(server);
        WSACleanup();

        return 1;
    }

    cout << "Sender connected!\n";

    // ------------------------------------------------
    // Receive number of data bits
    // ------------------------------------------------
    int bits;

    recvAll(
        connection,
        (char*)&bits,
        sizeof(bits)
    );

    int r = calculateRedundantBits(bits);

    cout << "\nData bits      = "
         << bits << endl;

    cout << "Parity bits    = "
         << r << endl;

    cout << "Total bits     = "
         << bits + r << endl;

    // ------------------------------------------------
    // Receive Hamming code length
    // ------------------------------------------------
    int len;

    recvAll(
        connection,
        (char*)&len,
        sizeof(len)
    );

    // ------------------------------------------------
    // Receive Hamming code
    // ------------------------------------------------
    string code(len, '0');

    recvAll(
        connection,
        &code[0],
        len
    );

    cout << "\n========================================\n";
    cout << "          RECEIVED HAMMING CODE\n";
    cout << "========================================\n";

    cout << "Received Code = "
         << code << endl;

    // ------------------------------------------------
    // Detect error
    // ------------------------------------------------
    int errorPosition =
        detectError(code);

    if (errorPosition == 0)
    {
        cout << "\nNO ERROR DETECTED!\n";
    }
    else
    {
        cout << "\nERROR DETECTED!\n";

        cout << "Error Position = "
             << errorPosition << endl;

        // Correct bit
        code[errorPosition - 1] =
            (code[errorPosition - 1] == '0')
            ? '1'
            : '0';

        cout << "Corrected Code = "
             << code << endl;
    }

    // ------------------------------------------------
    // Extract data
    // ------------------------------------------------
    string data = extractData(code);

    cout << "\nRecovered Data = "
         << data << endl;

    // ------------------------------------------------
    // Binary -> ASCII
    // ------------------------------------------------
    int ascii =
        binaryToDecimal(data);

    cout << "ASCII Value    = "
         << ascii << endl;

    cout << "Character      = "
         << (char)ascii << endl;

    cout << "\n========================================\n";
    cout << "      HAMMING CORRECTION COMPLETE\n";
    cout << "========================================\n";

    closesocket(connection);
    closesocket(server);

    WSACleanup();

    return 0;
}