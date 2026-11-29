// The browser build's entry point: what the C runtime's startup does on
// Windows before it calls WinMain.

#include <windows.h>

#include <emscripten.h>

#include <stdio.h>
#include <string.h>

void InitFiles();
void InitWindow();

int main(int argc, char **argv)
{
    InitFiles();
    InitWindow();
    // The command line the game would get on Windows, after the program's name.
    static char commandLine[1024] = "";
    for (int i = 1; i < argc; i++)
        snprintf(commandLine + strlen(commandLine), sizeof commandLine - strlen(commandLine), "%s%s",
                 i > 1 ? " " : "", argv[i]);
    printf("WinMain(\"%s\")\n", commandLine);
    int result = WinMain(NULL, NULL, commandLine, SW_SHOWDEFAULT);
    printf("WinMain returned %d\n", result);
    return result;
}
