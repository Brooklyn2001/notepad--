# memory.md — Памятка по проекту Notepad-- (ndd)

Компактные факты, которые полезно помнить между сессиями. Углублённые детали — в
`AGENTS.md` и `rules.md`.

## Сборка (Qt5, CMake)
- Пресет: `cmake --preset windows-x64` (MSVC 2022 + Qt 5.15.14).
- Плагины → `build/bin/plugin/*.dll`; exe → `build/Release/NotePad--.exe`.
- QScintilla из исходников → `qmyedit_qt5.lib`.

## Пути и инструменты
- `lrelease`: `C:\dev\QT\Qt5.15.14-Windows-x86_64-VS2022-17.10.3\bin\lrelease.exe`.
- CMake: `C:\Strawberry\c\bin\cmake.exe` (3.29.2).

## Локализация
- UI: `src/realcompare_ru.ts` / `.qm` → `:/realcompare_ru.qm`.
- QScintilla: `src/qscint/src/qscintilla_ru.ts` / `.qm` → `:/qscintilla_ru.qm` (845 сообщений, все finished).
- `LANGS_KEY`: 0=авто, 1=Chinese, 2=English, 3=Russian.
- Переключение: `CCNotePad::slot_changeRussian()`.
- QScintilla-перевод: отдельный `m_qscintTranslator`.

## Кодировки
- Работа с кириллицей (русский текст, EDIFACT). Не путать с китайскими кодировками (GBK/GB2312).

## Ключевые файлы
- Главное окно: `src/cceditor/ccnotepad.{h,cpp}` (~8.5K строк).
- Редактор: `src/scintillaeditview.cpp` (~124 KB).
- Ресурсы .qm: `src/RealCompare.qrc`.
- Версия QScintilla: 2.13.1.

## Статус переноса (эта сессия)
- ✅ Русская локализация перенесена в `C:\LLM\notepad--`.
- ✅ CMake-система перенесена и собрана (exe + lib + плагины DLL).
- ✅ Плагины `ndd-jstool`, `ndd-xmltool`, `ndd-compareplus` перенесены.
- ✅ Плагин `ndd-edi` (EDI-анализатор) создан и собран как DLL.
- ✅ Починен `src/qscint/src/Qsci/qsciglobal.h` (статическая сборка).
- ✅ Созданы `AGENTS.md`, `rules.md`, `memory.md` (локальные, в `.gitignore`).
- ✅ Изменения закоммичены и запушены в `origin/master`.

## Плагин ndd-edi
- Адаптация NppEdiAnalyzer → Notepad--, C++/Qt (нативный, не C#).
- Оригинал: `github.com/innox80/NppEdiAnalyzer`.
- Файлы: `ndd-edi/{ediexport,instanceobj,edianalyzer,panel}.{h,cpp}` + `CMakeLists.txt`.
- Автор **brooklyn**; меню: Format/Un-Format EDIFACT + Structure View (подменю `m_menuType=1`).
- SQLite-база `NppEdiAnalyzer.db` рядом с DLL; драйвер **QSQLITE** (`Qt5::Sql`), без внешней `System.Data.SQLite.dll`.
- Панель: таблица Value/Element/Component; двойной клик — `SCN_DOUBLECLICK`.

## Плагин ndd-compareplus
- Адаптация comparePlus для Notepad++.
- Оригинал: `github.com/pnedev/comparePlus`.

## Git
- Коммиты — **на русском**.
- Файлы правил + `.mimocode/` в `.gitignore` (не коммитятся).
- Remote: `origin` → `github.com/Brooklyn2001/notepad--`.