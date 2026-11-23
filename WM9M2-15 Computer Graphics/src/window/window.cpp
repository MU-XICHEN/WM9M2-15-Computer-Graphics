#include <string>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include "window/Window.h"

Window *g_window = nullptr;

static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_KEYDOWN:
        if (g_window)
            g_window->keys_[(unsigned int)wParam] = true;
        return 0;
    case WM_KEYUP:
        if (g_window)
            g_window->keys_[(unsigned int)wParam] = false;
        return 0;
    case WM_LBUTTONDOWN:
        if (g_window)
            g_window->mouseButtons_[0] = true;
        return 0;
    case WM_LBUTTONUP:
        if (g_window)
            g_window->mouseButtons_[0] = false;
        return 0;
    case WM_MOUSEMOVE:
        if (g_window)
            g_window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
        return 0;
    case WM_CLOSE:
        PostQuitMessage(0);
        exit(0);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        exit(0);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

void Window::create(int windowWidth, int windowHeight, const std::string &windowName)
{
    windowWidth_ = windowWidth;
    windowHeight_ = windowHeight;

    // Initialization code for the window goes here
    WNDCLASSEX wc = {0};
    hInstance_ = GetModuleHandle(NULL);
    windowName_ = windowName;
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = WindowProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance_;
    wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);
    wc.hIconSm = wc.hIcon;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = NULL;
    std::wstring wname = std::wstring(windowName.begin(), windowName.end());
    wc.lpszClassName = wname.c_str();
    wc.cbSize = sizeof(WNDCLASSEX);
    RegisterClassEx(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    RECT windowRect = {0, 0, static_cast<LONG>(windowWidth), static_cast<LONG>(windowHeight)};
    AdjustWindowRect(&windowRect, WS_OVERLAPPEDWINDOW, FALSE);

    hwnd_ = CreateWindowEx(
        WS_EX_APPWINDOW,
        wname.c_str(),
        wname.c_str(),
        style,
        CW_USEDEFAULT, // x position
        CW_USEDEFAULT, // y position
        windowRect.right - windowRect.left,
        windowRect.bottom - windowRect.top,
        NULL,
        NULL,
        hInstance_,
        this);

    g_window = this;
}

void Window::updateMouse(int x, int y)
{
    mouseX_ = x;
    mouseY_ = y;
}

bool Window::processMessages()
{
    MSG msg;
    ZeroMemory(&msg, sizeof(MSG));

    // handle window messages from last frame.
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT)
            return false;

        // Handle messages.
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return true;
}