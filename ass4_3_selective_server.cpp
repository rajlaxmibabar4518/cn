#include <iostream>
#include <winsock2.h>
using namespace std;

#define PORT 8080
#define N 10
#define DELAY 1200

int main()
{
    int m;

    cout << "===== SELECTIVE REPEAT SENDER =====\n";
    cout << "Enter number of bits: ";
    cin >> m;

    int W = (1 << m) - 1;

    cout << "Window Size = 2^" << m
         << " - 1 = " << W << endl;
    cout << "Total Frames = " << N << "\n\n";

    WSADATA w;
    WSAStartup(MAKEWORD(2, 2), &w);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(PORT);
    a.sin_addr.s_addr = inet_addr("127.0.0.1");

    cout << "Connecting to Receiver...\n";

    while(connect(
        s,
        (sockaddr*)&a,
        sizeof(a)) == SOCKET_ERROR)
    {
        cout << "Waiting for Receiver...\n";
        Sleep(1000);
    }

    cout << "Connected to Receiver!\n\n";

    // Send window size
    send(s, (char*)&W, sizeof(W), 0);

    int base = 0;
    int next = 0;

    // ACK status of every frame
    bool acked[N] = {false};

    while(base < N)
    {
        int end = min(base + W, N);

        cout << "\n==============================\n";
        cout << "Current Window: ";

        for(int i = base; i < end; i++)
            cout << i << " ";

        cout << "\n==============================\n\n";

        // Send all frames in current window
        while(next < end)
        {
            cout << "Sender -> Sending Frame "
                 << next << endl;

            send(
                s,
                (char*)&next,
                sizeof(next),
                0
            );

            next++;

            Sleep(DELAY);
        }

        // Receive ACKs
        while(base < end)
        {
            int ack;

            recv(
                s,
                (char*)&ack,
                sizeof(ack),
                0
            );

            cout << "\nSender <- ACK "
                 << ack << " received\n";

            Sleep(DELAY);

            // Mark this frame as acknowledged
            if(ack >= 0 && ack < N)
            {
                acked[ack] = true;
            }

            // Move base only when the first frame
            // of the window is acknowledged
            while(base < N && acked[base])
            {
                base++;

                cout << "Frame " << base - 1
                     << " acknowledged!\n";

                cout << "Window slides forward!\n";

                cout << "New Window: ";

                for(int i = base;
                    i < base + W && i < N;
                    i++)
                {
                    cout << i << " ";
                }

                cout << "\n\n";

                Sleep(DELAY);
            }

            /*
             * Selective Repeat:
             * If an ACK is missing, retransmit ONLY
             * that particular frame.
             *
             * Receiver will send a special NACK
             * using negative frame number.
             */
            if(ack < 0)
            {
                int lostFrame = -ack - 1;

                cout << "\n******** SELECTIVE REPEAT ********\n";

                cout << "Frame " << lostFrame
                     << " is missing!\n";

                cout << "Retransmitting ONLY Frame "
                     << lostFrame << "\n";

                cout << "**********************************\n\n";

                Sleep(DELAY);

                cout << "Sender -> Retransmitting Frame "
                     << lostFrame << endl;

                send(
                    s,
                    (char*)&lostFrame,
                    sizeof(lostFrame),
                    0
                );

                Sleep(DELAY);
            }
        }

        // Start sending from next unsent frame
        next = max(next, base);
    }

    cout << "\n================================\n";
    cout << "All Frames Successfully Sent!\n";
    cout << "Selective Repeat Completed.\n";
    cout << "================================\n";

    closesocket(s);
    WSACleanup();

    return 0;
}