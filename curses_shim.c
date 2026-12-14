#include "curses_shim.h"
#include <signal.h>

int COLS = 80;
int LINES = 24;
char **stdscr = NULL;

char *screen_buf = NULL;
char *prev_buf = NULL;

static struct termios orig_termios;
static int term_initialized = 0;

static void get_term_size(void) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0) {
        COLS = ws.ws_col;
        LINES = ws.ws_row;
    }
}

void initscr(void) {
    get_term_size();
    
    tcgetattr(STDIN_FILENO, &orig_termios);
    struct termios raw = orig_termios;
    raw.c_lflag &= ~(ECHO | ICANON);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    
    size_t sz = (size_t)COLS * LINES;
    screen_buf = malloc(sz);
    prev_buf   = malloc(sz);
    memset(screen_buf, ' ', sz);
    memset(prev_buf,   ' ', sz);
    
    fputs("\033[?1049h\033[?25l\033[2J\033[H", stdout);
    fflush(stdout);
    term_initialized = 1;
}

void endwin(void) {
    if (!term_initialized) return;
    fputs("\033[?25h\033[?1049l\033[0m", stdout);
    fflush(stdout);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
    free(screen_buf); screen_buf = NULL;
    free(prev_buf);   prev_buf = NULL;
    term_initialized = 0;
}

void noecho(void) {}              // already done in initscr
void curs_set(int v) { (void)v; } // already hidden
void nodelay(char **w, int b) { (void)w; (void)b; }
void leaveok(char **w, int b) { (void)w; (void)b; }
void scrollok(char **w, int b) { (void)w; (void)b; }

int getch(void) {
    unsigned char c;
    if (read(STDIN_FILENO, &c, 1) == 1) return c;
    return ERR;
}

int mvaddch(int y, int x, char ch) {
    if (y < 0 || y >= LINES || x < 0 || x >= COLS) return ERR;
    screen_buf[y * COLS + x] = ch;
    return OK;
}

int refresh(void) {
    char out[8192];
    size_t out_len = 0;
    int last_y = -1, last_x = -1;
    
    for (int y = 0; y < LINES; y++) {
        for (int x = 0; x < COLS; x++) {
            int idx = y * COLS + x;
            if (screen_buf[idx] != prev_buf[idx]) {
                if (y != last_y || x != last_x) {
                    int n = snprintf(out + out_len, sizeof(out) - out_len,
                                     "\033[%d;%dH", y + 1, x + 1);
                    out_len += n;
                }
                if (out_len < sizeof(out) - 1) {
                    out[out_len++] = screen_buf[idx];
                }
                prev_buf[idx] = screen_buf[idx];
                last_y = y;
                last_x = x + 1;
            }
            if (out_len > sizeof(out) - 32) {
                fwrite(out, 1, out_len, stdout);
                out_len = 0;
            }
        }
    }
    if (out_len > 0) fwrite(out, 1, out_len, stdout);
    fflush(stdout);
    return OK;
}

int mvcur(int oy, int ox, int ny, int nx) {
    (void)oy; (void)ox;
    printf("\033[%d;%dH", ny + 1, nx + 1);
    fflush(stdout);
    return OK;
}
