// ndd-root-save — сохранение файла с правами администратора (Windows).
// Запускается из Notepad-- через ShellExecuteEx с verb "runas" (диалог UAC).
// Аналог Linux-хелпера src/linux/ndd-root-save (pkexec).
//
// Использование: ndd-root-save.exe <temp-file> <target-path> <result-file>
//   temp-file   — файл с подготовленным содержимым (кодировка + BOM);
//   target-path — целевой файл;
//   result-file — сюда пишется текст ошибки (UTF-8) для показа в приложении.
//
// Коды выхода: 0 — успех; 1 — ошибка записи/создания цели; 2 — неверные аргументы;
// 3 — временный файл не найден; 4 — каталог цели не найден.
//
// Перезапись существующего файла выполняется через CreateFile(GENERIC_WRITE,
// OPEN_EXISTING) + WriteFile + SetEndOfFile: сохраняются ACL, владелец и атрибуты
// цели (аналог "cat >" в Linux-хелпере). Атрибут "только чтение" временно снимается
// и восстанавливается после записи. Новый файл создаётся с ACL по умолчанию
// (аналог install -m 0644).

#include <windows.h>
#include <cstdio>

static void writeResult(const wchar_t* path, const char* text)
{
    HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return;
    DWORD written = 0;
    WriteFile(h, text, static_cast<DWORD>(lstrlenA(text)), &written, nullptr);
    CloseHandle(h);
}

// Каталог из полного пути (буфер должен быть не меньше MAX_PATH).
static void dirName(const wchar_t* path, wchar_t* dir)
{
    lstrcpynW(dir, path, MAX_PATH);
    wchar_t* lastSlash = nullptr;
    for (wchar_t* p = dir; *p; ++p)
    {
        if (*p == L'\\' || *p == L'/')
            lastSlash = p;
    }
    if (lastSlash)
        *lastSlash = L'\0';
    else
        dir[0] = L'\0';
}

int wmain(int argc, wchar_t* argv[])
{
    if (argc != 4)
        return 2;

    const wchar_t* src = argv[1];
    const wchar_t* dst = argv[2];
    const wchar_t* res = argv[3];

    // Читаем временный файл целиком. Антивирус/индексатор может кратковременно
    // держать файл открытым (ERROR_SHARING_VIOLATION) — повторяем попытки.
    HANDLE hSrc = INVALID_HANDLE_VALUE;
    DWORD srcError = 0;
    for (int attempt = 0; attempt < 10; ++attempt)
    {
        hSrc = CreateFileW(src, GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hSrc != INVALID_HANDLE_VALUE)
            break;
        srcError = GetLastError();
        if (srcError != ERROR_SHARING_VIOLATION && srcError != ERROR_LOCK_VIOLATION)
            break;
        Sleep(200);
    }
    if (hSrc == INVALID_HANDLE_VALUE)
    {
        char msg[1024];
        snprintf(msg, sizeof(msg), "cannot open temp file '%ls' (Win32 error %lu)",
                 src, srcError);
        writeResult(res, msg);
        return 3;
    }

    LARGE_INTEGER size = {};
    if (!GetFileSizeEx(hSrc, &size) || size.QuadPart < 0 || size.QuadPart > 0x7FFFFFFF)
    {
        CloseHandle(hSrc);
        writeResult(res, "temp file is too large or unreadable");
        return 3;
    }

    const DWORD total = static_cast<DWORD>(size.QuadPart);
    char* buf = static_cast<char*>(HeapAlloc(GetProcessHeap(), 0, total ? total : 1));
    if (!buf)
    {
        CloseHandle(hSrc);
        writeResult(res, "out of memory");
        return 1;
    }

    DWORD done = 0;
    while (done < total)
    {
        DWORD got = 0;
        if (!ReadFile(hSrc, buf + done, total - done, &got, nullptr) || got == 0)
        {
            CloseHandle(hSrc);
            HeapFree(GetProcessHeap(), 0, buf);
            writeResult(res, "failed to read temp file");
            return 3;
        }
        done += got;
    }
    CloseHandle(hSrc);

    const DWORD attrs = GetFileAttributesW(dst);
    const bool exists = (attrs != INVALID_FILE_ATTRIBUTES);
    const bool wasReadOnly = exists && (attrs & FILE_ATTRIBUTE_READONLY);

    // Снимаем "только чтение", иначе даже администратор не откроет файл на запись.
    if (wasReadOnly)
        SetFileAttributesW(dst, attrs & ~FILE_ATTRIBUTE_READONLY);

    HANDLE hDst = CreateFileW(dst, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                              exists ? OPEN_EXISTING : CREATE_NEW,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hDst == INVALID_HANDLE_VALUE)
    {
        HeapFree(GetProcessHeap(), 0, buf);
        if (wasReadOnly)
            SetFileAttributesW(dst, attrs);

        if (!exists)
        {
            wchar_t dir[MAX_PATH];
            dirName(dst, dir);
            if (dir[0] != L'\0' && GetFileAttributesW(dir) == INVALID_FILE_ATTRIBUTES)
            {
                writeResult(res, "target directory not found");
                return 4;
            }
        }
        writeResult(res, "failed to open target for writing");
        return 1;
    }

    DWORD writtenTotal = 0;
    BOOL ok = TRUE;
    while (writtenTotal < total)
    {
        DWORD written = 0;
        // Пишем кусками по 1 МБ — надёжно для больших документов.
        const DWORD chunk = (total - writtenTotal > (1u << 20)) ? (1u << 20) : (total - writtenTotal);
        if (!WriteFile(hDst, buf + writtenTotal, chunk, &written, nullptr) || written == 0)
        {
            ok = FALSE;
            break;
        }
        writtenTotal += written;
    }

    if (ok)
        ok = SetEndOfFile(hDst);

    CloseHandle(hDst);
    HeapFree(GetProcessHeap(), 0, buf);

    // Восстанавливаем атрибут "только чтение", как был у цели.
    if (wasReadOnly)
        SetFileAttributesW(dst, attrs);

    if (!ok)
    {
        writeResult(res, "failed to write target file");
        return 1;
    }

    return 0;
}
