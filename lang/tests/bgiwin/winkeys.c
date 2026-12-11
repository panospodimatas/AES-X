/*
 * AES-X
 * winkeys.c: the BGI's window (A11 G5), played from outside -- linux\g5test.py on an Xvfb,
 * by xdotool.  It opens the window, paints it blue with a red block in the middle (the
 * screenshot's colours), then prints each key (getch's codes) and each of the mouse's
 * presses and releases (npcon's, through the Pascal units' hook) until Escape, or 20 s.
 */

#include <graphics.h>
#include <stdint.h>
#include <stdio.h>

int32_t bgi_con_mouse(int32_t *x, int32_t *y, int32_t *buttons, int32_t *action, int32_t take);

int main(void)
{
    int gd = DETECT, gm = 0, maxx, maxy, ticks, result;
    int32_t x, y, b, a;
    initgraph(&gd, &gm, "");
    result = graphresult(); /* (read once: it is grOk again after) */
    if (result != grOk)
    {
        printf("graph: %s\n", grapherrormsg(result));
        return 1;
    }
    maxx = getmaxx(), maxy = getmaxy();
    printf("graph: %dx%d\n", maxx + 1, maxy + 1);
    setfillstyle(SOLID_FILL, BLUE);
    bar(0, 0, maxx, maxy);
    setfillstyle(SOLID_FILL, RED);
    bar(maxx / 4, maxy / 4, maxx * 3 / 4, maxy * 3 / 4);
    printf("drawn\n");
    fflush(stdout);
    for (ticks = 0; ticks < 1000; ticks++)
    {
        while (bgi_con_mouse(&x, &y, &b, &a, 1) > 0)
            if (a & 3)
            {
                printf("mouse: %s %d,%d buttons %d\n", a & 1 ? "press" : "release", (int)x, (int)y, (int)b);
                fflush(stdout);
            }
        if (kbhit())
        {
            int c = getch();
            if (c == 0)
                printf("key: 00 %02X\n", getch());
            else
                printf("key: %02X\n", c);
            fflush(stdout);
            if (c == 27)
                break;
        }
        delay(20);
    }
    closegraph();
    printf("closed\n");
    return 0;
}
