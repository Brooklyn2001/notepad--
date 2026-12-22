# AGENTS.md — Руководство для агентов по работе с проектом Notepad-- (ndd)

Место этого файла: корень репозитория. Он обязателен к прочтению агентом до начала
любой работы. Правила и архитектурные факты могут дублироваться в `rules.md` (жёсткие
запреты/обязанности) и `memory.md` (памятка фактов) — при расхождении приоритет у
`AGENTS.md` как главного файла конвенций.

## Что это за проект

Notepad-- (ndd) — лёгкий кроссплатформенный текстовый редактор на **C++ / Qt Widgets**
(Windows / macOS / Linux, включая UOS, Kylin, openKylin). Наследие китайского
upstream `cxasm/notepad--`.

Текущий репозиторий (`C:\LLM\notepad--`) — **новый форк** и является активным рабочим
проектом. Он получил: русскую локализацию (локализация UI + QScintilla), CMake-систему
сборки и плагины.

## Важные факты о двух репозиториях

- `C:\LLM\notepad--` — **активный** проект (ветка `master`). Сюда переносится всё новое.
- `C:\src\notepad--` — старый проект (ветка `main`), домашняя площадка оригинальной
  русской локализации. Используется как источник при миграции, но сам не правится.

## Сборка (CMake, Qt5)

CMake-система перенесена из старого репозитория и собирается **под Qt5** (правок кода
под Qt6 пока нет — переход на Qt6 отложен до обновления QScintilla на версию с
поддержкой Qt6).

```powershell
# Windows x64 (MSVC 2022 + Qt 5.15.14); пресет задаёт CMAKE_PREFIX_PATH
cmake --preset windows-x64
cmake --build --preset windows-x64
# или напрямую:
cmake --build build --config Release --target NotePad--
```

- QScintilla собирается **из исходников** (`add_subdirectory(src/qscint)`), таргет `qscint`
  → `qmyedit_qt5.lib` (статическая библиотека).
- Плагины собираются как DLL в `build/bin/plugin/`:
  `helloworld`, `ndd-jstool`, `ndd-xmltool`, `ndd-compareplus`, `ndd-edi`.
- Главный исполняемый файл: `build/Release/NotePad--.exe`.

Проверено реальной сборкой: `NotePad--.exe` + `qmyedit_qt5.lib` + все плагины DLL — собираются без ошибок.

### Важная закладка при сборке CMake

Для статической сборки QScintilla в `src/qscint/src/Qsci/qsciglobal.h`
макрос `QSCINTILLA_DLL` должен быть **закомментирован** (строка `//#define QSCINTILLA_DLL`).
Если его определить, сборка падает с `error C2491: definition of dllimport static data
member not allowed`. Не включайте его обратно без причины.

### lrelease

`lrelease` не в PATH. Доступен, например:
`C:\dev\QT\Qt5.15.14-Windows-x86_64-VS2022-17.10.3\bin\lrelease.exe`.

## Структура исходников (`src/`)

- `cceditor/` — главный класс `CCNotePad` (главное окно), `filemanager` (файловый менеджер).
- `main.cpp` — точка входа: single-instance (QSharedMemory), HiDPI, восстановление сессии.
- `qscint/` — вендоренный QScintilla 2.13.1 + Scintilla + boost regex (собирается из исходников).
- `plugin/` — примеры плагинов (`helloworld`, `test`).
- `Resources/`, `themes/`, `qss/` — иконки, темы оформления.
- Корень `ndd-jstool/`, `ndd-xmltool/`, `ndd-compareplus/`, `ndd-edi/` — перенесённые плагины (DLL).

Крупные монолиты: `cceditor/ccnotepad.cpp` (~8.5K строк), `scintillaeditview.cpp` (~124 KB).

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
  (путь формируется из имени DLL). Пример базы: `C:\Program Files\Notepad++\plugins\NppEdiAnalyzer\NppEdiAnalyzer.db`.
- SQLite через встроенный Qt-драйвер **`QSQLITE`** (`Qt5::Sql`) — внешняя
  `System.Data.SQLite.dll` **не нужна** и для Linux в том числе (обычно пакет
  `libqt5sql5-sqlite`). Это и есть кроссплатформенный путь.
- Двойной клик по строке сегмента анализирует её (сигнал `QsciScintillaBase::SCN_DOUBLECLICK`).
- Структура панели Structure View: таблица **Value / Element / Component** + чекбокс
  «Show empty values».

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
- После изменений в переводах — регенерируйте `.qm` (lrelease) и при необходимости
  регистрируйте в `src/RealCompare.qrc`.

## Git / контроль версий

- **Сообщения коммитов пишите на русском** (инструкция пользователя).
- Файлы правил `AGENTS.md`, `rules.md`, `memory.md` и каталог `.mimocode/` — **локальные
  для агента** и добавлены в `.gitignore` (не коммитятся в общий репозиторий). Это
  сделано осознанно: `memory.md` содержит персональные заметки.
- Активный upstream-remote текущего репозитория: `origin` → `https://github.com/Brooklyn2001/notepad--`.