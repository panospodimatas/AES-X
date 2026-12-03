/* <graphics.h> as Turbo C's programs use it: getch and kbhit take the window's keys (a
   test's from NPCON_KEYS), a frame at each "dump" and at closegraph */
#include <graphics.h>
#include <stdio.h>

int main(void)
{
    int gd = DETECT, gm, x = 320, c = 0, i;
    int poly[] = {100, 300, 200, 250, 250, 400, 120, 420, 100, 300};
    initgraph(&gd, &gm, "");
    if (graphresult() != grOk)
    {
        printf("no graphics: %s\n", grapherrormsg(graphresult()));
        return 1;
    }
    printf("%s %s %dx%d %d\n", getdrivername(), getmodename(gm), getmaxx() + 1, getmaxy() + 1, getmaxcolor() + 1);
    setbkcolor(DARKGRAY);
    setcolor(WHITE);
    rectangle(0, 0, getmaxx(), getmaxy());
    settextstyle(TRIPLEX_FONT, HORIZ_DIR, 4);
    settextjustify(CENTER_TEXT, TOP_TEXT);
    outtextxy(320, 10, "Turbo C's BGI");
    printf("triplex 4: %d x %d\n", textwidth("Turbo C's BGI"), textheight("Turbo C's BGI"));
    setfillstyle(WIDE_DOT_FILL, LIGHTCYAN);
    fillpoly(4, poly);
    for (i = 1; i <= 15; i++)
    {
        setcolor(i);
        circle(400, 300, i * 6);
    }
    setrgbpalette(14, 63, 32, 0); /* Turbo C's 0..63 */
    while (c != 27)
    {
        setfillstyle(SOLID_FILL, YELLOW);
        bar(x - 10, 200, x + 10, 220);
        while (!kbhit())
            ;
        c = getch();
        setfillstyle(SOLID_FILL, BLACK);
        bar(x - 10, 200, x + 10, 220);
        if (c == 0)
        {
            c = getch();
            if (c == 75)
                x -= 30;
            else if (c == 77)
                x += 30;
            c = 0;
        }
    }
    closegraph();
    printf("done\n");
    return 0;
}
