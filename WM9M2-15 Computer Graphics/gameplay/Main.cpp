#include <Windows.h>
#include "MainImpl.h"

int WINAPI
WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{

    int result = MainImpl::gameloop0();

    return result;
}
