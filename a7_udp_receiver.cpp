#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 5005;
const int BUFFER_SIZE = 1500;
const int CHUNK_SIZE = 1200;

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    SOCKET server = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (server == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(server, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Bind failed: " << WSAGetLastError() << "\n";
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout << "UDP Receiver listening on 127.0.0.1:"
         << PORT << "\n";

    char buffer[BUFFER_SIZE];

    while (true) {
        sockaddr_in client{};
        int clientLen = sizeof(client);

        int n = recvfrom(server, buffer, sizeof(buffer), 0,
                         (sockaddr*)&client, &clientLen);
        if (n == SOCKET_ERROR) continue;

        string header(buffer, n);

        if (header.rfind("START|", 0) != 0) continue;

        size_t sep = header.find('|', 6);
        if (sep == string::npos) continue;

        string filename = header.substr(6, sep - 6);
        string sizeText = header.substr(sep + 1);

        // Accept only a filename, not a directory path.
        size_t slash = filename.find_last_of("/\\");
        if (slash != string::npos)
            filename = filename.substr(slash + 1);

        if (filename.empty() || filename == "." ||
            filename == ".." || filename.find('|') != string::npos) {
            sendto(server, "ERROR", 5, 0,
                   (sockaddr*)&client, clientLen);
            continue;
        }

        uint64_t fileSize;
        try {
            size_t used = 0;
            fileSize = stoull(sizeText, &used);
            if (used != sizeText.size()) continue;
        } catch (...) {
            continue;
        }

        string outputName = "received_" + filename;
        ofstream out(outputName, ios::binary);
        if (!out) {
            cout << "Cannot create output file.\n";
            sendto(server, "ERROR", 5, 0,
                   (sockaddr*)&client, clientLen);
            continue;
        }

        sendto(server, "ACK_START", 9, 0,
               (sockaddr*)&client, clientLen);

        cout << "\nReceiving: " << filename
             << " (" << fileSize << " bytes)\n";

        uint32_t expected = 0;
        uint64_t receivedBytes = 0;
        bool complete = false;

        while (!complete) {
            sockaddr_in from{};
            int fromLen = sizeof(from);

            n = recvfrom(server, buffer, sizeof(buffer), 0,
                         (sockaddr*)&from, &fromLen);
            if (n == SOCKET_ERROR) continue;

            // Ignore packets from other endpoints.
            if (from.sin_addr.s_addr != client.sin_addr.s_addr ||
                from.sin_port != client.sin_port) {
                continue;
            }

            string message(buffer, n);

            if (message == "FIN") {
                if (receivedBytes == fileSize) {
                    out.close();
                    sendto(server, "DONE", 4, 0,
                           (sockaddr*)&client, clientLen);
                    complete = true;
                } else {
                    sendto(server, "SIZE_ERROR", 10, 0,
                           (sockaddr*)&client, clientLen);
                }
                continue;
            }

            if (n < 5 || buffer[0] != 'D') continue;

            uint32_t seq =
                (uint32_t)(unsigned char)buffer[1] << 24 |
                (uint32_t)(unsigned char)buffer[2] << 16 |
                (uint32_t)(unsigned char)buffer[3] << 8  |
                (uint32_t)(unsigned char)buffer[4];

            int dataLen = n - 5;

            if (seq == expected && dataLen > 0 &&
                dataLen <= CHUNK_SIZE &&
                receivedBytes + dataLen <= fileSize) {
                out.write(buffer + 5, dataLen);

                if (!out) {
                    cout << "File write failed.\n";
                    break;
                }

                receivedBytes += dataLen;
                expected++;
            }

            // Acknowledge accepted chunks and duplicates.
            if (seq < expected) {
                string ack = "ACK|" + to_string(seq);
                sendto(server, ack.c_str(), (int)ack.size(), 0,
                       (sockaddr*)&client, clientLen);
            }
        }

        if (complete) {
            cout << "Transfer completed: " << outputName << "\n";
            cout << "Bytes received: " << receivedBytes << "\n";
        } else {
            out.close();
            cout << "Transfer interrupted.\n";
        }
    }

    closesocket(server);
    WSACleanup();
    return 0;
}