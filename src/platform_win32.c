// platform_win32.c - Microsoft Windows platform backend source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

typedef int velocity_platform_win32_seen;

#ifdef _WIN32

#include "velocity.h"

#include <windows.h>
#include <GL/gl.h>

static HWND  hwnd;
static HDC   hdc;
static HGLRC hglrc;
static int   cur_w, cur_h;
static int   quit_flag;
static int   class_registered;

static int map_vk(WPARAM vk)
{
    if (vk >= 'A' && vk <= 'Z') return K_A + (int)(vk - 'A');
    if (vk >= '0' && vk <= '9') return K_0 + (int)(vk - '0');
    if (vk >= VK_F1 && vk <= VK_F12) return K_F1 + (int)(vk - VK_F1);
    switch (vk) {
    case VK_UP:      return K_UP;
    case VK_DOWN:    return K_DOWN;
    case VK_LEFT:    return K_LEFT;
    case VK_RIGHT:   return K_RIGHT;
    case VK_SPACE:   return K_SPACE;
    case VK_RETURN:  return K_ENTER;
    case VK_ESCAPE:  return K_ESC;
    case VK_TAB:     return K_TAB;
    case VK_BACK:    return K_BACKSPACE;
    case VK_SHIFT:   return K_SHIFT;
    case VK_CONTROL: return K_CTRL;
    case VK_MENU:    return K_ALT;
    }
    return K_NONE;
}

static LRESULT CALLBACK wnd_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CLOSE:
        quit_flag = 1;
        return 0;
    case WM_SIZE:
        cur_w = (int)LOWORD(lp);
        cur_h = (int)HIWORD(lp);
        return 0;
    case WM_KILLFOCUS:
        memset(g_key_down, 0, sizeof(g_key_down));
        return 0;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN: {
        int k = map_vk(wp);
        if (k != K_NONE) {
            g_key_down[k]  = 1;
            g_key_press[k] = 1;   /* auto-repeat also counts as a press */
            g_last_key     = k;
        }
        if (msg == WM_SYSKEYDOWN && wp == VK_F4)
            break;                /* let Alt+F4 close the window */
        return 0;
    }
    case WM_KEYUP:
    case WM_SYSKEYUP: {
        int k = map_vk(wp);
        if (k != K_NONE)
            g_key_down[k] = 0;
        return 0;
    }
    default:
        break;
    }
    return DefWindowProcA(h, msg, wp, lp);
}

int plat_open(int w, int h, int fullscreen, const char *title)
{
    PIXELFORMATDESCRIPTOR pfd;
    DWORD style;
    RECT rc;
    int pf, x, y, ww, wh;

    quit_flag = 0;

    if (!class_registered) {
        WNDCLASSA wc;
        memset(&wc, 0, sizeof(wc));
        wc.style         = CS_OWNDC;
        wc.lpfnWndProc   = wnd_proc;
        wc.hInstance     = GetModuleHandleA(NULL);
        wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
        wc.lpszClassName = "VelocityCarRaceWnd";
        if (!RegisterClassA(&wc))
            return 0;
        class_registered = 1;
    }

    if (fullscreen) {
        /* borderless window covering the whole desktop */
        style = WS_POPUP | WS_VISIBLE;
        x = 0;
        y = 0;
        ww = GetSystemMetrics(SM_CXSCREEN);
        wh = GetSystemMetrics(SM_CYSCREEN);
    } else {
        style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
        rc.left = 0; rc.top = 0; rc.right = w; rc.bottom = h;
        AdjustWindowRect(&rc, style, FALSE);
        ww = rc.right - rc.left;
        wh = rc.bottom - rc.top;
        x = CW_USEDEFAULT;
        y = CW_USEDEFAULT;
    }

    hwnd = CreateWindowA("VelocityCarRaceWnd", title, style,
                         x, y, ww, wh, NULL, NULL,
                         GetModuleHandleA(NULL), NULL);
    if (!hwnd)
        return 0;

    hdc = GetDC(hwnd);
    memset(&pfd, 0, sizeof(pfd));
    pfd.nSize      = sizeof(pfd);
    pfd.nVersion   = 1;
    pfd.dwFlags    = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 24;
    pfd.cDepthBits = 16;
    pf = ChoosePixelFormat(hdc, &pfd);
    if (!pf || !SetPixelFormat(hdc, pf, &pfd)) {
        DestroyWindow(hwnd);
        hwnd = NULL;
        return 0;
    }
    hglrc = wglCreateContext(hdc);
    if (!hglrc) {
        DestroyWindow(hwnd);
        hwnd = NULL;
        return 0;
    }
    wglMakeCurrent(hdc, hglrc);

    GetClientRect(hwnd, &rc);
    cur_w = (int)(rc.right - rc.left);
    cur_h = (int)(rc.bottom - rc.top);
    memset(g_key_down, 0, sizeof(g_key_down));
    return 1;
}

void plat_close(void)
{
    if (!hwnd)
        return;
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(hglrc);
    ReleaseDC(hwnd, hdc);
    DestroyWindow(hwnd);
    hwnd = NULL;
}

int plat_pump(void)
{
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT)
            quit_flag = 1;
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return !quit_flag;
}

void plat_swap(void)
{
    if (hdc)
        SwapBuffers(hdc);
}

double plat_now(void)
{
    static LARGE_INTEGER freq;
    LARGE_INTEGER t;
    if (!freq.QuadPart)
        QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart / (double)freq.QuadPart;
}

void plat_sleep_ms(int ms)
{
    if (ms > 0)
        Sleep((DWORD)ms);
}

int plat_w(void) { return cur_w; }
int plat_h(void) { return cur_h; }

const char *plat_exe_dir(void)
{
    static char dir[MAX_PATH];
    DWORD n;
    char *slash;

    if (!dir[0]) {
        n = GetModuleFileNameA(NULL, dir, (DWORD)sizeof(dir));
        if (n > 0 && n < sizeof(dir)) {
            slash = strrchr(dir, '\\');
            if (slash)
                *slash = '\0';
        }
        if (!dir[0])
            strcpy(dir, ".");
    }
    return dir;
}

/* the game defines a standard main(); provide WinMain so the program
 * links as a GUI application (-mwindows) without a console window */
int main(int argc, char **argv);

int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR cmd, int show)
{
    (void)hi; (void)hp; (void)cmd; (void)show;
    return main(0, NULL);
}

#endif /* _WIN32 */
