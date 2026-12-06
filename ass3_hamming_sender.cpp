#include <iostream>
#include <winsock2.h>
#include <string>

using namespace std;

#define PORT 8080

// ----------------------------------------------------
// Calculate redundant bits using:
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
// Decimal ASCII -> Binary
// ----------------------------------------------------
string decimalToBinary(int value, int bits)
{
    string binary = "";

    for (int i = bits - 1; i >= 0; i--)
    {
        binary += ((value >> i) & 1) + '0';
    }

    return binary;
}

// ----------------------------------------------------
// Hamming Encoder
// Uses EVEN parity
// ----------------------------------------------------
string hammingEncode(string data)
{
    int m = data.length();

    int r = calculateRedundantBits(m);

    int totalBits = m + r;

    string code(totalBits, '0');

    int dataIndex = 0;

    // Put data bits in non-power-of-2 positions
    for (int position = 1; position <= totalBits; position++)
    {
        if ((position & (position - 1)) != 0)
        {
            code[position - 1] = data[dataIndex];
            dataIndex++;
        }
    }

    // Calculate parity bits
    for (int p = 1; p <= totalBits; p *= 2)
    {
        int parity = 0;

        for (int position = 1; position <= totalBits; position++)
        {
            if (position & p)
            {
                parity ^= (code[position - 1] - '0');
            }
        }

        code[p - 1] = parity + '0';
    }

    return code;
}

// ----------------------------------------------------
// Send all data
// ----------------------------------------------------
bool sendAll(SOCKET s, const char* data, int length)
{
    int totalSent = 0;

    while (totalSent < length)
    {
        int sent = send(
            s,
            data + totalSent,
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
    cout << "========================================\n";
    cout << "          HAMMING CODE SENDER\n";
    cout << "========================================\n\n";

    // ------------------------------------------------
    // Select ASCII size
    // ------------------------------------------------
    int bits;

    cout << "Enter ASCII size (7 or 8): ";
    cin >> bits;

    if (bits != 7 && bits != 8)
    {
        cout << "Invalid ASCII size!\n";
        return 0;
    }

    // Calculate r
    int r = calculateRedundantBits(bits);

    cout << "\nFormula:\n";
    cout << "2^r >= m + r + 1\n\n";

    cout << "m = " << bits << endl;
    cout << "r = " << r << endl;

    cout << "2^" << r << " >= "
         << bits << " + "
         << r << " + 1\n";

    cout << (1 << r) << " >= "
         << bits + r + 1 << endl;

    cout << "\nTotal Hamming bits = "
         << bits + r << endl;

    // ------------------------------------------------
    // Winsock
    // ------------------------------------------------
    WSADATA w;

    WSAStartup(
        MAKEWORD(2, 2),
        &w
    );

    SOCKET client = socket(
        AF_INET,
        SOCK_STREAM,
        0
    );

    if (client == INVALID_SOCKET)
    {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr =
        inet_addr("127.0.0.1");

    cout << "\nConnecting to Receiver...\n";

    while (connect(
        client,
        (sockaddr*)&server,
        sizeof(server)) == SOCKET_ERROR)
    {
        cout << "Waiting for Receiver...\n";
        Sleep(1000);
    }

    cout << "Connected!\n";

    // ------------------------------------------------
    // Input character
    // ------------------------------------------------
    char ch;

    cout << "\nEnter ASCII character: ";
    cin >> ch;

    int ascii = (unsigned char)ch;

    if (bits == 7 && ascii > 127)
    {
        cout << "Character is not valid 7-bit ASCII.\n";

        closesocket(client);
        WSACleanup();

        return 0;
    }

    // ASCII -> binary
    string data = decimalToBinary(
        ascii,
        bits
    );

    cout << "\n========================================\n";
    cout << "              DATA\n";
    cout << "========================================\n";

    cout << "Character   : " << ch << endl;
    cout << "ASCII Value : " << ascii << endl;
    cout << "Binary      : " << data << endl;

    // ------------------------------------------------
    // Hamming encoding
    // ------------------------------------------------
    string code = hammingEncode(data);

    cout << "Hamming Code: "
         << code << endl;

    // ------------------------------------------------
    // Introduce error
    // ------------------------------------------------
    int errorPosition;

    cout << "\nEnter error position";
    cout << " (0 = no error): ";

    cin >> errorPosition;

    if (errorPosition > 0 &&
        errorPosition <= code.length())
    {
        code[errorPosition - 1] =
            (code[errorPosition - 1] == '0')
            ? '1'
            : '0';

        cout << "\nERROR INTRODUCED\n";
        cout << "Error Position : "
             << errorPosition << endl;

        cout << "Corrupted Code : "
             << code << endl;
    }
    else if (errorPosition == 0)
    {
        cout << "\nNo error introduced.\n";
    }
    else
    {
        cout << "Invalid error position!\n";

        closesocket(client);
        WSACleanup();

        return 0;
    }

    // ------------------------------------------------
    // Send data
    // ------------------------------------------------
    sendAll(
        client,
        (char*)&bits,
        sizeof(bits)
    );

    int len = code.length();

    sendAll(
        client,
        (char*)&len,
        sizeof(len)
    );

    sendAll(
        client,
        code.c_str(),
        len
    );

    cout << "\nHamming packet sent successfully!\n";

    closesocket(client);
    WSACleanup();

    return 0;
}