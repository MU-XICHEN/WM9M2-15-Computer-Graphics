#include <string>
#include "window/Window.h"

namespace Alder
{
    struct WindowImpl
    {
        HWND hwnd_ = nullptr;
        HINSTANCE hInstance_ = GetModuleHandle(NULL);
        std::string windowName_;
        bool classRegistered_ = false;
        int windowWidth_ = 0;
        int windowHeight_ = 0;

        // keyboard
        bool keys_[256] = {false};
        // mouse
        int mouseX_ = 0;
        int mouseY_ = 0;
        bool mouseButtons_[3] = {false};
        bool hasMousePosition_ = false;
        int mouseDeltaX_ = 0;
        int mouseDeltaY_ = 0;
        bool cursorLocked_ = false;
        POINT mouseCenter_ = {0, 0}; // client center in screen coordinates
    };

    Window::Window() noexcept = default;
    Window::~Window() = default;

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
     *                  ├─ 2. WindowProc(WM_NCDESTROY)  // hwnd_ = nullptr;
     *                  └─ 3. DestroyWindow returns     // OS destroys HWND
     *
     * // Now, the window has been destroyed completely.
     * PeekMessage(&msg, ...)                           // Iteration N+1: receives WM_QUIT -> exit loop
     */
    LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        switch (uMsg)
        {
        case WM_SETFOCUS:
        case WM_MOVE:
            // keep a released cursor free when focus or window geometry changes
            if (g_window.impl_->cursorLocked_)
            {
                g_window.lockMouse();
            }
            return 0;
        case WM_SIZE:
            if (wParam == SIZE_MINIMIZED)
            {
                g_window.unlockMouse();
            }
            else if (g_window.impl_->cursorLocked_)
            {
                g_window.lockMouse();
            }
            return 0;
        case WM_KILLFOCUS:
            g_window.unlockMouse();
            return 0;
        case WM_KEYDOWN:
            g_window.impl_->keys_[(unsigned int)wParam] = true;
            if (wParam == VK_ESCAPE)
            {
                g_window.unlockMouse();
            }
            return 0;
        case WM_KEYUP:
            g_window.impl_->keys_[(unsigned int)wParam] = false;
            return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
            g_window.updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
            g_window.impl_->mouseButtons_[MOUSE_BUTTON_LEFT] = uMsg == WM_LBUTTONDOWN;
            // only client-area presses recapture the cursor
            if (uMsg == WM_LBUTTONDOWN && !g_window.impl_->cursorLocked_)
            {
                g_window.lockMouse();
            }
            return 0;
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
            g_window.updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
            g_window.impl_->mouseButtons_[MOUSE_BUTTON_RIGHT] = uMsg == WM_RBUTTONDOWN;
            return 0;
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
            g_window.updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
            g_window.impl_->mouseButtons_[MOUSE_BUTTON_MIDDLE] = uMsg == WM_MBUTTONDOWN;
            return 0;
        case WM_MOUSEMOVE:
            g_window.updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
            return 0;
        case WM_DESTROY:
            g_window.unlockMouse();
            // destroy business logic or resources associated with the window after the message loop exits, and post quit message here.
            PostQuitMessage(0);
            return 0;
        case WM_NCDESTROY:
            // This is the final message received before the window is destroyed.
            // the singleton remains alive after its native window is gone.
            g_window.impl_->hwnd_ = nullptr;
            break;
        }
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }

    // Restricts the mouse cursor to the window's client area
    void Window::clipMouseToWindow() const
    {
        // creation messages can arrive before CreateWindowEx returns the handle
        if (!impl_->hwnd_)
        {
            return;
        }

        RECT rect;
        GetClientRect(impl_->hwnd_, &rect);
        POINT ul;
        ul.x = rect.left;
        ul.y = rect.top;
        POINT lr;
        lr.x = rect.right;
        lr.y = rect.bottom;
        MapWindowPoints(impl_->hwnd_, nullptr, &ul, 1);
        MapWindowPoints(impl_->hwnd_, nullptr, &lr, 1);
        rect.left = ul.x;
        rect.top = ul.y;
        rect.right = lr.x;
        rect.bottom = lr.y;
        ClipCursor(&rect);
    }

    void Window::lockMouse()
    {
        if (!impl_->hwnd_ || GetFocus() != impl_->hwnd_ || IsIconic(impl_->hwnd_))
        {
            return;
        }

        clipMouseToWindow();
        if (!impl_->cursorLocked_)
        {
            ShowCursor(FALSE);
            impl_->cursorLocked_ = true;
        }

        // refresh the center for next mouse movement.
        RECT rect;
        GetClientRect(impl_->hwnd_, &rect);
        impl_->mouseX_ = (rect.left + rect.right) / 2;
        impl_->mouseY_ = (rect.top + rect.bottom) / 2;
        impl_->mouseCenter_ = {impl_->mouseX_, impl_->mouseY_};
        ClientToScreen(impl_->hwnd_, &impl_->mouseCenter_);
        impl_->mouseDeltaX_ = 0;
        impl_->mouseDeltaY_ = 0;
        impl_->hasMousePosition_ = false;
        SetCursorPos(impl_->mouseCenter_.x, impl_->mouseCenter_.y);
    }

    void Window::unlockMouse()
    {
        ClipCursor(nullptr);
        // balance cursor visibility only when leaving the locked state
        if (impl_->cursorLocked_)
        {
            ShowCursor(TRUE);
        }
        impl_->cursorLocked_ = false;
        impl_->mouseDeltaX_ = 0;
        impl_->mouseDeltaY_ = 0;
        impl_->hasMousePosition_ = false;
    }

    void Window::startUp()
    {
        impl_ = std::make_unique<WindowImpl>();
    }

    void Window::shutDown()
    {
        unlockMouse();

        // the close button may have already destroyed the native window.
        if (impl_->hwnd_)
        {
            DestroyWindow(impl_->hwnd_);
        }

        if (impl_->classRegistered_)
        {
            const std::wstring wname(impl_->windowName_.begin(), impl_->windowName_.end());
            UnregisterClass(wname.c_str(), impl_->hInstance_);
        }

        impl_.reset();
    }

    void Window::create(int windowWidth, int windowHeight, const std::string &windowName)
    {
        impl_->windowWidth_ = windowWidth;
        impl_->windowHeight_ = windowHeight;

        // Initialization code for the window goes here
        WNDCLASSEX wc = {0};
        impl_->windowName_ = windowName;
        wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
        wc.lpfnWndProc = WindowProc;
        wc.cbClsExtra = 0;
        wc.cbWndExtra = 0;
        wc.hInstance = impl_->hInstance_;
        wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);
        wc.hIconSm = wc.hIcon;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
        wc.lpszClassName = NULL;
        std::wstring wname = std::wstring(windowName.begin(), windowName.end());
        wc.lpszClassName = wname.c_str();
        wc.cbSize = sizeof(WNDCLASSEX);
        impl_->classRegistered_ = RegisterClassEx(&wc) != 0;

        // compute outer window size and create the window.
        DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
        RECT windowRect = {0, 0, static_cast<LONG>(windowWidth), static_cast<LONG>(windowHeight)};
        AdjustWindowRect(&windowRect, WS_OVERLAPPEDWINDOW, FALSE);

        impl_->hwnd_ = CreateWindowEx(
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
            impl_->hInstance_,
            NULL);

        // focus the window and lock the cursor for camera look.
        if (impl_->hwnd_)
        {
            SetFocus(impl_->hwnd_);
            lockMouse();
        }
    }

    void Window::updateMouse(int x, int y)
    {
        if (!impl_->hwnd_ || GetFocus() != impl_->hwnd_ || IsIconic(impl_->hwnd_))
        {
            return;
        }

        if (impl_->cursorLocked_)
        {
            // sample the live cursor so queued warp messages cannot introduce reverse deltas
            POINT position;
            if (!GetCursorPos(&position))
            {
                return;
            }

            int deltaX = position.x - impl_->mouseCenter_.x;
            int deltaY = position.y - impl_->mouseCenter_.y;
            impl_->mouseDeltaX_ += deltaX;
            impl_->mouseDeltaY_ += deltaY;
            if (deltaX != 0 || deltaY != 0)
            {
                SetCursorPos(impl_->mouseCenter_.x, impl_->mouseCenter_.y);
            }

            ScreenToClient(impl_->hwnd_, &position);
            impl_->mouseX_ = position.x;
            impl_->mouseY_ = position.y;
            return;
        }

        // use the first reported position as the baseline
        impl_->mouseX_ = x;
        impl_->mouseY_ = y;
        impl_->hasMousePosition_ = true;
    }

    bool Window::processMessages() const
    {
        // start a new frame before dispatching input messages
        impl_->mouseDeltaX_ = 0;
        impl_->mouseDeltaY_ = 0;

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
            DispatchMessage(&msg); // WM_CLOSE will destroy the window in window procedure.
        }
        return running;
    }

    HWND Window::hwnd() const { return impl_->hwnd_; }

    int Window::width() const { return impl_->windowWidth_; }

    int Window::height() const { return impl_->windowHeight_; }

    bool Window::isKeyDown(int key) const { return key >= 0 && key < 256 && impl_->keys_[key]; }

    bool Window::isMouseButtonDown(int button) const { return button >= 0 && button < 3 && impl_->mouseButtons_[button]; }

    int Window::mouseX() const { return impl_->mouseX_; }

    int Window::mouseY() const { return impl_->mouseY_; }

    int Window::mouseDeltaX() const { return impl_->mouseDeltaX_; }

    int Window::mouseDeltaY() const { return impl_->mouseDeltaY_; }
}
