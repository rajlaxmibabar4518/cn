#include <iostream>
#include <winsock2.h>
using namespace std;

#define PORT 8080
#define N 10
#define DELAY 1200

int main()
{
    int m;

    cout << "===== GO-BACK-N RECEIVER =====\n";
    cout << "Enter number of bits: ";
    cin >> m;

    int W = (1 << m) - 1;

    cout << "Window Size = 2^" << m
         << " - 1 = " << W << endl;
    cout << "Total Frames = " << N << "\n\n";

    WSADATA w;
    WSAStartup(MAKEWORD(2, 2), &w);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = INADDR_ANY;
    a.sin_port = htons(PORT);

    bind(server, (sockaddr*)&a, sizeof(a));
    listen(server, 1);

    cout << "Waiting for Sender...\n";

    sockaddr_in client{};
    int size = sizeof(client);

    SOCKET s = accept(
        server,
        (sockaddr*)&client,
        &size
    );

    cout << "Sender connected!\n\n";

    int rw;

    recv(s, (char*)&rw, sizeof(rw), 0);

    cout << "Window Size received = "
         << rw << "\n\n";

    // Random frame to lose
    srand(GetTickCount());

    int lost = rand() % N;

    cout << "Randomly selected lost frame = "
         << lost << endl;

    cout << "This frame will be lost once.\n\n";

    int expected = 0;
    bool lostOnce = false;
    bool duplicateSent = false;

    while(expected < N)
    {
        int frame;

        recv(
            s,
            (char*)&frame,
            sizeof(frame),
            0
        );

        cout << "Receiver <- Frame "
             << frame << " received\n";

        Sleep(DELAY);

        // Simulate loss
        if(frame == lost && !lostOnce)
        {
            cout << "Receiver X Frame "
                 << frame << " LOST!\n";

            int ack = expected - 1;

            cout << "Receiver -> Duplicate ACK "
                 << ack << "\n\n";

            send(
                s,
                (char*)&ack,
                sizeof(ack),
                0
            );

            lostOnce = true;
            duplicateSent = true;

            Sleep(DELAY);

            continue;
        }

        // Correct frame
        if(frame == expected)
        {
            cout << "Receiver    Frame "
                 << frame << " accepted\n";

            Sleep(DELAY);

            int ack = frame;

            cout << "Receiver -> ACK "
                 << ack << "\n\n";

            send(
                s,
                (char*)&ack,
                sizeof(ack),
                0
            );

            expected++;

            duplicateSent = false;

            Sleep(DELAY);
        }

        // Out-of-order frame
        else
        {
            cout << "Receiver    Frame "
                 << frame
                 << " discarded (out of order)\n";

            // Send duplicate ACK only once
            if(!duplicateSent)
            {
                int ack = expected - 1;

                cout << "Receiver -> Duplicate ACK "
                     << ack << "\n\n";

                send(
                    s,
                    (char*)&ack,
                    sizeof(ack),
                    0
                );

                duplicateSent = true;
            }

            Sleep(DELAY);
        }
    }

    cout << "\n================================\n";
    cout << "All Frames Received Successfully!\n";
    cout << "Go-Back-N Completed.\n";
    cout << "================================\n";

    closesocket(s);
    closesocket(server);
    WSACleanup();

    return 0;
}