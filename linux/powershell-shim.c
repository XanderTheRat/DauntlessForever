#include <windows.h>
#include <wchar.h>

static const wchar_t *PWSH = L"C:\\Program Files\\PowerShell\\7\\pwsh.exe";

static void append_arg(wchar_t *out, size_t buff_cap, const wchar_t *argument_to_add)
{
    size_t n = wcslen(out);
    if (n + 2 >= buff_cap) return;

    out[n++] = L' ';
    int needs = (*argument_to_add == 0) || wcspbrk(argument_to_add, L" \t\"") != NULL;
    if (!needs) {
        while (*argument_to_add && n + 1 < buff_cap) out[n++] = *argument_to_add++;
        out[n] = 0;
        return;
    }
    out[n++] = L'"';
    for (;;) {
        size_t bs = 0;
        while (*argument_to_add == L'\\') { argument_to_add++; bs++; }
        if (*argument_to_add == 0) {
            for (size_t i = 0; i < bs * 2 && n + 2 < buff_cap; i++) out[n++] = L'\\';
            break;
        }
        if (*argument_to_add == L'"') {
            for (size_t i = 0; i < bs * 2 + 1 && n + 2 < buff_cap; i++) out[n++] = L'\\';
        } else {
            for (size_t i = 0; i < bs && n + 2 < buff_cap; i++) out[n++] = L'\\';
        }
        if (n + 2 < buff_cap) out[n++] = *argument_to_add;
        argument_to_add++;
    }
    if (n + 1 < buff_cap) out[n++] = L'"';
    out[n] = 0;
}

int wmain(int argc, wchar_t **argv)
{
    static wchar_t cmd[32768];
    wcscpy(cmd, L"\"");
    wcscat(cmd, PWSH);
    wcscat(cmd, L"\"");
    for (int i = 1; i < argc; i++) {
        if (_wcsicmp(argv[i], L"-NoProfile") == 0 || _wcsicmp(argv[i], L"-nop") == 0) continue;
        append_arg(cmd, 32768, argv[i]);
    }

    STARTUPINFOW startup_info = { sizeof startup_info };
    startup_info.dwFlags = STARTF_USESTDHANDLES;
    startup_info.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    startup_info.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    startup_info.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION process_info;
    if (!CreateProcessW(PWSH, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &startup_info, &process_info)) return 1;
    WaitForSingleObject(process_info.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(process_info.hProcess, &code);
    CloseHandle(process_info.hProcess);
    CloseHandle(process_info.hThread);
    return (int)code;
}
