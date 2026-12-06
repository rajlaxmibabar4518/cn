#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 5005;
const int CHUNK_SIZE = 1200;
const int MAX_RETRIES = 10;

bool sendAndWait(SOCKET sock, const sockaddr_in& receiver,
                 const char* data, int length,
                 const string& expected) {
    char response[1500];

    for (int attempt = 0; attempt < MAX_RETRIES; attempt++) {
        int sent = sendto(sock, data, length, 0,
                          (const sockaddr*)&receiver,
                          sizeof(receiver));

        if (sent == SOCKET_ERROR) {
            cout << "Send error: " << WSAGetLastError() << "\n";
            return false;
        }

        while (true) {
            sockaddr_in from{};
            int fromLen = sizeof(from);

            int n = recvfrom(sock, response, sizeof(response), 0,
                             (sockaddr*)&from, &fromLen);

            if (n == SOCKET_ERROR) break;

            if (from.sin_addr.s_addr != receiver.sin_addr.s_addr ||
                from.sin_port != receiver.sin_port) {
                continue;
            }

            string reply(response, n);

            if (reply == expected) return true;

            if (reply == "ERROR" || reply == "SIZE_ERROR") {
                cout << "Receiver reported: " << reply << "\n";
                return false;
            }

            // Ignore unrelated replies and wait for the expected ACK.
        }

        cout << "Retry " << attempt + 1 << " of "
             << MAX_RETRIES << "...\n";
    }

    return false;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cout << "Usage: sender.exe <receiver_ip> <filename>\n";
        return 1;
    }

    string ip = argv[1];
    string filename = argv[2];

    // Extract the filename from a supplied path.
    size_t slash = filename.find_last_of("/\\");
    if (slash != string::npos)
        filename = filename.substr(slash + 1);

    if (filename.empty() || filename.find('|') != string::npos) {
        cout << "Invalid filename.\n";
        return 1;
    }

    ifstream file(argv[2], ios::binary);
    if (!file) {
        cout << "Cannot open file: " << argv[2] << "\n";
        return 1;
    }

    file.seekg(0, ios::end);
    streamoff size = file.tellg();
    if (size < 0) {
        cout << "Cannot determine file size.\n";
        return 1;
    }
    file.seekg(0, ios::beg);

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    DWORD timeout = 1000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               (const char*)&timeout, sizeof(timeout));

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(PORT);

    receiver.sin_addr.s_addr = inet_addr(ip.c_str());

    if (receiver.sin_addr.s_addr == INADDR_NONE &&
        ip != "255.255.255.255") {
        cout << "Invalid IPv4 address.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    string header = "START|" + filename + "|" +
                    to_string((uint64_t)size);

    if (!sendAndWait(sock, receiver, header.c_str(),
                     (int)header.size(), "ACK_START")) {
        cout << "Receiver did not acknowledge the file.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "Sending: " << filename << "\n";
    cout << "File size: " << size << " bytes\n";

    uint32_t seq = 0;
    char data[CHUNK_SIZE];

    while (file) {
        file.read(data, sizeof(data));
        streamsize count = file.gcount();

        if (count <= 0) break;

        vector<char> packet(5 + (size_t)count);
        packet[0] = 'D';
        packet[1] = (seq >> 24) & 0xFF;
        packet[2] = (seq >> 16) & 0xFF;
        packet[3] = (seq >> 8) & 0xFF;
        packet[4] = seq & 0xFF;

        for (streamsize i = 0; i < count; i++)
            packet[5 + i] = data[i];

        string ack = "ACK|" + to_string(seq);

        if (!sendAndWait(sock, receiver, packet.data(),
                         (int)packet.size(), ack)) {
            cout << "Failed to send chunk " << seq << "\n";
            closesocket(sock);
            WSACleanup();
            return 1;
        }

        seq++;
    }

    if (!sendAndWait(sock, receiver, "FIN", 3, "DONE")) {
        cout << "Transfer completion was not acknowledged.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "File transferred successfully!\n";

    file.close();
    closesocket(sock);
    WSACleanup();
    return 0;
}
