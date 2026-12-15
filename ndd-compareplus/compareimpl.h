#ifndef COMPAREIMPL_H
#define COMPAREIMPL_H

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QList>

#include <qsciscintilla.h>
#include "comparewindow.h"

class QMenu;
class QWidget;
class QsciScintilla;

class CompareImpl : public QObject
{
	Q_OBJECT
public:
	CompareImpl(QWidget* pNotepad, QMenu* pMenu);
	~CompareImpl() override = default;

public slots:
	void compareWithOpenDoc();   // сравнить с другой открытой вкладкой (подсветка в обеих)
	void compareWithFile();      // сравнить с файлом на диске
	void compareWithLast();      // повторить сравнение с прежним эталоном
	void nextDiff();
	void prevDiff();
	void clearMarkers();

	void setIgnoreCase(bool on)       { m_ignoreCase = on; }
	void setIgnoreEdgeSpace(bool on)  { m_ignoreEdgeSpace = on; }
	void setIgnoreAllSpace(bool on)   { m_ignoreAllSpace = on; }
	void setSideBySide(bool on)       { m_sideBySide = on; }

private:
	QsciScintilla* curEdit() const;
	// Остальные текстовые вкладки главного окна и их заголовки (для выбора эталона).
	QList<QsciScintilla*> otherEditors(QStringList& titles) const;

	// Общее ядро: сравнивает текст текущего редактора с refText, размечает ed (и refEd, если он задан).
	bool runCompare(QsciScintilla* ed, QsciScintilla* refEd, const QString& refText, const QString& refName);
	bool compareToFile(const QString& refPath);

	// Выравнивание двух списков строк с текущими опциями игнорирования (для окна «две панели»).
	bool computeAlignment(const QStringList& a, const QStringList& b, Alignment& out) const;
	// Запись отредактированных строк панели обратно в документ NDD (одно действие отмены).
	bool applyLines(bool left, const QStringList& lines);

	QString docTitle(QsciScintilla* ed) const;
	void navigate(bool forward);
	void showMessage(const QString& msg);

	QWidget* m_pNotepad;
	QMenu*   m_rootMenu;

	QString m_lastRefFile;                 // эталон — файл (если не пуст)
	QPointer<QsciScintilla> m_lastRefEdit; // эталон — открытая вкладка
	QString m_lastRefName;
	// Редакторы, в которых остались маркеры после последнего сравнения (для очистки).
	QPointer<QsciScintilla> m_markedCur;
	QPointer<QsciScintilla> m_markedRef;

	QPointer<CompareWindow> m_cmpWin;      // открытое окно «две панели»
	// Документы, показанные в панелях окна (правая — только если эталон — вкладка, а не файл).
	QPointer<QsciScintilla> m_winLeft;
	QPointer<QsciScintilla> m_winRight;

	bool m_sideBySide = true;              // режим по умолчанию: две панели рядом
	bool m_ignoreCase = false;
	bool m_ignoreEdgeSpace = false;
	bool m_ignoreAllSpace = false;
};

#endif // COMPAREIMPL_H
