#pragma once
#include <memory>
#include <string>
#include <Windows.h>

#include "base/Singleton.h"

#define WINDOW_GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#define WINDOW_GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))

namespace Alder
{
    struct WindowImpl;

    class Window : public Singleton
    {
        friend LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    public:
        Window() noexcept;
        ~Window();

        void startUp() override;
        void shutDown() override;

        void create(int windowWidth, int windowHeight, const std::string &windowName);
        void updateMouse(int x, int y);
        bool processMessages() const;
        HWND hwnd() const;
        int width() const;
        int height() const;

        // keyboard
        bool isKeyDown(int key) const;
        // mouse
        bool isMouseButtonDown(int button) const;
        int mouseX() const;
        int mouseY() const;
        int mouseDeltaX() const;
        int mouseDeltaY() const;
        void clipMouseToWindow() const;

    private:
        void lockMouse();
        void unlockMouse();

        std::unique_ptr<WindowImpl> impl_ = nullptr;
    };

    extern Window g_window;
}
