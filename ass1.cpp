// Write a program in C++/JAVA to implement - Unipolar NRZ, Polar NRZ, NRZ Inverted, Bipolar
// Encoding, Manchester Encoding and Differential Manchester Encoding. (vs code)

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
using namespace std;

// Function to draw actual waveform graph
void drawGraph(vector<int> signal, vector<int> bits, string name)
{
    int n = bits.size();
    int halfWidth = 4;
    int totalWidth = n * 8;

    cout << "\n====================================\n";
    cout << name << "\n";
    cout << "====================================\n\n";

    // Print input bits above waveform
    cout << "       ";
    for (int bit : bits)
        cout << "   " << bit << "    ";

    cout << "\n";

    // Create graph rows
    vector<string> graph(5, string(totalWidth + 1, ' '));

    // Convert voltage into graph row
    auto getRow = [](int level)
    {
        if (level == 1)
            return 0;
        else if (level == 0)
            return 2;
        else
            return 4;
    };

    // Draw horizontal signal lines
    for (int i = 0; i < signal.size(); i++)
    {
        int row = getRow(signal[i]);

        int start = i * halfWidth;
        int end = start + halfWidth;

        for (int x = start; x <= end; x++)
            graph[row][x] = '-';
    }

    // Draw vertical transitions
    for (int i = 1; i < signal.size(); i++)
    {
        if (signal[i] != signal[i - 1])
        {
            int x = i * halfWidth;

            int oldRow = getRow(signal[i - 1]);
            int newRow = getRow(signal[i]);

            int start = min(oldRow, newRow);
            int end = max(oldRow, newRow);

            for (int r = start; r <= end; r++)
                graph[r][x] = '|';
        }
    }

    // Display waveform with voltage labels
    cout << "+5V    " << graph[0] << "\n";
    cout << "       " << graph[1] << "\n";
    cout << " 0V    " << graph[2] << "\n";
    cout << "       " << graph[3] << "\n";
    cout << "-5V    " << graph[4] << "\n";

}


// 1. UNIPOLAR NRZ
void unipolarNRZ(vector<int> bits)
{
    vector<int> signal;

    for (int bit : bits)
    {
        int level = (bit == 1) ? 1 : 0;

        signal.push_back(level);
        signal.push_back(level);
    }

    drawGraph(signal, bits, "1. Unipolar NRZ");
}


// 2. POLAR NRZ-L
void polarNRZ(vector<int> bits)
{
    vector<int> signal;

    for (int bit : bits)
    {
        int level = (bit == 1) ? 1 : -1;

        signal.push_back(level);
        signal.push_back(level);
    }

    drawGraph(signal, bits, "2. Polar NRZ-L");
}


// 3. NRZ INVERTED (NRZ-I)
void nrzInverted(vector<int> bits)
{
    vector<int> signal;

    int previous = -1;

    for (int bit : bits)
    {
        if (bit == 1)
            previous = -previous;

        signal.push_back(previous);
        signal.push_back(previous);
    }

    drawGraph(signal, bits, "3. NRZ Inverted (NRZ-I)");
}


// 4. BIPOLAR ENCODING (AMI)
void bipolarEncoding(vector<int> bits)
{
    vector<int> signal;

    int previous = -1;

    for (int bit : bits)
    {
        int level = 0;

        if (bit == 1)
        {
            previous = -previous;
            level = previous;
        }

        signal.push_back(level);
        signal.push_back(level);
    }

    drawGraph(signal, bits, "4. Bipolar Encoding (AMI)");
}


// 5. MANCHESTER ENCODING
void manchesterEncoding(vector<int> bits)
{
    vector<int> signal;

    for (int bit : bits)
    {
        if (bit == 1)
        {
            // 1 = Low to High
            signal.push_back(-1);
            signal.push_back(1);
        }
        else
        {
            // 0 = High to Low
            signal.push_back(1);
            signal.push_back(-1);
        }
    }

    drawGraph(signal, bits, "5. Manchester Encoding");
}


// 6. DIFFERENTIAL MANCHESTER ENCODING
void differentialManchester(vector<int> bits)
{
    vector<int> signal;

    int previous = 1;

    for (int bit : bits)
    {
        // 0 = Transition at beginning
        if (bit == 0)
            previous = -previous;

        // First half
        signal.push_back(previous);

        // Mandatory middle transition
        previous = -previous;

        // Second half
        signal.push_back(previous);
    }

    drawGraph(signal, bits, "6. Differential Manchester Encoding");
}


// MAIN FUNCTION
int main()
{
    int n;

    cout << "====================================\n";
    cout << "       DIGITAL LINE CODING\n";
    cout << "====================================\n";

    cout << "Enter number of bits: ";
    cin >> n;

    if (n <= 0 || n > 50)
    {
        cout << "Invalid number of bits!";
        return 0;
    }

    vector<int> bits(n);

    cout << "Enter binary bits (0 or 1): ";

    for (int i = 0; i < n; i++)
    {
        cin >> bits[i];

        if (bits[i] != 0 && bits[i] != 1)
        {
            cout << "Invalid binary input!";
            return 0;
        }
    }

    // Call all encoding functions
    unipolarNRZ(bits);

    polarNRZ(bits);

    nrzInverted(bits);

    bipolarEncoding(bits);

    manchesterEncoding(bits);

    differentialManchester(bits);

    return 0;
}
