#pragma once
#include <string>
#include <Windows.h>

#define WINDOW_GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#define WINDOW_GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))

namespace Alder
{
    class Window
    {

        friend LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    public:
        void create(int windowWidth, int windowHeight, const std::string &windowName);
        void updateMouse(int x, int y);
        bool processMessages() const;
        HWND hwnd() const { return hwnd_; }
        int width() const { return windowWidth_; }
        int height() const { return windowHeight_; }

        // keyboard
        bool isKeyDown(int key) const { return key >= 0 && key < 256 && keys_[key]; }
        // mouse
        bool isMouseButtonDown(int button) const { return button >= 0 && button < 3 && mouseButtons_[button]; }
        int mouseX() const { return mouseX_; }
        int mouseY() const { return mouseY_; }
        int mouseDeltaX() const { return mouseDeltaX_; }
        int mouseDeltaY() const { return mouseDeltaY_; }

    private:
        HWND hwnd_;
        HINSTANCE hInstance_;
        std::string windowName_;
        int windowWidth_;
        int windowHeight_;

        // keyboard
        bool keys_[256] = {false};
        // mouse
        int mouseX_ = 0;
        int mouseY_ = 0;
        bool mouseButtons_[3] = {false};
        bool hasMousePosition_ = false;
        mutable int mouseDeltaX_ = 0;
        mutable int mouseDeltaY_ = 0;
    };
}
