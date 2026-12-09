#pragma once
#include <string>
#include <Windows.h>

#define WINDOW_GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#define WINDOW_GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))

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

private:
    HWND hwnd_;
    HINSTANCE hInstance_;
    std::string windowName_;
    int windowWidth_;
    int windowHeight_;

    // key presses
    bool keys_[256] = {false};
    int mouseX_;
    int mouseY_;
    bool mouseButtons_[3] = {false};
};
