# memory.md — Памятка по проекту Notepad-- (ndd)

Компактные факты, которые полезно помнить между сессиями. Углублённые детали — в
`AGENTS.md` и `rules.md`.

## Сборка (CMake, Qt6-only)
- Выбор Qt: `cmake/QtVersionSetup.cmake`, жёстко Qt6 (`QT_VERSION_MAJOR=6` FORCE).
  Qt5-ветка и `QT_VERSION`-guard'ы приложения удалены 23.12.2026.
- Пресеты: `windows-x64`/`windows-x64-qt6` (MSVC 2022), `linux-x64`/`linux-x64-qt6`
  (Ninja) — все Qt6; пресеты `*-qt6` пишут в `build-qt6`, без суффикса — в `build`.
- Windows (MSVC 2022 + Qt6): exe → `build/Release/NotePad--.exe` (пресет `windows-x64`)
  или `build-qt6/...`; плагины → `bin/plugin/*.dll`; QScintilla → `qmyedit_qt6.lib`.
- Linux (Gentoo, Qt 6.11.3 + Ninja): exe → `build-qt6/NotePad--`;
  плагины → `build-qt6/bin/plugin/*.so`; QScintilla → `libqmyedit_qt6.a` (PIC ON).
  Для загрузки плагинов при запуске: симлинк `build-qt6/plugin → bin/plugin`.
- Модули Qt6: Core Gui Widgets Concurrent Network PrintSupport Xml Sql LinguistTools
  (+ Test для тестов). Core5Compat и XmlPatterns не используются; произвольные
  кодировки требуют Qt6 с ICU.
- Тесты: `ctest --test-dir build-qt6` (или `build`), таргет `test_cyrillic_encoding`,
  опция `BUILD_TESTING` (по умолчанию ON).

## Пути и инструменты
- Windows: `lrelease` берётся из `bin`-каталога установки Qt6 (путь задаётся через
  `CMAKE_PREFIX_PATH` в пресете); CMake — `C:\Strawberry\c\bin\cmake.exe` (3.29.2).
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
- QScintilla: **2.14.1 целиком** (ядро Scintilla 5.2.2), миграция с форкового
  дерева 2.13.1 — все форковые расширения перенесены (см. AGENTS.md «Сборка»).
- Формат исходников `src/`: преимущественно CRLF + табы, часть с UTF-8 BOM — сохранять.

## Статус переноса
- ✅ Русская локализация перенесена в активный форк.
- ✅ CMake-система перенесена и собрана (exe + lib + плагины DLL).
- ✅ Плагины `ndd-jstool`, `ndd-xmltool`, `ndd-compareplus` перенесены.
- ✅ Плагин `ndd-edi` (EDI-анализатор) создан и собран как DLL.
- ✅ Починен `src/qscint/src/Qsci/qsciglobal.h` (статическая сборка).
- ✅ Созданы `AGENTS.md`, `rules.md`, `memory.md` — единые для Windows/Linux,
  отслеживаются git'ом (с 30.12.2026; ранее были локальными).

## Порт под Qt6 (22–23.12.2026, Linux; финализирован как Qt6-only)
- ✅ Полная сборка `linux-x64-qt6` без ошибок; запуск offscreen; все 4 плагина
  грузятся (dlopen, ABI-символы `NDD_PROC_IDENTIFY`/`NDD_PROC_MAIN` целы).
- ✅ 23.12.2026: Qt5-ветка и `QT_VERSION`-guard'ы приложения/плагинов удалены;
  отказ от `Qt6::Core5Compat` (`QTextCodec` → `QStringDecoder/Encoder`, нужен Qt6
  с ICU); пресеты без суффикса переведены на Qt6.
- ✅ 23.12.2026: регрессионные тесты кодировок `tests/test_cyrillic_encoding.cpp`
  (QTest + CTest, `BUILD_TESTING`): BOM/UTF-16, CP1251/KOI8-R/CP866/ISO-8859-5/GBK,
  короткие строки, round-trip и BOM-политика сохранения.
- ✅ 24.12.2026: частичный бэкпорт QScintilla 2.14.1 (метка версии + лексеры
  HEX/SREC/TEKHEX), тег `v2.1.0`.
- Ключевые правки: `QRegExp` → `QRegularExpression` (+ `countRegexMatches` в
  scintillaeditview.cpp); `QChar` без неявных int/wchar_t; `setMargin` →
  `setContentsMargins`; недостающие `<cstring>/<cstdint>/<QFile>`; PIC для статической
  qscint (линкуется в .so); убран глобальный `setCodecForLocale` (кодировка назначения
  передаётся явно через `Encode::fromUnicode`).
- `ccnotepad.ui`: класс возвращён `CCNotePad` (контекст переводов + `Ui::CCNotePad`);
  слот `slot_changeRussian()` объявлен в `<slots>` (иначе Qt6 uic → невалидный PMF).
- ✅ 26.12.2026: версия синхронизирована с тегом — `project(... VERSION 2.1.0)`,
  CPack (NSIS/deb), `VersionStr` в `src/rcglobal.h`, ebuild переименован в
  `ndd-2.1.0.ebuild` (EGIT_COMMIT="v2.1.0"), добавлена запись в `changelog.txt`.
- ✅ 30.12.2026: фикс сборки свежим тулчейном Gentoo (GCC 16.2) — `#include <cstring>`
  в `src/qscint/scintilla/src/UniqueString.h` (strlen без объявления); тег `v2.1.0`
  перенесён на коммит с фиксом.
- ⚠️ Функциональное UI-тестирование (кодировки, EDI) не покрыто offscreen-тестом.

## Плагин ndd-edi
- Адаптация NppEdiAnalyzer → Notepad--, C++/Qt (нативный, не C#).
- Оригинал: `github.com/innox80/NppEdiAnalyzer`.
- Файлы: `ndd-edi/{ediexport,instanceobj,edianalyzer,panel}.{h,cpp}` + `CMakeLists.txt`.
- Автор **brooklyn**; меню: Format/Un-Format EDIFACT + Structure View (подменю `m_menuType=1`).
- SQLite-база `NppEdiAnalyzer.db` рядом с DLL; драйвер **QSQLITE** (`Qt6::Sql`), без внешней `System.Data.SQLite.dll`.
- База **в репозитории**: `src/plugin/ndd-edi/NppEdiAnalyzer.db` (с коммита 8ec549a, есть в теге v2.0.0); POST_BUILD-копия к плагину + install-правила.
- Панель: таблица Value/Element/Component; двойной клик — `SCN_DOUBLECLICK`.

## Плагин ndd-compareplus
- Адаптация comparePlus для Notepad++.
- Оригинал: `github.com/pnedev/comparePlus`.

## Сохранение с правами root (Linux, 30.12.2026)
- Файл без прав на запись → диалог «Сохранить с правами администратора» → содержимое
  во временный файл → `pkexec <helper> tmp target` (аналог Windows `runAsAdmin`).
- Хелпер `src/linux/ndd-root-save` (перезапись через `cat` — сохраняет inode/права/
  владельца; новый файл — `install -m 0644`). При install → `libexec/notepad--/`;
  POST_BUILD копия рядом с exe для локального запуска (chmod через `cmake -E env`,
  т.к. `cmake -E chmod` отсутствует в CMake Gentoo).
- Polkit-политика `src/linux/com.notepadndd.ndd.policy` (текст диалога аутентификации,
  scoped через `org.freedesktop.policykit.exec.path`) → `share/polkit-1/actions`.
- Код: `CCNotePad::saveFileWithRootPrivileges` (ccnotepad.cpp; `#ifndef Q_OS_WIN`),
  перехваты в `saveFile`: пре-чек `WriteUser` и ошибка открытия цели.
- pkexec exit 126/127 = пользователь отменил ввод пароля.

## Git
- Коммиты — **на русском**.
- `AGENTS.md`/`rules.md`/`memory.md` — общие для Windows/Linux, отслеживаются git'ом;
  каталог `.mimocode/` в `.gitignore` (не коммитится).
- Remote: `origin` → `github.com/Brooklyn2001/notepad--`.
- Рабочие копии: `C:\LLM\ndd` (Windows) и `/home/brooklyn/src/ndd` (Linux, Gentoo),
  ветка `master`. Перед работой — `git fetch`/`git status`.