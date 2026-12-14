#ifndef CURSES_SHIM_H
#define CURSES_SHIM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <sys/ioctl.h>

#define ERR (-1)
#define OK  (0)
#define TRUE 1
#define FALSE 0

// globals that sl.c references
extern int COLS;
extern int LINES;
extern char **stdscr;  // dummy, only used for nodelay/leaveok/scrollok

extern char *screen_buf;
extern char *prev_buf;

void initscr(void);
void endwin(void);
void noecho(void);
void curs_set(int visibility);
void nodelay(char **win, int bf);
void leaveok(char **win, int bf);
void scrollok(char **win, int bf);
int  getch(void);
int  refresh(void);
int  mvaddch(int y, int x, char ch);
int  mvcur(int oy, int ox, int ny, int nx);

#endif
