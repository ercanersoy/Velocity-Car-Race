// platform_x11.c - X11 platform backend source file of this application
//
// Copyright (c) 2026 Ercan Ersoy
// This file licensed under the MIT License.
// Written by Ercan Ersoy helped by Anthropic Claude Fable 5.

typedef int velocity_platform_x11_seen;

#ifndef _WIN32

#include "velocity.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/XKBlib.h>
#include <X11/keysym.h>
#include <GL/gl.h>
#include <GL/glx.h>
#include <time.h>
#include <unistd.h>

static Display   *dpy;
static Window     win;
static GLXContext ctx;
static Colormap   cmap;
static Atom       wm_delete;
static int        cur_w, cur_h;
static int        quit_flag;

static int map_keysym(KeySym ks)
{
    if (ks >= XK_a && ks <= XK_z) return K_A + (int)(ks - XK_a);
    if (ks >= XK_A && ks <= XK_Z) return K_A + (int)(ks - XK_A);
    if (ks >= XK_0 && ks <= XK_9) return K_0 + (int)(ks - XK_0);
    if (ks >= XK_F1 && ks <= XK_F12) return K_F1 + (int)(ks - XK_F1);
    switch (ks) {
    case XK_Up:        return K_UP;
    case XK_Down:      return K_DOWN;
    case XK_Left:      return K_LEFT;
    case XK_Right:     return K_RIGHT;
    case XK_space:     return K_SPACE;
    case XK_Return:
    case XK_KP_Enter:  return K_ENTER;
    case XK_Escape:    return K_ESC;
    case XK_Tab:       return K_TAB;
    case XK_BackSpace: return K_BACKSPACE;
    case XK_Shift_L:
    case XK_Shift_R:   return K_SHIFT;
    case XK_Control_L:
    case XK_Control_R: return K_CTRL;
    case XK_Alt_L:
    case XK_Alt_R:     return K_ALT;
    }
    return K_NONE;
}

int plat_open(int w, int h, int fullscreen, const char *title)
{
    static int glx_attribs[] = {
        GLX_RGBA, GLX_DOUBLEBUFFER,
        GLX_RED_SIZE, 8, GLX_GREEN_SIZE, 8, GLX_BLUE_SIZE, 8,
        GLX_DEPTH_SIZE, 16,
        None
    };
    XVisualInfo *vi;
    XSetWindowAttributes swa;
    Window root;
    Bool detectable;

    quit_flag = 0;
    dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, "%s: cannot open X display\n", GAME_NAME);
        return 0;
    }
    root = DefaultRootWindow(dpy);
    vi = glXChooseVisual(dpy, DefaultScreen(dpy), glx_attribs);
    if (!vi) {
        fprintf(stderr, "%s: no suitable GLX visual\n", GAME_NAME);
        XCloseDisplay(dpy);
        dpy = NULL;
        return 0;
    }

    cmap = XCreateColormap(dpy, root, vi->visual, AllocNone);
    memset(&swa, 0, sizeof(swa));
    swa.colormap   = cmap;
    swa.event_mask = KeyPressMask | KeyReleaseMask | StructureNotifyMask |
                     FocusChangeMask;
    win = XCreateWindow(dpy, root, 0, 0, (unsigned)w, (unsigned)h, 0,
                        vi->depth, InputOutput, vi->visual,
                        CWColormap | CWEventMask, &swa);
    XStoreName(dpy, win, title);

    wm_delete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(dpy, win, &wm_delete, 1);

    if (fullscreen) {
        Atom state = XInternAtom(dpy, "_NET_WM_STATE", False);
        Atom fs    = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", False);
        XChangeProperty(dpy, win, state, XA_ATOM, 32, PropModeReplace,
                        (unsigned char *)&fs, 1);
    }

    ctx = glXCreateContext(dpy, vi, NULL, True);
    XFree(vi);
    if (!ctx) {
        fprintf(stderr, "%s: cannot create GL context\n", GAME_NAME);
        XDestroyWindow(dpy, win);
        XCloseDisplay(dpy);
        dpy = NULL;
        return 0;
    }

    XMapWindow(dpy, win);
    glXMakeCurrent(dpy, win, ctx);

    /* with detectable auto-repeat a held key does not generate
     * KeyRelease events, which is exactly what we want */
    XkbSetDetectableAutoRepeat(dpy, True, &detectable);

    cur_w = w;
    cur_h = h;
    memset(g_key_down, 0, sizeof(g_key_down));
    return 1;
}

void plat_close(void)
{
    if (!dpy)
        return;
    glXMakeCurrent(dpy, None, NULL);
    glXDestroyContext(dpy, ctx);
    XDestroyWindow(dpy, win);
    XFreeColormap(dpy, cmap);
    XCloseDisplay(dpy);
    dpy = NULL;
}

int plat_pump(void)
{
    XEvent e;

    while (dpy && XPending(dpy)) {
        XNextEvent(dpy, &e);
        switch (e.type) {
        case KeyPress: {
            int k = map_keysym(XLookupKeysym(&e.xkey, 0));
            if (k != K_NONE) {
                g_key_down[k]  = 1;
                g_key_press[k] = 1;
                g_last_key     = k;
            }
            break;
        }
        case KeyRelease: {
            /* filter classic auto-repeat pairs when detectable
             * auto-repeat is not supported by the server */
            if (XPending(dpy)) {
                XEvent nxt;
                XPeekEvent(dpy, &nxt);
                if (nxt.type == KeyPress &&
                    nxt.xkey.keycode == e.xkey.keycode &&
                    nxt.xkey.time == e.xkey.time) {
                    XNextEvent(dpy, &nxt); /* swallow, keep key down */
                    {
                        int k = map_keysym(XLookupKeysym(&nxt.xkey, 0));
                        if (k != K_NONE) {
                            g_key_press[k] = 1;
                            g_last_key     = k;
                        }
                    }
                    break;
                }
            }
            {
                int k = map_keysym(XLookupKeysym(&e.xkey, 0));
                if (k != K_NONE)
                    g_key_down[k] = 0;
            }
            break;
        }
        case ConfigureNotify:
            cur_w = e.xconfigure.width;
            cur_h = e.xconfigure.height;
            break;
        case FocusOut:
            memset(g_key_down, 0, sizeof(g_key_down));
            break;
        case ClientMessage:
            if ((Atom)e.xclient.data.l[0] == wm_delete)
                quit_flag = 1;
            break;
        }
    }
    return !quit_flag;
}

void plat_swap(void)
{
    if (dpy)
        glXSwapBuffers(dpy, win);
}

double plat_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

void plat_sleep_ms(int ms)
{
    struct timespec ts;
    if (ms <= 0)
        return;
    ts.tv_sec  = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

int plat_w(void) { return cur_w; }
int plat_h(void) { return cur_h; }

const char *plat_exe_dir(void)
{
    static char dir[1024];
    ssize_t n;
    char *slash;

    if (!dir[0]) {
        n = readlink("/proc/self/exe", dir, sizeof(dir) - 1);
        if (n > 0) {
            dir[n] = '\0';
            slash = strrchr(dir, '/');
            if (slash && slash != dir)
                *slash = '\0';
            else if (slash)
                dir[1] = '\0';      /* executable in the root directory */
        }
        if (!dir[0])
            strcpy(dir, ".");       /* no /proc: fall back to CWD */
    }
    return dir;
}

#endif /* !_WIN32 */
