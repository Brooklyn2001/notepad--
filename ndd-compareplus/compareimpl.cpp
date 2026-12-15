#include "compareimpl.h"
#include <algorithm>
#include <functional>
#include <vector>
#include <string>
#include <exception>

#include <QFile>
#include <QFileDialog>
#include <QInputDialog>
#include <QMainWindow>
#include <QMessageBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QTextCodec>
#include <QWidget>
#include <QMenu>
#include <QByteArray>

#include "diff/diff.h"
#include "alignment.h"
#include "cmpcommon.h"
#include "comparewindow.h"

extern std::function<QsciScintilla*(QWidget*)> s_getCurEdit;

// Элемент строки для диф-ядра: хешируем строку по её UTF-8 байтам.
struct LineElem : public hash_type<uint64_t>
{
	LineElem(uint64_t h) : hash_type<uint64_t>(h) {}
};

static inline uint64_t hashLine(const QString& line)
{
	const QByteArray bytes = line.toUtf8();
	return std::hash<std::string>{}(std::string(bytes.constData(), static_cast<size_t>(bytes.size())));
}

// Разбор текста на строки. Понимает \r\n, \n и одиночный \r. Завершающий перевод строки
// не порождает лишней пустой строки (иначе у пустого текста была бы одна «строка»).
static QStringList splitLines(QString text)
{
	text.replace(QLatin1String("\r\n"), QLatin1String("\n"));
	text.replace(QLatin1Char('\r'), QLatin1Char('\n'));
	QStringList lines = text.split(QLatin1Char('\n'));
	if (!lines.isEmpty() && lines.last().isEmpty())
		lines.removeLast();
	return lines;
}

static QString normalizeLine(QString s, bool ignoreCase, bool ignoreEdgeSpace, bool ignoreAllSpace)
{
	if (ignoreAllSpace)
	{
		QString out;
		out.reserve(s.size());
		for (const QChar c : qAsConst(s))
		{
			if (!c.isSpace())
				out.append(c);
		}
		s = out;
	}
	else if (ignoreEdgeSpace)
	{
		s = s.trimmed();
	}
	if (ignoreCase)
		s = s.toLower();
	return s;
}

static std::vector<LineElem> toElems(const QStringList& lines, bool ic, bool ies, bool ias)
{
	std::vector<LineElem> v;
	v.reserve(static_cast<size_t>(lines.size()));
	for (const QString& ln : lines)
		v.emplace_back(hashLine(normalizeLine(ln, ic, ies, ias)));
	return v;
}

// Текст файла-эталона: BOM -> UTF-16/UTF-8; иначе корректный UTF-8; иначе системная кодовая страница
// (для русской Windows это Windows-1251).
static QString decodeFile(const QByteArray& raw)
{
	if (raw.startsWith("\xEF\xBB\xBF"))
		return QString::fromUtf8(raw.constData() + 3, raw.size() - 3);
	if (raw.startsWith("\xFF\xFE"))
	{
		if (QTextCodec* c = QTextCodec::codecForName("UTF-16LE"))
			return c->toUnicode(raw.constData() + 2, raw.size() - 2);
	}
	if (raw.startsWith("\xFE\xFF"))
	{
		if (QTextCodec* c = QTextCodec::codecForName("UTF-16BE"))
			return c->toUnicode(raw.constData() + 2, raw.size() - 2);
	}

	QTextCodec::ConverterState state;
	if (QTextCodec* u8 = QTextCodec::codecForName("UTF-8"))
	{
		const QString s = u8->toUnicode(raw.constData(), raw.size(), &state);
		if (state.invalidChars == 0)
			return s;
	}
	else
	{
		return QString::fromUtf8(raw.constData(), raw.size());
	}

	// Именно "System": codecForLocale() главное окно может подменить при сохранении файлов.
	QTextCodec* sys = QTextCodec::codecForName("System");
	if (sys == nullptr)
		sys = QTextCodec::codecForLocale();
	return sys != nullptr ? sys->toUnicode(raw) : QString::fromUtf8(raw.constData(), raw.size());
}

static void deleteAllMarkers(QsciScintilla* ed)
{
	if (ed == nullptr)
		return;
	ed->markerDeleteAll(MK_ADDED);
	ed->markerDeleteAll(MK_REMOVED);
	ed->markerDeleteAll(MK_CHANGED);
	ed->markerDeleteAll(MK_GAP);
}

// Размечает строки [from, to] (включительно) маркером.
static void markLines(QsciScintilla* ed, int from, int to, int marker)
{
	const int lineCount = ed->lines();
	from = std::max(from, 0);
	to = std::min(to, lineCount - 1);
	for (int l = from; l <= to; ++l)
		ed->markerAdd(l, marker);
}


bool CompareImpl::computeAlignment(const QStringList& aLines, const QStringList& bLines, Alignment& out) const
{
	const std::vector<LineElem> a = toElems(aLines, m_ignoreCase, m_ignoreEdgeSpace, m_ignoreAllSpace);
	const std::vector<LineElem> b = toElems(bLines, m_ignoreCase, m_ignoreEdgeSpace, m_ignoreAllSpace);

	DiffCalc<LineElem> dc(a, b);
	try
	{
		const diff_results diffs = dc(DiffAlg::MIXED, false, false);
		out = buildAlignment((intptr_t)aLines.size(), (intptr_t)bLines.size(), diffs);
	}
	catch (const std::exception&)
	{
		return false;
	}
	return true;
}

// Записывает строки панели в документ NDD: окончания строк и наличие завершающего перевода строки
// берутся от самого документа, замена — одним действием отмены.
bool CompareImpl::applyLines(bool left, const QStringList& lines)
{
	QsciScintilla* ed = left ? m_winLeft.data() : m_winRight.data();
	if (ed == nullptr)
	{
		QMessageBox::warning(m_pNotepad, tr("ComparePlus"), tr("Cannot apply changes: the document was closed."));
		return false;
	}
	if (ed->isReadOnly())
	{
		QMessageBox::warning(m_pNotepad, tr("ComparePlus"), tr("Cannot apply changes: the document is read-only."));
		return false;
	}

	const long mode = ed->SendScintilla(SCI_GETEOLMODE, 0UL, 0L);
	const QString eol = (mode == SC_EOL_CRLF) ? QStringLiteral("\r\n") : (mode == SC_EOL_CR) ? QStringLiteral("\r") : QStringLiteral("\n");

	const QString oldText = ed->text();
	const bool trailingEol = oldText.endsWith(QLatin1Char('\n')) || oldText.endsWith(QLatin1Char('\r'));

	QString text = lines.join(eol);
	if (trailingEol && !lines.isEmpty())
		text += eol;

	if (text == oldText)
		return true;

	int line = 0, index = 0;
	ed->getCursorPosition(&line, &index);

	ed->beginUndoAction();
	ed->selectAll(true);
	ed->replaceSelectedText(text);
	ed->endUndoAction();

	ed->setCursorPosition(std::min(line, std::max(ed->lines() - 1, 0)), 0);
	showMessage(tr("Changes applied to the document."));
	return true;
}

CompareImpl::CompareImpl(QWidget* pNotepad, QMenu* pMenu)
	: QObject(pNotepad), m_pNotepad(pNotepad), m_rootMenu(pMenu)
{
}

// Текущий редактор запрашивается у главного окна, которому принадлежит плагин.
// Колбэк главного окна принимает QWidget* (окно): без него вернётся nullptr.
QsciScintilla* CompareImpl::curEdit() const
{
	if (!m_pNotepad || !s_getCurEdit)
		return nullptr;
	return s_getCurEdit(m_pNotepad);
}

void CompareImpl::showMessage(const QString& msg)
{
	if (QMainWindow* mw = qobject_cast<QMainWindow*>(m_pNotepad))
	{
		if (mw->statusBar() != nullptr)
		{
			mw->statusBar()->showMessage(msg, 15000);
			return;
		}
	}
	QMessageBox::information(m_pNotepad, tr("ComparePlus"), msg);
}

QList<QsciScintilla*> CompareImpl::otherEditors(QStringList& titles) const
{
	QList<QsciScintilla*> result;
	titles.clear();

	QTabWidget* tabs = m_pNotepad ? m_pNotepad->findChild<QTabWidget*>(QStringLiteral("editTabWidget")) : nullptr;
	if (tabs == nullptr)
		return result;

	QsciScintilla* cur = curEdit();
	for (int i = 0; i < tabs->count(); ++i)
	{
		QWidget* w = tabs->widget(i);
		// Только обычные текстовые вкладки (hex-вид наследуется от QsciScintilla напрямую).
		if (w == nullptr || w == cur || !w->inherits("ScintillaEditView"))
			continue;
		result.append(static_cast<QsciScintilla*>(w));
		titles << QStringLiteral("%1. %2").arg(i + 1).arg(tabs->tabText(i));
	}
	return result;
}

void CompareImpl::clearMarkers()
{
	deleteAllMarkers(curEdit());
	// Маркеры, оставшиеся от прошлого сравнения (например, в другой вкладке).
	deleteAllMarkers(m_markedCur);
	deleteAllMarkers(m_markedRef);
	m_markedCur.clear();
	m_markedRef.clear();

	if (!m_cmpWin.isNull())
		m_cmpWin->close(); // WA_DeleteOnClose
	m_cmpWin.clear();
}

// Название документа для заголовка панели: текст вкладки (иначе общее название).
QString CompareImpl::docTitle(QsciScintilla* ed) const
{
	QTabWidget* tabs = m_pNotepad ? m_pNotepad->findChild<QTabWidget*>(QStringLiteral("editTabWidget")) : nullptr;
	if (tabs != nullptr)
	{
		const int idx = tabs->indexOf(ed);
		if (idx >= 0)
			return tabs->tabText(idx);
	}
	return tr("Current document");
}

// Сравнивает текст редактора ed с refText. В режиме «две панели» открывает окно сравнения,
// иначе размечает ed (и refEd, если он задан) цветом строк.
bool CompareImpl::runCompare(QsciScintilla* ed, QsciScintilla* refEd, const QString& refText, const QString& refName)
{
	if (ed == nullptr)
		return false;

	const QStringList aLines = splitLines(ed->text());
	const QStringList bLines = splitLines(refText);
	const std::vector<LineElem> a = toElems(aLines, m_ignoreCase, m_ignoreEdgeSpace, m_ignoreAllSpace);
	const std::vector<LineElem> b = toElems(bLines, m_ignoreCase, m_ignoreEdgeSpace, m_ignoreAllSpace);

	DiffCalc<LineElem> dc(a, b);

	diff_results diffs;
	try
	{
		diffs = dc(DiffAlg::MIXED, false, false);
	}
	catch (const std::exception&)
	{
		QMessageBox::warning(m_pNotepad, tr("ComparePlus"), tr("Compare failed."));
		return false;
	}

	// Прежние результаты (маркеры, окно) убираем.
	clearMarkers();

	long addedLines = 0, removedLines = 0, changedLines = 0;
	for (const auto& d : diffs)
	{
		const bool inA = d.a.len() > 0;
		const bool inB = d.b.len() > 0;
		if (inA && inB)
			changedLines += (long)std::max(d.a.len(), d.b.len());
		else if (inA)
			addedLines += (long)d.a.len();
		else
			removedLines += (long)d.b.len();
	}

	if (m_sideBySide)
	{
		const Alignment al = buildAlignment((intptr_t)aLines.size(), (intptr_t)bLines.size(), diffs);

		CompareWindow* win = new CompareWindow(m_pNotepad);

		// Правка возможна для открытых документов; файл-эталон в панели только для чтения.
		m_winLeft = ed;
		m_winRight = refEd;

		QPointer<CompareImpl> self(this);
		win->setCallbacks(
			[self](const QStringList& l, const QStringList& r, Alignment& out) -> bool
			{
				return !self.isNull() && self->computeAlignment(l, r, out);
			},
			[self](bool left, const QStringList& lines) -> bool
			{
				return !self.isNull() && self->applyLines(left, lines);
			});
		win->setIntralineIgnoreCase(m_ignoreCase);
		win->setContent(docTitle(ed), aLines, refName, bLines, al, ed, refEd, true, refEd != nullptr);
		m_cmpWin = win;

		// Окно примерно по размеру главного.
		if (m_pNotepad != nullptr)
		{
			const QSize sz = m_pNotepad->size();
			win->resize(std::max(900, sz.width() * 9 / 10), std::max(500, sz.height() * 9 / 10));
		}
		win->show();
		win->raise();
		win->activateWindow();
	}
	else
	{
		cmpDefineAllMarkers(ed);
		if (refEd != nullptr)
			cmpDefineAllMarkers(refEd);

		for (const auto& d : diffs)
		{
			const bool inA = d.a.len() > 0;
			const bool inB = d.b.len() > 0;

			if (inA)
			{
				markLines(ed, (int)d.a.s, (int)(d.a.e - 1), inB ? MK_CHANGED : MK_ADDED);
			}
			else
			{
				// Строки эталона, которых нет здесь: помечаем место разрыва подчёркиванием
				// последней строки перед ним (для разрыва в самом начале — первой строки).
				markLines(ed, (int)std::max<intptr_t>(d.a.s - 1, 0), (int)std::max<intptr_t>(d.a.s - 1, 0), MK_GAP);
			}

			if (inB && refEd != nullptr)
				markLines(refEd, (int)d.b.s, (int)(d.b.e - 1), inA ? MK_CHANGED : MK_REMOVED);
		}

		m_markedCur = ed;
		m_markedRef = refEd;
	}

	if (diffs.empty())
	{
		showMessage(tr("%1: no differences.").arg(refName));
		return true;
	}

	showMessage(tr("%1: %2 differences (added lines: %3, missing lines: %4, changed lines: %5)")
		.arg(refName).arg(diffs.size()).arg(addedLines).arg(removedLines).arg(changedLines));

	if (!m_sideBySide)
	{
		// Перейти к первому отличию.
		const int first = ed->markerFindNext(0, MK_MASK);
		if (first >= 0)
		{
			ed->setCursorPosition(first, 0);
			ed->ensureLineVisible(first);
		}
	}
	return true;
}

bool CompareImpl::compareToFile(const QString& refPath)
{
	QsciScintilla* ed = curEdit();
	if (ed == nullptr)
		return false;

	QFile f(refPath);
	if (!f.open(QIODevice::ReadOnly))
	{
		QMessageBox::warning(m_pNotepad, tr("ComparePlus"), tr("Cannot open reference file:\n%1").arg(refPath));
		return false;
	}
	const QByteArray raw = f.readAll();
	f.close();

	m_lastRefFile = refPath;
	m_lastRefEdit.clear();
	m_lastRefName = refPath;

	return runCompare(ed, nullptr, decodeFile(raw), refPath);
}

void CompareImpl::compareWithOpenDoc()
{
	QsciScintilla* ed = curEdit();
	if (ed == nullptr)
		return;

	QStringList titles;
	const QList<QsciScintilla*> editors = otherEditors(titles);
	if (editors.isEmpty())
	{
		QMessageBox::information(m_pNotepad, tr("ComparePlus"), tr("Open another text document to compare with."));
		return;
	}

	bool ok = false;
	const QString chosen = QInputDialog::getItem(m_pNotepad, tr("ComparePlus"),
		tr("Compare the current document with:"), titles, 0, false, &ok);
	if (!ok)
		return;

	const int idx = titles.indexOf(chosen);
	if (idx < 0 || idx >= editors.size())
		return;

	QsciScintilla* refEd = editors.at(idx);
	m_lastRefFile.clear();
	m_lastRefEdit = refEd;
	m_lastRefName = chosen;

	runCompare(ed, refEd, refEd->text(), chosen);
}

void CompareImpl::compareWithFile()
{
	if (curEdit() == nullptr)
		return;

	const QString ref = QFileDialog::getOpenFileName(m_pNotepad, tr("Select reference file"));
	if (ref.isEmpty())
		return;

	compareToFile(ref);
}

void CompareImpl::compareWithLast()
{
	QsciScintilla* ed = curEdit();
	if (ed == nullptr)
		return;

	if (!m_lastRefFile.isEmpty())
	{
		compareToFile(m_lastRefFile);
	}
	else if (!m_lastRefEdit.isNull() && m_lastRefEdit.data() != ed)
	{
		runCompare(ed, m_lastRefEdit.data(), m_lastRefEdit->text(), m_lastRefName);
	}
	else
	{
		QMessageBox::information(m_pNotepad, tr("ComparePlus"),
			tr("No reference yet. Use \"Compare with open document...\" or \"Compare with file...\" first."));
	}
}

void CompareImpl::navigate(bool forward)
{
	QsciScintilla* ed = curEdit();
	if (ed == nullptr)
		return;

	const int lineCount = ed->lines();
	int curLine = 0, curIdx = 0;
	ed->getCursorPosition(&curLine, &curIdx);

	auto marked = [ed](int l) { return (ed->markersAtLine(l) & MK_MASK) != 0; };

	int target = -1;
	bool wrapped = false;

	if (forward)
	{
		int l = curLine;
		while (l < lineCount && marked(l)) // пропускаем блок, в котором стоим
			++l;
		target = (l < lineCount) ? ed->markerFindNext(l, MK_MASK) : -1;
		if (target < 0)
		{
			target = ed->markerFindNext(0, MK_MASK);
			wrapped = true;
		}
	}
	else
	{
		int l = curLine;
		while (l >= 0 && marked(l))
			--l;
		target = (l >= 0) ? ed->markerFindPrevious(l, MK_MASK) : -1;
		if (target < 0)
		{
			target = ed->markerFindPrevious(lineCount - 1, MK_MASK);
			wrapped = true;
		}
		// В начало блока.
		while (target > 0 && marked(target - 1))
			--target;
	}

	if (target < 0)
	{
		showMessage(tr("No differences marked. Run a comparison first."));
		return;
	}

	ed->setCursorPosition(target, 0);
	ed->ensureLineVisible(target);
	// Показываем строку примерно по центру окна.
	const long visLine = ed->SendScintilla(SCI_VISIBLEFROMDOCLINE, (unsigned long)target, 0L);
	const long onScreen = ed->SendScintilla(SCI_LINESONSCREEN, 0UL, 0L);
	ed->SendScintilla(SCI_SETFIRSTVISIBLELINE, (unsigned long)std::max<long>(visLine - onScreen / 2, 0), 0L);

	if (wrapped)
		showMessage(forward ? tr("Reached the end, continued from the first difference.")
		                    : tr("Reached the beginning, continued from the last difference."));
}

void CompareImpl::nextDiff()
{
	if (!m_cmpWin.isNull() && m_cmpWin->isVisible())
		m_cmpWin->navigate(true);
	else
		navigate(true);
}

void CompareImpl::prevDiff()
{
	if (!m_cmpWin.isNull() && m_cmpWin->isVisible())
		m_cmpWin->navigate(false);
	else
		navigate(false);
}
