#include <windows.h>
#include <ctime>
#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")

const int width = 40;
const int height = 20;
const int cellSize = 20;

int x, y;
int fruitx, fruity;
int tailX[100], tailY[100];
int tailLen;

int obstaclesX[30], obstaclesY[30];
int obstacleCount = 10;

int score;

enum Direction { STOP = 0, LEFT, RIGHT, UP, DOWN };
Direction dir;

bool gameOver = false;

int GetSpeed() {
    if (score < 50) return 150;
    else if (score < 100) return 120;
    else if (score < 200) return 90;
    return 60;
}

bool IsOnObstacle(int px, int py) {
    for (int i = 0; i < obstacleCount; i++)
        if (obstaclesX[i] == px && obstaclesY[i] == py)
            return true;
    return false;
}

void GenerateObstacles() {
    for (int i = 0; i < obstacleCount; i++) {
        obstaclesX[i] = rand() % width;
        obstaclesY[i] = rand() % height;
    }
}

void InitGame() {
    x = width / 2;
    y = height / 2;

    tailLen = 0;
    score = 0;
    dir = STOP;
    gameOver = false;

    GenerateObstacles();

    fruitx = rand() % width;
    fruity = rand() % height;

    PlaySound("music.wav", NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
}
void UpdateGame() {

    int prevX = x;
    int prevY = y;

    int prev2X, prev2Y;

    // tail
    for (int i = 0; i < tailLen; i++) {
        prev2X = tailX[i];
        prev2Y = tailY[i];
        tailX[i] = prevX;
        tailY[i] = prevY;
        prevX = prev2X;
        prevY = prev2Y;
    }

    switch (dir) {
    case LEFT: x--; break;
    case RIGHT: x++; break;
    case UP: y--; break;
    case DOWN: y++; break;
    }

    // walls
    if (x < 0 || x >= width || y < 0 || y >= height) {
        gameOver = true;
        PlaySound("gameover.wav", NULL, SND_FILENAME | SND_ASYNC);
    }

    for (int i = 0; i < tailLen; i++) {
        if (tailX[i] == x && tailY[i] == y) {
            gameOver = true;
            PlaySound("gameover.wav", NULL, SND_FILENAME | SND_ASYNC);
        }
    }


    if (IsOnObstacle(x, y)) {
        gameOver = true;
        PlaySound("gameover.wav", NULL, SND_FILENAME | SND_ASYNC);
    }

    if (x == fruitx && y == fruity) {
        score += 10;
        tailLen++;

        PlaySound("eat.wav", NULL, SND_ASYNC | SND_FILENAME);

        fruitx = rand() % width;
        fruity = rand() % height;
    }
}


void DrawCell(HDC hdc, int x, int y, HBRUSH brush) {
    RECT r = { x * cellSize, y * cellSize,
               (x + 1) * cellSize, (y + 1) * cellSize };

    FillRect(hdc, &r, brush);
}

void DrawGame(HDC hdc) {

    HBRUSH bg = CreateSolidBrush(RGB(0, 0, 50));
    RECT full = { 0, 0, width * cellSize, height * cellSize + 40 };
    FillRect(hdc, &full, bg);

    HBRUSH wall = CreateSolidBrush(RGB(120, 120, 120));
    for (int i = 0; i < obstacleCount; i++)
        DrawCell(hdc, obstaclesX[i], obstaclesY[i], wall);

    HBRUSH snake = CreateSolidBrush(RGB(0, 255, 0));
    DrawCell(hdc, x, y, snake);

    for (int i = 0; i < tailLen; i++)
        DrawCell(hdc, tailX[i], tailY[i], snake);

    HBRUSH fruit = CreateSolidBrush(RGB(255, 0, 0));
    DrawCell(hdc, fruitx, fruity, fruit);

    SetTextColor(hdc, RGB(255, 255, 255));
    SetBkMode(hdc, TRANSPARENT);

    char buf[64];
    wsprintf(buf, "Score: %d", score);
    TextOut(hdc, 10, height * cellSize + 5, buf, lstrlen(buf));

    int level = score / 50 + 1;
    wsprintf(buf, "Level: %d", level);
    TextOut(hdc, 150, height * cellSize + 5, buf, lstrlen(buf));

    if (gameOver) {
        SetTextColor(hdc, RGB(255, 0, 0));
        TextOut(hdc, width * cellSize / 2 - 80,
                height * cellSize / 2,
                "GAME OVER (R)", 13);
    }

    DeleteObject(bg);
    DeleteObject(wall);
    DeleteObject(snake);
    DeleteObject(fruit);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {

    static HDC memDC;
    static HBITMAP bmp;

    switch (msg) {

    case WM_CREATE: {
        srand(time(0));
        InitGame();

        SetTimer(hwnd, 1, GetSpeed(), NULL);

        HDC hdc = GetDC(hwnd);
        memDC = CreateCompatibleDC(hdc);
        bmp = CreateCompatibleBitmap(hdc,
            width * cellSize,
            height * cellSize + 40);

        SelectObject(memDC, bmp);
        ReleaseDC(hwnd, hdc);
        break;
    }

    case WM_TIMER:
        if (!gameOver) {
            UpdateGame();
            KillTimer(hwnd, 1);
            SetTimer(hwnd, 1, GetSpeed(), NULL);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;

    case WM_KEYDOWN:
        switch (wParam) {
        case VK_LEFT: if (dir != RIGHT) dir = LEFT; break;
        case VK_RIGHT: if (dir != LEFT) dir = RIGHT; break;
        case VK_UP: if (dir != DOWN) dir = UP; break;
        case VK_DOWN: if (dir != UP) dir = DOWN; break;

        case 'R':
            if (gameOver) InitGame();
            break;
        }
        break;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        DrawGame(memDC);

        BitBlt(hdc, 0, 0,
            width * cellSize,
            height * cellSize + 40,
            memDC, 0, 0, SRCCOPY);

        EndPaint(hwnd, &ps);
        break;
    }

    case WM_DESTROY:
        KillTimer(hwnd, 1);
        PlaySound(NULL, NULL, 0);
        DeleteObject(bmp);
        DeleteDC(memDC);
        PostQuitMessage(0);
        break;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}


int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {

    const char CLASS_NAME[] = "SnakeWindow";

    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        0,
        CLASS_NAME,
        "Snake FIXED",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        width * cellSize + 40,
        height * cellSize + 80,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(hwnd, nCmdShow);

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
