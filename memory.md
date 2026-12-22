# memory.md — Памятка по проекту Notepad-- (ndd)

Компактные факты, которые полезно помнить между сессиями. Углублённые детали — в
`AGENTS.md` и `rules.md`.

## Сборка (CMake, Qt5/Qt6)
- Выбор Qt: `cmake/QtVersionSetup.cmake`, **Qt6 по умолчанию** (`QT_VERSION_MAJOR=6`).
- Пресеты: `windows-x64` (Qt5), `windows-x64-qt6`, `linux-x64` (Qt5), `linux-x64-qt6`.
  Qt6-пресеты → каталог `build-qt6`.
- Windows (MSVC 2022 + Qt 5.15.14): плагины → `build/bin/plugin/*.dll`;
  exe → `build/Release/NotePad--.exe`; QScintilla → `qmyedit_qt5.lib`.
- Linux (Gentoo, Qt 6.11.3 + Ninja): exe → `build-qt6/NotePad--`;
  плагины → `build-qt6/bin/plugin/*.so`; QScintilla → `libqmyedit_qt6.a` (PIC ON).
  Для загрузки плагинов при запуске: симлинк `build-qt6/plugin → bin/plugin`.
- Qt6-модули: Core Gui Widgets Concurrent Network PrintSupport Xml Sql
  Core5Compat LinguistTools. Qt5: + XmlPatterns, без Core5Compat.
- На Linux-машине Qt5 не установлен — Qt5-регрессия только на Windows.

## Пути и инструменты
- Windows: `lrelease` — `C:\dev\QT\Qt5.15.14-Windows-x86_64-VS2022-17.10.3\bin\lrelease.exe`;
  CMake — `C:\Strawberry\c\bin\cmake.exe` (3.29.2).
- Linux (Gentoo): Qt 6.11.3 (`qmake6` в PATH), GCC 16.2.1, CMake 4.3.5, Ninja;
  `lrelease` находится через `Qt6::lrelease`. Рабочая копия: `/home/brooklyn/src/ndd`.

## Локализация
- UI: `src/realcompare_ru.ts` / `.qm` → `:/realcompare_ru.qm`.
- QScintilla: `src/qscint/src/qscintilla_ru.ts` / `.qm` → `:/qscintilla_ru.qm` (845 сообщений, все finished).
- `LANGS_KEY`: 0=авто, 1=Chinese, 2=English, 3=Russian.
- Переключение: `CCNotePad::slot_changeRussian()`.
- QScintilla-перевод: отдельный `m_qscintTranslator`.

## Кодировки
- Работа с кириллицей (русский текст, EDIFACT). Не путать с китайскими кодировками (GBK/GB2312).
- Автоопределение: вендоренный **uchardet v0.0.8** (`src/uchardet/`, статическая либа,
  Mozilla universalchardet, лицензия MPL 1.1/GPL 2+/LGPL 2.1+). `Encode::detectByUchardet()`
  маппит имена charset → CODE_ID (регистронезависимо: uchardet возвращает «WINDOWS-1251»).
- uchardet вызывается до GBK в `CheckUnicodeWithoutBOM` и безусловно по образцу в
  `scanFileRealCode`; `guessCyrillicCode` удалён. GBK-fallback в `scanFileOutPut` сохранён.
- Проверено (22.12.2026): CP1251/KOI8-R/CP866/ISO-8859-5 определяются верно, китайский
  GBK/UTF-8/BOM/UTF-16/ASCII без регрессий.Known limitation: текст ЦЕЛИКОМ ПРОПИСНЫМИ
  CP1251 неотличим от строчного KOI8-R — uchardet не добирает confidence (ROADMAP §2В).

## Ключевые файлы
- Главное окно: `src/cceditor/ccnotepad.{h,cpp}` (~10K строк).
- Редактор: `src/scintillaeditview.cpp` (~124 KB).
- Ресурсы .qm: `src/RealCompare.qrc`.
- Версия QScintilla: 2.13.1 + локальные Qt6-правки (собирается под Qt6).
- Формат исходников `src/`: преимущественно CRLF + табы, часть с UTF-8 BOM — сохранять.

## Статус переноса
- ✅ Русская локализация перенесена в активный форк.
- ✅ CMake-система перенесена и собрана (exe + lib + плагины DLL).
- ✅ Плагины `ndd-jstool`, `ndd-xmltool`, `ndd-compareplus` перенесены.
- ✅ Плагин `ndd-edi` (EDI-анализатор) создан и собран как DLL.
- ✅ Починен `src/qscint/src/Qsci/qsciglobal.h` (статическая сборка).
- ✅ Созданы `AGENTS.md`, `rules.md`, `memory.md` (локальные, в `.gitignore`).

## Порт под Qt6 (22.12.2026, Linux)
- ✅ Полная сборка `linux-x64-qt6` без ошибок; запуск offscreen; все 4 плагина
  грузятся (dlopen, ABI-символы `NDD_PROC_IDENTIFY`/`NDD_PROC_MAIN` целы).
- Ключевые правки: `setIniCodec` под version-guard'ами (16 мест); `QRegExp` →
  `QRegularExpression` (+ `countRegexMatches` в scintillaeditview.cpp); `QChar`
  без неявных int/wchar_t; `QVariant.toInt()` вместо `operator>=`;
  `setMargin` → `setContentsMargins`; недостающие `<cstring>/<cstdint>/<QFile>/<QTextCodec>`;
  PIC для статической qscint (линкуется в .so).
- `ccnotepad.ui`: класс возвращён `CCNotePad` (контекст переводов + `Ui::CCNotePad`);
  слот `slot_changeRussian()` объявлен в `<slots>` (иначе Qt6 uic → невалидный PMF).
- ⚠️ Qt5-регрессия не проверена (Qt5 нет на Linux-машине); правки dual-compatible.
- ⚠️ Функциональное UI-тестирование (кодировки, EDI) не покрыто offscreen-тестом.

## Плагин ndd-edi
- Адаптация NppEdiAnalyzer → Notepad--, C++/Qt (нативный, не C#).
- Оригинал: `github.com/innox80/NppEdiAnalyzer`.
- Файлы: `ndd-edi/{ediexport,instanceobj,edianalyzer,panel}.{h,cpp}` + `CMakeLists.txt`.
- Автор **brooklyn**; меню: Format/Un-Format EDIFACT + Structure View (подменю `m_menuType=1`).
- SQLite-база `NppEdiAnalyzer.db` рядом с DLL; драйвер **QSQLITE** (`Qt5::Sql` / `Qt6::Sql`), без внешней `System.Data.SQLite.dll`.
- База **в репозитории**: `src/plugin/ndd-edi/NppEdiAnalyzer.db` (с коммита 8ec549a, есть в теге v2.0.0); POST_BUILD-копия к плагину + install-правила.
- Панель: таблица Value/Element/Component; двойной клик — `SCN_DOUBLECLICK`.

## Плагин ndd-compareplus
- Адаптация comparePlus для Notepad++.
- Оригинал: `github.com/pnedev/comparePlus`.

## Git
- Коммиты — **на русском**.
- Файлы правил + `.mimocode/` в `.gitignore` (не коммитятся).
- Remote: `origin` → `github.com/Brooklyn2001/notepad--`.