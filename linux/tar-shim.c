#include <windows.h>
#include <stdio.h>
#include <wchar.h>

static const wchar_t *PWSH = L"C:\\Program Files\\PowerShell\\7\\pwsh.exe";

static void append_quoted(wchar_t *buff_out, size_t buff_cap, const wchar_t *string_to_add)
{
    size_t next_caracter_position = wcslen(buff_out);
    for (; *string_to_add && next_caracter_position + 2 < buff_cap; string_to_add++) {
        if (*string_to_add == L'\'') buff_out[next_caracter_position++] = L'\'';
        if (*string_to_add == L'"') continue;
        buff_out[next_caracter_position++] = *string_to_add;
    }
    buff_out[next_caracter_position] = 0;
}

int wmain(int argc, wchar_t **argv)
{
    const wchar_t *zip = NULL, *dir = L".";
    int extract = 0;

    for (int i = 1; i < argc; i++) {
        const wchar_t *argument_shortcut = argv[i];
        if (wcscmp(argument_shortcut, L"-C") == 0 && i + 1 < argc) { dir = argv[++i]; continue; }
        if (argument_shortcut[0] == L'-' && argument_shortcut[1] != L'-') {
            int wants_file = 0;
            for (const wchar_t *command_argument = argument_shortcut + 1; *command_argument; command_argument++) {
                if (*command_argument == L'x') extract = 1;
                else if (*command_argument == L'f') wants_file = 1;
            }
            if (wants_file && i + 1 < argc) zip = argv[++i];
            continue;
        }
        if (!zip) zip = argument_shortcut;
    }

    if (!extract || !zip) {
        fwprintf(stderr, L"tar (zip stand-in): only 'tar -xf <file.zip> -C <folder>' is supported\n");
        return 2;
    }

    CreateDirectoryW(dir, NULL);

    static wchar_t cmd[32768];
    wcscpy(cmd, L"\"");
    wcscat(cmd, PWSH);
    wcscat(cmd, L"\" -NoProfile -NonInteractive -ExecutionPolicy Bypass -Command \""
                L"$ErrorActionPreference='Stop'; $ProgressPreference='SilentlyContinue'; "
                L"Expand-Archive -LiteralPath '");
    append_quoted(cmd, 32768, zip);
    wcscat(cmd, L"' -DestinationPath '");
    append_quoted(cmd, 32768, dir);
    wcscat(cmd, L"' -Force\"");

    STARTUPINFOW si = { sizeof si };
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        fwprintf(stderr, L"tar (zip stand-in): could not start PowerShell (error %lu)\n", GetLastError());
        return 1;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (int)code;
}
