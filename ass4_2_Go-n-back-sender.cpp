#include <iostream>
#include <winsock2.h>
using namespace std;

#define PORT 8080
#define N 10
#define DELAY 1200

int main()
{
    int m;

    cout << "===== GO-BACK-N SENDER =====\n";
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

    send(s, (char*)&W, sizeof(W), 0);

    int base = 0;
    int next = 0;

    while(base < N)
    {
        int end = min(base + W, N);

        cout << "\n==============================\n";
        cout << "Current Window: ";

        for(int i = base; i < end; i++)
            cout << i << " ";

        cout << "\n==============================\n\n";

        // Send current window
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

            // Duplicate ACK
            if(ack < base)
            {
                int lostFrame = ack + 1;

                cout << "\nSender <- Duplicate ACK "
                     << ack << " received\n";

                cout << "\n******** GO-BACK-N ********\n";

                cout << "Frame " << lostFrame
                     << " is missing!\n";

                cout << "Retransmitting from Frame "
                     << lostFrame
                     << " to Frame "
                     << end - 1 << "\n";

                cout << "***************************\n\n";

                Sleep(DELAY);

                // Retransmit lost frame and remaining
                for(int j = lostFrame; j < end; j++)
                {
                    cout << "Sender -> Retransmitting Frame "
                         << j << endl;

                    send(
                        s,
                        (char*)&j,
                        sizeof(j),
                        0
                    );

                    Sleep(DELAY);
                }

                
                
                continue;
            }

            cout << "Sender <- ACK "
                 << ack << " received\n";

            Sleep(DELAY);

            if(ack == base)
            {
                base++;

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
        }

        // Start next window
        next = base;
    }

    cout << "\n================================\n";
    cout << "All Frames Successfully Sent!\n";
    cout << "Go-Back-N Completed.\n";
    cout << "================================\n";

    closesocket(s);
    WSACleanup();

    return 0;
}