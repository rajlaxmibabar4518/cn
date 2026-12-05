// Write a program in C++/JAVA to implement - Unipolar NRZ, Polar NRZ, NRZ Inverted, Bipolar
// Encoding, Manchester Encoding and Differential Manchester Encoding. 

#include<stdio.h>
#include<conio.h>
#include<graphics.h>
#include<stdlib.h>
#include<string.h>
 
int gd = DETECT, gm;
int bits[50];
int n;
 
int X = 40;          // starting x
int Y = 240;          // mid line (0 level)
int HIGH_Y = 150;      // y for logical high
int LOW_Y = 330;       // y for logical low
int step = 60;         // width of one bit
 
void drawAxis(char *title)
{
    cleardevice();
    setcolor(WHITE);
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
    outtextxy(20, 20, title);
 
    setcolor(DARKGRAY);
    line(X - 20, Y, X + n * step + 20, Y);   // zero reference line
 
    // bit values printed on top
    setcolor(YELLOW);
    for (int i = 0; i < n; i++)
    {
        char buf[3];
        sprintf(buf, "%d", bits[i]);
        outtextxy(X + i * step + step / 2 - 4, 60, buf);
    }
}
 
void drawSeg(int x1, int y1, int x2, int y2)
{
    setcolor(GREEN);
    setlinestyle(SOLID_LINE, 0, 3);
    line(x1, y1, x2, y2);
}
 
void unipolarNRZ()
{
    drawAxis("Unipolar NRZ  (1 = High, 0 = Zero line)");
    int prevY = LOW_Y;
    for (int i = 0; i < n; i++)
    {
        int y = (bits[i] == 1) ? HIGH_Y : Y;   // 0 -> 0 level, 1 -> high
        int x1 = X + i * step, x2 = X + (i + 1) * step;
        drawSeg(x1, prevY, x1, y);   // vertical transition
        drawSeg(x1, y, x2, y);       // horizontal hold
        prevY = y;
    }
}
 
void polarNRZ()
{
    drawAxis("Polar NRZ  (1 = +V High, 0 = -V Low)");
    int prevY = Y;
    for (int i = 0; i < n; i++)
    {
        int y = (bits[i] == 1) ? HIGH_Y : LOW_Y;
        int x1 = X + i * step, x2 = X + (i + 1) * step;
        drawSeg(x1, prevY, x1, y);
        drawSeg(x1, y, x2, y);
        prevY = y;
    }
}
 
void nrzInverted()
{
    drawAxis("NRZ - Inverted  (1 = transition, 0 = no transition)");
    int cur = HIGH_Y;  // start high (arbitrary initial level)
    int prevY = Y;
    for (int i = 0; i < n; i++)
    {
        if (bits[i] == 1)
            cur = (cur == HIGH_Y) ? LOW_Y : HIGH_Y; // toggle on 1
        // else stay same level on 0
 
        int x1 = X + i * step, x2 = X + (i + 1) * step;
        drawSeg(x1, prevY, x1, cur);
        drawSeg(x1, cur, x2, cur);
        prevY = cur;
    }
}
 
void bipolarAMI()
{
    drawAxis("Bipolar Encoding (AMI)  (0 = 0 line, 1 = alternating +/-)");
    int lastPulse = LOW_Y;   // remembers last polarity used for a '1'
    int prevY = Y;
    for (int i = 0; i < n; i++)
    {
        int y;
        if (bits[i] == 0)
        {
            y = Y;
        }
        else
        {
            // alternate polarity for successive 1's
            y = (lastPulse == HIGH_Y) ? LOW_Y : HIGH_Y;
            lastPulse = y;
        }
        int x1 = X + i * step, x2 = X + (i + 1) * step;
        drawSeg(x1, prevY, x1, y);
        drawSeg(x1, y, x2, y);
        prevY = y;
    }
}
 
void manchester()
{
    drawAxis("Manchester Encoding  (1 = High->Low, 0 = Low->High, mid-bit transition)");
    int prevY = Y;
    for (int i = 0; i < n; i++)
    {
        int x1 = X + i * step, xm = X + i * step + step / 2, x2 = X + (i + 1) * step;
        int firstHalf, secondHalf;
 
        // Convention (G.E. Thomas): 1 = high-to-low, 0 = low-to-high
        if (bits[i] == 1) { firstHalf = HIGH_Y; secondHalf = LOW_Y; }
        else              { firstHalf = LOW_Y;  secondHalf = HIGH_Y; }
 
        drawSeg(x1, prevY, x1, firstHalf);   // jump to first half level
        drawSeg(x1, firstHalf, xm, firstHalf);   // hold first half
        drawSeg(xm, firstHalf, xm, secondHalf);  // mid-bit transition
        drawSeg(xm, secondHalf, x2, secondHalf); // hold second half
 
        prevY = secondHalf;
    }
}
 
void diffManchester()
{
    drawAxis("Differential Manchester  (0 = transition at start, 1 = no transition at start; always mid-bit transition)");
    int cur = HIGH_Y;   // arbitrary starting level
    int prevY = Y;
    for (int i = 0; i < n; i++)
    {
        int x1 = X + i * step, xm = X + i * step + step / 2, x2 = X + (i + 1) * step;
 
        if (bits[i] == 0)
            cur = (cur == HIGH_Y) ? LOW_Y : HIGH_Y;  // transition at start of bit for 0
        // for bit 1: no transition at the start, level carries over
 
        int firstHalf = cur;
        int secondHalf = (cur == HIGH_Y) ? LOW_Y : HIGH_Y; // mandatory mid-bit transition
 
        drawSeg(x1, prevY, x1, firstHalf);
        drawSeg(x1, firstHalf, xm, firstHalf);
        drawSeg(xm, firstHalf, xm, secondHalf);
        drawSeg(xm, secondHalf, x2, secondHalf);
 
        cur = secondHalf;      // level at end of bit becomes start level of next bit
        prevY = secondHalf;
    }
}
 
void inputBits()
{
    printf("\nEnter number of bits (max 20): ");
    scanf("%d", &n);
    if (n > 20) n = 20;
    printf("Enter the %d bits (0/1) separated by space:\n", n);
    for (int i = 0; i < n; i++)
        scanf("%d", &bits[i]);
}
 
void showAndWait()
{
    setcolor(WHITE);
    outtextxy(20, 400, "Press any key to return to menu...");
    getch();
}
 
void main()
{
    int choice;
    do
    {
        clrscr();
        printf("=========================================\n");
        printf("   LINE CODING TECHNIQUES - MAIN MENU\n");
        printf("=========================================\n");
        printf(" 1. Unipolar NRZ\n");
        printf(" 2. Polar NRZ\n");
        printf(" 3. NRZ - Inverted\n");
        printf(" 4. Bipolar Encoding (AMI)\n");
        printf(" 5. Manchester Encoding\n");
        printf(" 6. Differential Manchester Encoding\n");
        printf(" 7. Exit\n");
        printf("-----------------------------------------\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);
 
        if (choice == 7) break;
        if (choice < 1 || choice > 6)
        {
            printf("Invalid choice!\n");
            getch();
            continue;
        }
 
        inputBits();
 
        gd = DETECT;
        initgraph(&gd, &gm, "C:\\TURBOC3\\BGI");  // adjust path to your BGI folder
 
        switch (choice)
        {
            case 1: unipolarNRZ();   break;
            case 2: polarNRZ();      break;
            case 3: nrzInverted();   break;
            case 4: bipolarAMI();    break;
            case 5: manchester();    break;
            case 6: diffManchester();break;
        }
 
        showAndWait();
        closegraph();
 
    } while (choice != 7);
}
