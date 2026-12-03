/* A Turbo C program: <graphics.h>, the BGI's window, getch's keys */
#include <graphics.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    int driver = DETECT, mode, i, cx, cy;
    initgraph(&driver, &mode, "");
    if (graphresult() != grOk)
        return 1;
    cx = getmaxx() / 2;
    cy = getmaxy() / 2 + 20;
    settextstyle(SANS_SERIF_FONT, HORIZ_DIR, 4);
    settextjustify(CENTER_TEXT, TOP_TEXT);
    setcolor(YELLOW);
    outtextxy(cx, 8, "C + BGI");
    /* a star of lines, a colour each */
    for (i = 0; i < 360; i += 6)
    {
        double a = i * 3.14159265 / 180;
        setcolor(1 + i / 6 % 15);
        line(cx, cy, cx + (int)(180 * cos(a)), cy - (int)(180 * sin(a)));
    }
    setfillstyle(SOLID_FILL, LIGHTRED);
    fillellipse(cx, cy, 40, 40);
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 1);
    setcolor(WHITE);
    outtextxy(cx, getmaxy() - 16, "Any key ends");
    getch();
    closegraph();
    return 0;
}
