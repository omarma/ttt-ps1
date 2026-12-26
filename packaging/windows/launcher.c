/* "TTT-PS1 Setup.exe": opens the window of the installer (installer/setup.py) with the Python of the release
 * (runtime\python), without a console. tools/release.py builds it. */
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <wchar.h>

#define LENGTH 32768
#define TITLE L"Tekken Tag Tournament for PS1"

static wchar_t root[LENGTH], python[LENGTH], command[LENGTH];

static int stop(const wchar_t *text)
{
    MessageBoxW(NULL, text, TITLE, MB_OK | MB_ICONERROR);
    return 1;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR arguments, int show)
{
    /* settings of another Python or Tcl on this computer */
    static const wchar_t *const others[] = {L"PYTHONHOME", L"PYTHONPATH", L"PYTHONSTARTUP", L"TCL_LIBRARY", L"TK_LIBRARY"};
    STARTUPINFOW startup = {.cb = sizeof startup};
    PROCESS_INFORMATION process;
    DWORD length = GetModuleFileNameW(NULL, root, LENGTH);
    wchar_t *name = wcsrchr(root, L'\\');

    if (length == 0 || length > LENGTH / 2 || name == NULL)
        return stop(L"The path of this folder is too long.");
    *name = 0;
    _snwprintf(python, LENGTH - 1, L"%ls\\runtime\\python\\pythonw.exe", root);
    if (GetFileAttributesW(python) == INVALID_FILE_ATTRIBUTES)
        return stop(L"The folder \"runtime\" is not beside this program. Extract the whole ZIP into a folder, then open it there.");
    for (int i = 0; i < 5; i++)
        SetEnvironmentVariableW(others[i], NULL);
    SetEnvironmentVariableW(L"PYTHONNOUSERSITE", L"1");
    _snwprintf(command, LENGTH - 1, L"\"%ls\" \"%ls\\installer\\setup.py\"", python, root);
    if (!CreateProcessW(python, command, NULL, NULL, FALSE, 0, NULL, root, &startup, &process))
        return stop(L"The installer could not start. Try Setup.cmd instead.");
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return 0;
}
