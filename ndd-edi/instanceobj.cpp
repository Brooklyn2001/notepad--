#include "instanceobj.h"
#include "panel.h"
#include "edianalyzer.h"

#include <QWidget>
#include <QMenu>
#include <QFileInfo>
#include <QDir>
#include <QMainWindow>
#include <QDockWidget>
#include <QMessageBox>
#include <QApplication>
#include <QByteArray>
#include <functional>

#include <qsciscintilla.h>
#include <qsciscintillabase.h>

// Редактор-хелпер, передаваемый из главного приложения через NDD_PROC_MAIN.
extern std::function<QsciScintilla*(QWidget*)> s_getCurEdit;

InstanceObj::InstanceObj(QWidget *pNotepad, QWidget *menuParent, const QString &pluginFilePath)
    : QObject(menuParent), m_pNotepad(pNotepad)
{
    m_rootMenu = qobject_cast<QMenu*>(menuParent);

    // Справочник EDI — рядом с DLL плагина (как в оригинале рядом с NppEdiAnalyzer.db).
    m_dbPath = QFileInfo(pluginFilePath).absolutePath() + QDir::separator() + QStringLiteral("NppEdiAnalyzer.db");

    // Редакторы создаются и переключаются главным окном без уведомления плагина,
    // поэтому ловим смену фокуса: любой редактор, получивший фокус (в т.ч. от
    // первого щелчка перед двойным кликом), подключается к обработчику.
    connect(qApp, &QApplication::focusChanged, this, &InstanceObj::onFocusChanged);
    trackEditor(curEdit()); // редактор, активный на момент загрузки плагина
}

InstanceObj::~InstanceObj()
{
}

QsciScintilla* InstanceObj::curEdit() const
{
    if (!m_pNotepad || !s_getCurEdit)
        return nullptr;
    return s_getCurEdit(m_pNotepad);
}

using Sci = QsciScintillaBase;

static long sci(QsciScintilla *edit, unsigned int msg, unsigned long wParam = 0, long lParam = 0)
{
    return edit->SendScintilla(msg, wParam, lParam);
}

// Перевод строки по EOL-режиму документа (а не всегда "\r\n").
static QByteArray eolBytes(QsciScintilla *edit)
{
    switch (edit->eolMode())
    {
    case QsciScintilla::EolUnix: return QByteArrayLiteral("\n");
    case QsciScintilla::EolMac:  return QByteArrayLiteral("\r");
    default:                     return QByteArrayLiteral("\r\n");
    }
}

// Позиция следующего терминатора сегмента EDIFACT "'" начиная с pos, либо -1.
// Апостроф, перед которым нечётное число '?', экранирован (release character)
// и терминатором не является: "?'" — символ, "??'" — терминатор.
// Работаем с байтами буфера Scintilla: "'", "?", CR, LF — ASCII, поэтому
// поиск корректен и для UTF-8, и для однобайтовых кодировок.
static long findTerminator(QsciScintilla *edit, long pos)
{
    const long len = sci(edit, Sci::SCI_GETLENGTH);
    while (pos < len)
    {
        sci(edit, Sci::SCI_SETSEARCHFLAGS, 0);
        sci(edit, Sci::SCI_SETTARGETSTART, pos);
        sci(edit, Sci::SCI_SETTARGETEND, len);
        const long found = edit->SendScintilla(Sci::SCI_SEARCHINTARGET, uintptr_t(1), "'");
        if (found < 0)
            return -1;

        int releaseChars = 0;
        for (long i = found - 1; i >= 0 && sci(edit, Sci::SCI_GETCHARAT, i) == '?'; --i)
            ++releaseChars;
        if (releaseChars % 2 == 0)
            return found;
        pos = found + 1;
    }
    return -1;
}

// Длина перевода строки в позиции pos (2 для CRLF, 1 для LF/CR, 0 если его нет).
static int eolLengthAt(QsciScintilla *edit, long pos)
{
    const long len = sci(edit, Sci::SCI_GETLENGTH);
    if (pos >= len)
        return 0;
    const int ch = sci(edit, Sci::SCI_GETCHARAT, pos);
    if (ch == '\n')
        return 1;
    if (ch == '\r')
        return (pos + 1 < len && sci(edit, Sci::SCI_GETCHARAT, pos + 1) == '\n') ? 2 : 1;
    return 0;
}

// Раньше здесь был цикл findFirst(..., wrap=true) + replace("'" -> "'\r\n"):
// вставленный текст снова содержал "'", поиск уходил на начало документа и
// цикл не заканчивался никогда. Теперь один проход вперёд по документу:
// позиция только растёт, после каждой вставки шагаем за неё.
void InstanceObj::formatEdifact()
{
    QsciScintilla *edit = curEdit();
    if (!edit)
        return;

    const QByteArray eol = eolBytes(edit);
    edit->beginUndoAction();
    long pos = 0;
    while ((pos = findTerminator(edit, pos)) >= 0)
    {
        long next = pos + 1;
        // Уже есть перевод строки (повторное форматирование) или конец документа — не трогаем.
        if (eolLengthAt(edit, next) == 0 && next < sci(edit, Sci::SCI_GETLENGTH))
        {
            edit->SendScintilla(Sci::SCI_INSERTTEXT, uintptr_t(next), eol.constData());
            next += eol.size();
        }
        pos = next;
    }
    edit->endUndoAction();
}

void InstanceObj::unFormatEdifact()
{
    QsciScintilla *edit = curEdit();
    if (!edit)
        return;

    edit->beginUndoAction();
    long pos = 0;
    while ((pos = findTerminator(edit, pos)) >= 0)
    {
        const long next = pos + 1;
        const int eolLen = eolLengthAt(edit, next);
        if (eolLen > 0)
            sci(edit, Sci::SCI_DELETERANGE, next, eolLen);
        pos = next;
    }
    edit->endUndoAction();
}

// Если базы нет — показываем хотя бы найденные сегмент и элементы без описаний.
static EdiSegment segmentPlaceholder(const QString &segStr)
{
    EdiSegment seg;
    seg.tag = segStr.left(3);
    QStringList parts = segStr.split(QLatin1Char('+'));
    for (int i = 1; i < parts.size(); ++i)
    {
        EdiElement el;
        el.value = parts.at(i);
        seg.elements.append(el);
    }
    return seg;
}

void InstanceObj::analyzeLine(int line)
{
    analyzeLine(curEdit(), line);
}

void InstanceObj::analyzeLine(QsciScintilla *edit, int line)
{
    if (!edit)
        return;

    QString mySegment = edit->text(line);
    if (mySegment.isEmpty())
        return;

    // Убрать терминатор строки.
    mySegment.replace(QLatin1Char('\r'), QString());
    mySegment.replace(QLatin1Char('\n'), QString());
    // Убрать EDIFACT-терминатор сегмента "'" в конце.
    if (mySegment.endsWith(QLatin1Char('\'')))
        mySegment.chop(1);
    if (mySegment.isEmpty())
        return;

    if (!m_analyzer.isOpen())
        m_analyzer.open(m_dbPath);

    EdiSegment seg = m_analyzer.isOpen() ? m_analyzer.analyzeSegment(mySegment)
                                         : segmentPlaceholder(mySegment);

    if (m_panel)
        m_panel->showSegment(seg);
}

void InstanceObj::trackEditor(QsciScintilla *edit)
{
    if (!edit)
        return;
    // Низкоуровневый сигнал Scintilla: срабатывает на двойной клик.
    // UniqueConnection работает только со слотом-методом (с лямбдой Qt его
    // игнорирует), поэтому повторные вызовы не создают дублей подключения.
    connect(edit, &QsciScintillaBase::SCN_DOUBLECLICK,
            this, &InstanceObj::onEditorDoubleClick, Qt::UniqueConnection);
}

void InstanceObj::onFocusChanged(QWidget * /*old*/, QWidget *now)
{
    // Фокус может оказаться на дочернем виджете редактора — поднимаемся к нему.
    // inherits() сравнивает имена классов, поэтому не зависит от того, в каком
    // модуле (exe или DLL плагина) лежит метаобъект QScintilla.
    for (QWidget *w = now; w; w = w->parentWidget())
    {
        if (w->inherits("QsciScintilla"))
        {
            trackEditor(static_cast<QsciScintilla*>(w));
            return;
        }
    }
}

void InstanceObj::onEditorDoubleClick(int /*position*/, int line, int /*modifiers*/)
{
    // Анализируем, только когда открыта панель Structure View: иначе двойной
    // клик (обычное выделение слова) в любом файле дёргал бы базу впустую.
    if (!m_dock || !m_dock->isVisible())
        return;
    analyzeLine(static_cast<QsciScintilla*>(sender()), line);
}

void InstanceObj::showStructureView()
{
    if (!m_dock)
    {
        m_dock = new QDockWidget(tr("EDI Structure View"), m_pNotepad);
        m_dock->setObjectName("nddEdiDock");
        m_dock->setAllowedAreas(Qt::AllDockWidgetAreas);
        m_panel = new EdiPanel(m_dock);
        m_dock->setWidget(m_panel);

        // Докируем в главное окно (CCNotePad наследует QMainWindow), либо плавающее окно.
        if (QMainWindow *main = qobject_cast<QMainWindow*>(m_pNotepad))
            main->addDockWidget(Qt::RightDockWidgetArea, m_dock);
        else
            m_dock->setFloating(true);

        m_dock->show();
    }
    else
    {
        m_dock->show();
        m_dock->raise();
    }
}
