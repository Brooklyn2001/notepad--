# AGENTS.md — Руководство для агентов по работе с проектом Notepad-- (ndd)

Место этого файла: корень репозитория. Он обязателен к прочтению агентом до начала
любой работы. Правила и архитектурные факты дублируются в `rules.md` (жёсткие
запреты/обязанности) и `memory.md` (памятка фактов) — при расхождении приоритет у
`AGENTS.md` как главного файла конвенций.

**Файлы `AGENTS.md`, `rules.md`, `memory.md` — единые для всех рабочих копий
(Windows и Linux) и отслеживаются git'ом.** Они написаны платформо-нейтрально:
команд сборки и путей приведены варианты для обеих сред. Правки в них коммить
вместе с кодом (сообщения коммитов — на русском).

## Оптимизация контекста и правила работы агента (Kimi Code)

Эти правила обязательны для экономии токенов и ускорения работы на большом C++/Qt6 коде:

1. **Исключения из поиска и чтения:**
   - **Никогда** не сканируйте, не грепайте и не читайте каталоги `build/`, `build-qt6/`,
     `.vs/`, `out/`, `.git/` и `.mimocode/`.
   - **Не лезьте в вендорные библиотеки** (`src/qscint/`, `src/uchardet/`), если задача
     напрямую не касается их исправления.
2. **Работа с большими файлами и LSP (`clangd-mcp`):**
   - Используйте инструменты **`clangd-mcp`** (`definition`, `references`, `hover`,
     `diagnostics`) для поиска объявлений, ссылок и проверки типов вместо текстового
     поиска и чтения заголовков целиком.
   - Крупные монолиты (`src/cceditor/ccnotepad.cpp` ~10K строк, `src/scintillaeditview.cpp`
     ~124 KB) **запрещено читать целиком** — читайте их только целевыми диапазонами строк
     (`offset`/`limit`) вокруг найденного символа.
3. **Фильтрация вывода сборки и тестов (критично для квоты токенов):**
   - Никогда не выводите полный лог компиляции MSVC/Ninja в контекст — всегда обрезайте
     его до первых ошибок:
     - **Windows (PowerShell):**
       `cmake --build --preset windows-x64 2>&1 | Select-String -Pattern "error|fatal" -Context 1,2 | Select-Object -First 40`
     - **Linux (Bash):**
       `cmake --build --preset linux-x64-qt6 2>&1 | grep -E "error:|fatal error:" -A 2 | head -n 40`
   - Тесты запускайте только с флагом `--output-on-failure`:
     `ctest --test-dir build-qt6 --output-on-failure`
4. **Краткость ответов и минимум подтверждений:**
   - Отвечайте пользователю на русском языке, кратко и по делу, без воды и повторения
     исходников. Выполняйте очевидные локальные правки без лишних переспросов.

## Что это за проект

Notepad-- (ndd) — лёгкий кроссплатформенный текстовый редактор на **C++ / Qt Widgets**
(Windows / macOS / Linux, включая UOS, Kylin, openKylin). Наследие китайского
upstream `cxasm/notepad--`.

Репозиторий — **новый форк**, активный рабочий проект. Он получил: русскую
локализацию (локализация UI + QScintilla), CMake-систему сборки и плагины.

## Рабочие копии репозитория

- `C:\LLM\ndd` (Windows) и `/home/brooklyn/src/ndd` (Linux, Gentoo) — **активные**
  рабочие копии одного репозитория (ветка `master`, remote `origin` →
  `https://github.com/Brooklyn2001/notepad--`). Перед началом работы делай
  `git fetch`/`git status`, чтобы не оперировать устаревшим состоянием.
- `C:\src\notepad--` — старый проект (ветка `main`), домашняя площадка оригинальной
  русской локализации. Используется как источник при миграции, но сам не правится.

## Сборка (CMake, Qt6)

Единая точка выбора Qt — `cmake/QtVersionSetup.cmake`. **Проект собирается только под
Qt6** (решение пользователя от 23.12.2026); Qt5-ветка и `QT_VERSION`-guard'ы удалены
из кода приложения/плагинов. Зависимость `Qt6::Core5Compat` удалена: `QTextCodec`
заменён на `QStringDecoder`/`QStringEncoder`, для произвольных кодировок нужен Qt6 с ICU.

Пресеты (`CMakePresets.json`): `windows-x64`, `windows-x64-qt6`, `linux-x64`,
`linux-x64-qt6` — все под Qt6. Пресеты `*-qt6` пишут в каталог `build-qt6`,
без суффикса — в `build`.

```powershell
# Windows x64 (MSVC 2022 + Qt6); пресет задаёт CMAKE_PREFIX_PATH
cmake --preset windows-x64
cmake --build --preset windows-x64
# или напрямую:
cmake --build build --config Release --target NotePad--
```

```bash
# Linux x64 (Qt6 + Ninja) — проверено реальной сборкой
cmake --preset linux-x64-qt6
cmake --build --preset linux-x64-qt6
```

- QScintilla собирается **из исходников** (`add_subdirectory(src/qscint)`), таргет `qscint`
  → `qmyedit_qt6.lib` (Windows) / `libqmyedit_qt6.a` (Linux; PIC включён — она линкуется
  в плагины-.so/DLL).
- Вендоренная QScintilla: **2.14.1 целиком** (ядро Scintilla 5.2.2), декабрь 2026 —
  миграция с форкового дерева 2.13.1: перенесены все форковые расширения
  (`LangType`, `lexerTag`, `setCurThemes`, user-keywords, комментарии, universal-стили,
  `SCI_SET_UTF8_TEXT`, FindState/FindNextType, `CCPAD_`/IsInPasteStatus, `QT_NO_ACCESSIBILITY`,
  пользовательские хоткеи `USER_SHUT_CUT_DEF` и др.). Особенности порта:
  `REGEX_EXTERN` **не определяется** — форковый boost-regex dormant (как и раньше,
  активен BuiltinRegex); нотификации переименованы `SCN_MACRORECORD→SCN_MACRORECORD_ID`,
  `SCN_ZOOM→SCN_ZOOM_CODE` (значения те же, 2009/2018); в `Catalogue` добавлены
  `lmTxt/lmLog/lmGCode`, `lmAVS` отключён. Инвентаризация форка и скрипт переноса ядра:
  `.mimocode/port/` (fork_inventory.txt, apply_core_hunks.py, PORT_STATE.md).
- Плагины собираются в `build/bin/plugin/` (Windows, DLL) / `build-qt6/bin/plugin/`
  (Linux, .so): `ndd-jstool`, `ndd-xmltool`, `ndd-compareplus`, `ndd-edi`.
  `helloworld` — пример, по умолчанию **не собирается** (закомментирован в CMakeLists).
- Главный исполняемый файл: `build/Release/NotePad--.exe` (Windows) /
  `build-qt6/NotePad--` (Linux).
- Приложение ищет плагины в `<appDir>/plugin`. При локальном запуске из каталога
  сборки нужен симлинк `build-qt6/plugin → bin/plugin` (Linux; на Windows при
  локальном запуске копируй/симлинкуй `bin/plugin` рядом с exe).
- Модули Qt6: Core Gui Widgets Concurrent Network PrintSupport Xml Sql LinguistTools
  (+ Test для тестов). Core5Compat и XmlPatterns больше не используются.
- Тесты кодировок: `ctest --test-dir build-qt6 --output-on-failure` (таргет
  `test_cyrillic_encoding`, опция `BUILD_TESTING`).
- Генератор VS **не отслеживает файлы, перечисленные внутри `.qrc`**: если
  правили только содержимое QSS/PNG/TS, сами ресурсы не пересоберутся — делайте
  `touch src/RealCompare.qrc` перед сборкой (или правьте `.qrc` вместе с ними).

### Важная закладка при сборке CMake

Для статической сборки QScintilla в `src/qscint/src/Qsci/qsciglobal.h`
макрос `QSCINTILLA_DLL` должен быть **закомментирован** (строка `//#define QSCINTILLA_DLL`)
и дополнительно принудительно снимается блоком `#ifdef QSCINTILLA_DLL / #undef`.
Если его определить, сборка падает с `error C2491: definition of dllimport static data
member not allowed`. Не включайте его обратно и не удаляйте страховочный `#undef`.

### lrelease

- Windows: `lrelease` не в PATH. Используйте `lrelease.exe` из `bin`-каталога
  установки Qt6 (путь задаётся через `CMAKE_PREFIX_PATH` в пресете).
- Linux: находится автоматически через таргет `Qt6::lrelease` (пакет qttools).
- Корневой CMakeLists сам генерирует `.qm` из `src/*.ts` при сборке.

### Сборка/установка в Gentoo (Linux)

- Оверлей `brooklyn`: `app-editors/ndd`, ebuild `ndd-2.1.0.ebuild` (git-r3,
  `EGIT_COMMIT="v2.1.0"`). Установка: `emerge --oneshot --verbose app-editors/ndd`.
- Ebuild ставит бинарник в `/usr/bin`, плагины в `/usr/bin/plugin`, справочник
  `NppEdiAnalyzer.db` — рядом с плагином ndd-edi (копия из `files/` оверлея
  имеет приоритет над копией из репозитория).

## Структура исходников (`src/`)

- `cceditor/` — главный класс `CCNotePad` (главное окно), `filemanager` (файловый менеджер).
- `main.cpp` — точка входа: single-instance (QSharedMemory), HiDPI, восстановление сессии.
- `qscint/` — вендоренный QScintilla 2.14.1 (ядро Scintilla 5.2.2) + boost regex
  (собирается из исходников).
- `uchardet/` — вендоренный uchardet v0.0.8 (Mozilla universalchardet), статическая библиотека;
  автоопределение кодировок через `Encode::detectByUchardet()` (приоритет над GBK).
- `plugin/` — примеры плагинов (`helloworld`, `test`).
- `Resources/`, `themes/`, `qss/` — иконки, темы оформления.
  `src/themes/<имя>/` — шаблоны цветовых схем (*.ini); приложение читает их из
  `<appDir>/themes` (CMake копирует POST_BUILD и при install). Пользовательские
  копии — каталог `notepad/userstyle/<имя>/` (относительный путь, рядом с рабочим
  каталогом приложения; создаются диалогом стилей из
  шаблонов; без `<appDir>/themes` не создавать — иначе в конфиг пишутся
  дефолтные цвета, см. защиту в `QtLangSet::createOneLangStyleFromThemes`).
- `plugin/ndd-jstool/`, `plugin/ndd-xmltool/`, `plugin/ndd-compareplus/`, `plugin/ndd-edi/` —
  перенесённые плагины (DLL/.so).

Крупные монолиты: `cceditor/ccnotepad.cpp` (~10K строк), `scintillaeditview.cpp` (~124 KB).

## Русская локализация

- `src/realcompare_ru.ts` → `src/realcompare_ru.qm` — перевод UI. Ресурс `:/realcompare_ru.qm`.
- `src/qscint/src/qscintilla_ru.ts` → `qscintilla_ru.qm` — перевод QScintilla.
  Ресурс `:/qscintilla_ru.qm`.
- Переключение языка: `CCNotePad::slot_changeRussian()`. Ключ `LANGS_KEY`:
  0=авто, 1=Chinese, 2=English, 3=Russian.
- QScintilla-перевод загружается **отдельным** `QTranslator` (`m_qscintTranslator`), а не
  тем же `m_translator`, что UI. Подробности — в `memory.md`.

## Особенности работы с текстом и кодировками

- Пользователь часто редактирует файлы на русском языке (включая кириллические файлы стандарта EDIFACT).
- **Важно:** Редактор и плагины не должны ошибочно определять кириллический или другой не-английский текст как китайский (проблемы автоопределения кодировок). 

## Плагин ndd-edi (EDI-анализатор)

`ndd-edi/` — адаптация плагина **NppEdiAnalyzer** (для Notepad++) под Notepad--.
Оригинальный проект: `github.com/innox80/NppEdiAnalyzer`.
Написан на **нативном C++/Qt** (не C#/.NET — NDD загружает только C++/Qt DLL через
`pluginGl.h`). Анализирует EDI-стандарты **EDIFACT / X12**.

- Файлы: `ediexport.cpp`, `instanceobj.{h,cpp}`, `edianalyzer.{h,cpp}`, `panel.{h,cpp}`, `CMakeLists.txt`.
- Метаданные плагина (в `ediexport.cpp` `NDD_PROC_IDENTIFY`): автор **brooklyn**,
  описание — «Plugin for Notepad-- to analyze EDI standard formats (Edifact/X12) by brooklyn».
- Меню (подменю, `m_menuType=1`): **Format EDIFACT**, **Un-Format EDIFACT**, **Structure View**.
- Справочник EDI — SQLite-база `NppEdiAnalyzer.db`, ищется **рядом с DLL плагина**
  (путь формируется из имени DLL). База **хранится в репозитории**:
  `src/plugin/ndd-edi/NppEdiAnalyzer.db`; при сборке копируется в каталог вывода
  плагина (POST_BUILD), при установке попадает в `plugin/` (Windows) /
  `bin/plugin/` (Linux). Без базы плагин не падает, но справочник недоступен.
- SQLite через встроенный Qt-драйвер **`QSQLITE`** (`Qt6::Sql`) — внешняя
  `System.Data.SQLite.dll` **не нужна** и для Linux в том числе (драйвер входит в
  qtbase). Это и есть кроссплатформенный путь.
- Двойной клик по строке сегмента анализирует её (сигнал `QsciScintillaBase::SCN_DOUBLECLICK`).
- Структура панели Structure View: дерево структуры **всего документа** (конверты
  EDIFACT UNB/UNG/UNH и X12 ISA/GS/ST; клик — переход к сегменту, двойной клик —
  разбор в таблице) + таблица **Value / Element / Component** + чекбокс
  «Show empty values» + кнопка «Refresh». Дерево перестраивается при открытии
  панели, по «Refresh» и при смене редактора; парсер — `parseEdiSegments()`
  в `instanceobj.cpp` (учитывает экранирование `?'`, работает и с неформатированным
  документом). Дерево — расширение относительно оригинала: в NppEdiAnalyzer
  Structure View показывает только один сегмент (TreeView в оригинале закомментирован).
- Описаний сегментов в `NppEdiAnalyzer.db` нет (только элементы/компоненты) — короткие
  описания служебных сегментов заданы в `panel.cpp` (`segmentTitle`).

## Плагин ndd-compareplus

- Является адаптацией плагина **comparePlus** для Notepad++.
- Оригинальный проект: `github.com/pnedev/comparePlus`.

### Ключевой ABI плагина NDD

Экспортный заголовок `src/plugin.h` / `src/include/pluginGl.h`:

```cpp
NDD_PROC_MAIN(QWidget*, const QString&,
              std::function<QsciScintilla*(QWidget*)> getCurEdit,
              std::function<bool(QWidget*, int, void*)> pluginCallBack,
              NDD_PROC_DATA* procData)
```

`NDD_PROC_DATA.m_menuType`: `0` = один пункт (`m_pAction`), `1` = подменю (`m_rootMenu`).
Приложение сканирует каталог `<appDir>/plugin` на DLL.

### Индексы колонок справочника EDI (0-based)

- `VW_Segment_Elements`: `[1]=Element_TAG`, `[6]=Description`, `[9]=RefTable`.
- `VW_Elements_Components`: `[1]=Component_TAG`, `[6]=Description`, `[7]=Min`,
  `[8]=Max`, `[9]=DataType`, `[10]=RefTable`.
- Компоненты сегмента: `element_tag=<elTag> AND component_name LIKE '<segTag>%'
  ORDER BY Component_Position`.

## Соглашения по работе с кодом

- Правки вносите точечно (патчем), **не перезаписывая** целые файлы из старого
  репозитория вслепую: `ccnotepad.cpp` в новом и старом проекте расходятся
  (новый новее и длиннее).
- **Сохраняйте форматирование файлов**: большинство исходников `src/` — CRLF + табы
  (часть с UTF-8 BOM). Не меняйте переносы строк/отступы при правках. Файлы
  `AGENTS.md`/`rules.md`/`memory.md` — LF.
- **Только Qt6**: используйте нативный Qt6 API (`QStringDecoder`/`QStringEncoder`
  вместо `QTextCodec`, `std::as_const` вместо `qAsConst`, range-for вместо `foreach`,
  `QRegularExpression` вместо `QRegExp`). Qt5-ветка удалена; новые `QT_VERSION`-guard'ы
  в коде приложения/плагинов не добавляйте (в вендорной qscint остаточные guard'ы допустимы).
- После изменений в переводах — регенерируйте `.qm` (lrelease) и при необходимости
  регистрируйте в `src/RealCompare.qrc`.
- Соединения сигнал/слот в `.ui`: слоты главного окна должны быть объявлены в
  секции `<slots>` файла `ccnotepad.ui` — иначе Qt6 uic генерирует PMF-соединение
  через `QMainWindow`, которое не компилируется. Имя класса `.ui` — `CCNotePad`
  (от него зависят `Ui::CCNotePad` в коде и контекст переводов `.ts`).
- Если при правке кода встречаются китайские комментарии — переводи их на русский
  (в рамках редактируемого фрагмента).
- **После любых изменений кода/функций обновляй `changelog.txt`** — запись в раздел
  текущего выпуска или «дополнение <дата>» (формат: Функции/Исправления/Улучшения,
  на русском). Если существующая запись описывает устаревшее промежуточное
  состояние — актуализируй её. Коммить changelog вместе с кодом, не дожидаясь
  отдельной просьбы.

## Git / контроль версий

- **Сообщения коммитов пишите на русском** (инструкция пользователя).
- Файлы правил `AGENTS.md`, `rules.md`, `memory.md` — **отслеживаются git'ом и едины
  для Windows/Linux**: коммитьте изменения в них вместе с кодом. Каталог
  `.mimocode/` — локальный, не коммитится.
- Активный upstream-remote текущего репозитория: `origin` → `https://github.com/Brooklyn2001/notepad--`.

## Project-Specific Build Rules

- Build only the modified target during iteration:
  - Linux: `cmake --build build-qt6 --target <target_name> -j$(nproc)`
  - Windows: `cmake --build build --config Release --target <target_name>`
- Run full project build and `ctest --output-on-failure` only after individual target
  compilation succeeds.
