#include <iostream>
#include <winsock2.h>
using namespace std;

#define PORT 8080
#define N 10
#define DELAY 1200

int main()
{
    int m;

    cout << "===== SELECTIVE REPEAT RECEIVER =====\n";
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

    recv(
        s,
        (char*)&rw,
        sizeof(rw),
        0
    );

    cout << "Window Size received = "
         << rw << "\n\n";

    // Random frame to lose
    srand(GetTickCount());

    int lost = rand() % N;

    cout << "Randomly selected lost frame = "
         << lost << endl;

    cout << "This frame will be lost once.\n\n";

    // Received status of every frame
    bool received[N] = {false};

    int base = 0;

    while(base < N)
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

        // Simulate frame loss only once
        if(frame == lost && !received[frame])
        {
            cout << "Receiver X Frame "
                 << frame << " LOST!\n";

            /*
             * Send negative ACK.
             *
             * Example:
             * Frame 2 lost
             * NACK = -3
             *
             * Sender converts:
             * -(-3) - 1 = 2
             */
            int nack = -(frame + 1);

            cout << "Receiver -> NACK "
                 << frame << "\n\n";

            send(
                s,
                (char*)&nack,
                sizeof(nack),
                0
            );

            // Make sure this frame is not lost again
            lost = -1;

            Sleep(DELAY);

            continue;
        }

        // Frame already received
        if(received[frame])
        {
            cout << "Receiver    Frame "
                 << frame
                 << " already received\n";

            int ack = frame;

            cout << "Receiver -> ACK "
                 << ack << "\n\n";

            send(
                s,
                (char*)&ack,
                sizeof(ack),
                0
            );

            Sleep(DELAY);

            continue;
        }

        /*
         * Selective Repeat accepts frames
         * even if they arrive out of order.
         */
        if(frame >= base &&
           frame < base + rw)
        {
            received[frame] = true;

            cout << "Receiver    Frame "
                 << frame
                 << " accepted and buffered\n";

            // Send ACK for this particular frame
            int ack = frame;

            cout << "Receiver -> ACK "
                 << ack << "\n\n";

            send(
                s,
                (char*)&ack,
                sizeof(ack),
                0
            );

            Sleep(DELAY);

            // Slide receiver window
            while(base < N && received[base])
            {
                cout << "Frame " << base
                     << " delivered in order\n";

                base++;
            }

            cout << "Receiver Window: ";

            for(int i = base;
                i < base + rw && i < N;
                i++)
            {
                cout << i << " ";
            }

            cout << "\n\n";

            Sleep(DELAY);
        }
        else
        {
            /*
             * Frame is outside the current
             * receiving window.
             */
            cout << "Receiver    Frame "
                 << frame
                 << " outside window\n";

            int ack = frame;

            cout << "Receiver -> ACK "
                 << ack << "\n\n";

            send(
                s,
                (char*)&ack,
                sizeof(ack),
                0
            );
        }
    }

    cout << "\n================================\n";
    cout << "All Frames Received Successfully!\n";
    cout << "Selective Repeat Completed.\n";
    cout << "================================\n";

    closesocket(s);
    closesocket(server);
    WSACleanup();

    return 0;
}