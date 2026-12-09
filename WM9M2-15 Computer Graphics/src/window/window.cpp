#include <string>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include "window/Window.h"

namespace Alder
{
    Window *g_window = nullptr;

    constexpr int MOUSE_BUTTON_LEFT = 0;
    constexpr int MOUSE_BUTTON_RIGHT = 1;
    constexpr int MOUSE_BUTTON_MIDDLE = 2;

    /**
     * Window Shutdown Flow:
     *
     * PeekMessage(&msg, ...)                           // Iteration N (WM_CLOSE)
     *   └─ DispatchMessage(&msg)
     *        └─ DefWindowProc(WM_CLOSE)
     *             └─ DestroyWindow(hwnd)               // Synchronous teardown in same thread
     *                  ├─ 1. WindowProc(WM_DESTROY)    // PostQuitMessage(0) queues WM_QUIT
     *                  ├─ 2. WindowProc(WM_NCDESTROY)  // hwnd_ = nullptr; g_window = nullptr;
     *                  └─ 3. DestroyWindow returns     // OS destroys HWND
     *
     * // Now, the window has been destroyed completely.
     * PeekMessage(&msg, ...)                           // Iteration N+1: receives WM_QUIT -> exit loop
     */
    LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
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
        case WM_LBUTTONUP:
            if (g_window)
            {
                g_window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
                g_window->mouseButtons_[MOUSE_BUTTON_LEFT] = uMsg == WM_LBUTTONDOWN;
            }
            return 0;
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
            if (g_window)
            {
                g_window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
                g_window->mouseButtons_[MOUSE_BUTTON_RIGHT] = uMsg == WM_RBUTTONDOWN;
            }
            return 0;
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
            if (g_window)
            {
                g_window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
                g_window->mouseButtons_[MOUSE_BUTTON_MIDDLE] = uMsg == WM_MBUTTONDOWN;
            }
            return 0;
        case WM_MOUSEMOVE:
            if (g_window)
                g_window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
            return 0;
        case WM_DESTROY:
            // Destroy business logic or resources associated with the window before quitting, and post quit message.
            PostQuitMessage(0);
            return 0;
        case WM_NCDESTROY:
            // This is the final message received before the window is destroyed.
            if (g_window)
            {
                g_window->hwnd_ = nullptr;
                g_window = nullptr;
            }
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
        // use the first reported position as the baseline
        if (hasMousePosition_)
        {
            mouseDeltaX_ += x - mouseX_;
            mouseDeltaY_ += y - mouseY_;
        }

        mouseX_ = x;
        mouseY_ = y;
        hasMousePosition_ = true;
    }

    bool Window::processMessages() const
    {
        // start a new frame before dispatching input messages
        mouseDeltaX_ = 0;
        mouseDeltaY_ = 0;

        MSG msg;
        ZeroMemory(&msg, sizeof(MSG));

        bool running = true;
        // handle window messages from last frame.
        // PeekMessage returns TRUE/FALSE immediately, unlike GetMessage which blocks until a message is available.
        // use a while to consume all pending messages in the message queue.
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                /**
                 * click close button                                           -> send WM_CLOSE to WindowProc
                 * process WM_CLOSE in DestroyWindow() (in DefWindowProc)       -> send WM_DESTROY to WindowProc
                 * WM_DESTROY is sent to WindowProc                             -> PostQuitMessage(0) sends WM_QUIT message
                 * WM_QUIT message is received here
                 */
                running = false;
                break;
            }

            // Handle messages.
            TranslateMessage(&msg);
            DispatchMessage(&msg); // WM_QUIT will destroy the window in window procedure.
        }
        return running;
    }
}
