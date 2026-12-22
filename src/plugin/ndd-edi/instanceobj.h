#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include "edianalyzer.h"

class QWidget;
class QsciScintilla;
class QDockWidget;
class QMenu;
class EdiPanel;

// Главный объект плагина ndd-edi: держит редактор, анализатор и панель,
// реализует пункты меню (Format/Un-Format/Structure View) и анализ по клику.
class InstanceObj : public QObject
{
    Q_OBJECT
public:
    InstanceObj(QWidget *pNotepad, QWidget *menuParent, const QString &pluginFilePath);
    ~InstanceObj();

    QMenu *m_rootMenu = nullptr; // корень подменю плагина (из NDD_PROC_DATA), заполняется экспортным файлом

    // Пункты меню
    void formatEdifact();
    void unFormatEdifact();
    void showStructureView();

    // Анализ строки (0-based line) в текущем редакторе.
    void analyzeLine(int line);

private slots:
    // Двойной клик в любом отслеживаемом редакторе (sender() — сам редактор).
    void onEditorDoubleClick(int position, int line, int modifiers);
    // Смена фокуса в приложении: подключаемся к редактору, получившему фокус.
    void onFocusChanged(QWidget *old, QWidget *now);

private:
    QsciScintilla* curEdit() const;
    // Анализ строки в указанном редакторе.
    void analyzeLine(QsciScintilla *edit, int line);
    // Подключает обработчик двойного клика к редактору (повторный вызов безопасен:
    // слот — метод класса, поэтому Qt::UniqueConnection работает).
    void trackEditor(QsciScintilla *edit);

    QString m_dbPath;                 // путь к NppEdiAnalyzer.db (в каталоге плагина)
    QWidget *m_pNotepad = nullptr;    // главное окно CCNotePad
    QPointer<QDockWidget> m_dock;     // докируемая панель Structure View
    EdiPanel *m_panel = nullptr;      // содержимое панели
    EdiAnalyzer m_analyzer;           // парсер + SQLite-доступ
};
