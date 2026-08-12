
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ROWS 200
#define MAX_COLS 200

static char maze[MAX_ROWS][MAX_COLS];
static int  rows = 0, cols = 0;

static int visited[MAX_ROWS][MAX_COLS];
static int parentR[MAX_ROWS][MAX_COLS];
static int parentC[MAX_ROWS][MAX_COLS];

typedef struct {
    int r, c;
} Point;

static int isWall(char ch) {
    return ch == '|' || ch == '-';
}

static int inBounds(int r, int c) {
    return r >= 0 && r < rows && c >= 0 && c < cols;
}

static int readMaze(FILE *fp) {
    char line[MAX_COLS + 4];
    rows = 0;
    cols = 0;

   
    for (int r = 0; r < MAX_ROWS; r++)
        for (int c = 0; c < MAX_COLS; c++)
            maze[r][c] = ' ';

    while (rows < MAX_ROWS && fgets(line, sizeof(line), fp)) {
        int len = (int)strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';

        
        if (fp == stdin && strcmp(line, "end program") == 0) {
            return 0; 
        }

        if (fp == stdin && strcmp(line, "end") == 0) {
            break;
        }

        if (len > cols) cols = len;

        for (int c = 0; c < len && c < MAX_COLS; c++)
            maze[rows][c] = line[c];
        for (int c = len; c < MAX_COLS; c++)
            maze[rows][c] = ' ';

        rows++;
    }

    if (cols > MAX_COLS) cols = MAX_COLS;

    
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
            if (maze[r][c] == '\0') maze[r][c] = ' ';

    return 1;  
}

static void printMaze(void) {
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++)
            putchar(maze[r][c]);
        putchar('\n');
    }
}

static int findChar(char target, Point *out) {
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
            if (maze[r][c] == target) {
                out->r = r;
                out->c = c;
                return 1;
            }
    return 0;
}

typedef struct {
    Point *data;
    int head, tail;
} Queue;

static void qInit(Queue *q, int capacity) {
    q->data = malloc(sizeof(Point) * (size_t)capacity);
    q->head = q->tail = 0;
}
static void qPush(Queue *q, Point p) { q->data[q->tail++] = p; }
static Point qPop(Queue *q)          { return q->data[q->head++]; }
static int qEmpty(Queue *q)          { return q->head == q->tail; }
static void qFree(Queue *q)          { free(q->data); }


static int bfs(Point start, Point end) {
    memset(visited, 0, sizeof(visited));

    Queue q;
    qInit(&q, rows * cols + 1);
    qPush(&q, start);
    visited[start.r][start.c] = 1;
    parentR[start.r][start.c] = -1;
    parentC[start.r][start.c] = -1;

    static const int dr[4] = {-1, 1, 0, 0};
    static const int dc[4] = { 0, 0,-1, 1};

    int found = 0;
    while (!qEmpty(&q)) {
        Point cur = qPop(&q);
        if (cur.r == end.r && cur.c == end.c) { found = 1; break; }

        for (int d = 0; d < 4; d++) {
            int nr = cur.r + dr[d];
            int nc = cur.c + dc[d];
            if (!inBounds(nr, nc))         continue;
            if (visited[nr][nc])           continue;
            if (isWall(maze[nr][nc]))      continue;

            visited[nr][nc] = 1;
            parentR[nr][nc] = cur.r;
            parentC[nr][nc] = cur.c;
            Point np = { nr, nc };
            qPush(&q, np);
        }
    }

    qFree(&q);
    return found;
}

static void markPath(Point start, Point end) {
    int r = end.r, c = end.c;
    while (!(r == start.r && c == start.c)) {
        if (maze[r][c] != '*')   /* don't overwrite the end marker */
            maze[r][c] = '.';
        int pr = parentR[r][c];
        int pc = parentC[r][c];
        r = pr;
        c = pc;
    }
    /* start cell keeps its '#' marker untouched */
}

static int solveMaze(void) {
    if (rows == 0 || cols == 0) {
        fprintf(stderr, "Error: empty maze.\n");
        return 0;
    }

    Point start, end;
    if (!findChar('#', &start)) {
        fprintf(stderr, "Error: no start '#' found in maze.\n");
        return 0;
    }
    if (!findChar('*', &end)) {
        fprintf(stderr, "Error: no end '*' found in maze.\n");
        return 0;
    }

    printf("Input maze:\n");
    printMaze();
    putchar('\n');

    if (bfs(start, end)) {
        markPath(start, end);
        printf("Solved maze (path marked with '.'):\n");
        printMaze();
        putchar('\n');
    } else {
        printf("No path exists between start '#' and end '*'.\n\n");
    }

    return 1;
}

/* ---------- main ------------------------------------------------ */

int main(int argc, char *argv[]) {
    if (argc > 1) {
        /* File mode: solve a single maze from file */
        FILE *fp = fopen(argv[1], "r");
        if (!fp) {
            fprintf(stderr, "Could not open file '%s'\n", argv[1]);
            return 1;
        }

        readMaze(fp);
        fclose(fp);
        solveMaze();
        return 0;
    }

    /* Interactive mode: solve multiple mazes */
    fprintf(stderr, "Enter mazes (finish each with 'end' on a new line).\n");
    fprintf(stderr, "Type 'end program' to exit.\n\n");

    int mazeCount = 0;
    while (1) {
        mazeCount++;
        fprintf(stderr, "--- Maze #%d ---\n", mazeCount);
        fprintf(stderr, "Enter maze (or 'end program' to quit):\n");

        int result = readMaze(stdin);
        if (result == 0) {
            /* User typed "end program" */
            fprintf(stderr, "Program terminated by user.\n");
            break;
        }

        if (rows > 0) {
            solveMaze();
        } else if (feof(stdin)) {
            /* Input closed (Ctrl+D) without an explicit 'end program' */
            fprintf(stderr, "End of input reached, exiting.\n");
            break;
        } else {
            fprintf(stderr, "Empty maze detected, skipping...\n\n");
        }

        fprintf(stderr, "\n");
    }

    return 0;
}