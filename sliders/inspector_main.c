#include "inspector.h"

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE previous,PWSTR command,int show) {
    (void)previous;
    (void)command;
    return qft_inspector_run(instance,show,L"QFT slider inspector",NULL);
}
