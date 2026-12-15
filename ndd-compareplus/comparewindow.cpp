#include "comparewindow.h"
#include "cmpcommon.h"

#include <algorithm>
#include <utility>

#include <QCheckBox>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollBar>
#include <QSplitter>
#include <QTimer>
#include <QVBoxLayout>

#include <qscilexer.h>
#include <SciLexer.h>

// Строки длиннее этой границы внутристрочно не сравниваются (дорого и бессмысленно).
static const int INTRA_MAX_LINE = 4000;

// Длина префикса строки в байтах UTF-8 (позиции Scintilla — в байтах).
static long utf8Prefix(const QString& s, size_t utf16Index)
{
	return (long)s.left((int)utf16Index).toUtf8().size();
}

CompareWindow::CompareWindow(QWidget* parent)
	: QWidget(parent, Qt::Window)
{
	setAttribute(Qt::WA_DeleteOnClose);

	QVBoxLayout* root = new QVBoxLayout(this);
	root->setContentsMargins(6, 6, 6, 6);

	// Панель инструментов
	QHBoxLayout* bar = new QHBoxLayout();
	m_prevBtn = new QPushButton(tr("Previous"), this);
	m_nextBtn = new QPushButton(tr("Next"), this);
	m_recompareBtn = new QPushButton(tr("Recompare"), this);
	m_recompareBtn->setShortcut(QKeySequence(Qt::Key_F5));
	m_recompareBtn->setToolTip(tr("Rebuild the comparison from the current text of both panes (F5)"));
	m_applyBtn = new QPushButton(tr("Apply changes"), this);
	m_applyBtn->setToolTip(tr("Write the edited text of the panes back to the documents"));
	m_applyBtn->setEnabled(false);
	m_syncCheck = new QCheckBox(tr("Synchronized scrolling"), this);
	m_syncCheck->setChecked(true);
	m_autoCheck = new QCheckBox(tr("Auto recompare"), this);
	m_autoCheck->setToolTip(tr("Recompare after you stop typing. Resets the undo history of the panes."));
	m_status = new QLabel(this);
	bar->addWidget(m_prevBtn);
	bar->addWidget(m_nextBtn);
	bar->addSpacing(12);
	bar->addWidget(m_recompareBtn);
	bar->addWidget(m_applyBtn);
	bar->addSpacing(12);
	bar->addWidget(m_syncCheck);
	bar->addWidget(m_autoCheck);
	bar->addStretch(1);
	bar->addWidget(m_status);
	root->addLayout(bar);

	// Две панели
	QSplitter* splitter = new QSplitter(Qt::Horizontal, this);
	splitter->setChildrenCollapsible(false);

	auto makePane = [splitter](QLabel*& title)
	{
		QWidget* pane = new QWidget(splitter);
		QVBoxLayout* lay = new QVBoxLayout(pane);
		lay->setContentsMargins(0, 0, 0, 0);
		lay->setSpacing(2);
		title = new QLabel(pane);
		title->setTextInteractionFlags(Qt::TextSelectableByMouse);
		title->setMinimumWidth(50);
		lay->addWidget(title);
		return pane;
	};
	QWidget* leftPane = makePane(m_leftTitle);
	QWidget* rightPane = makePane(m_rightTitle);
	splitter->addWidget(leftPane);
	splitter->addWidget(rightPane);
	splitter->setStretchFactor(0, 1);
	splitter->setStretchFactor(1, 1);
	root->addWidget(splitter, 1);

	m_recompTimer = new QTimer(this);
	m_recompTimer->setSingleShot(true);
	m_recompTimer->setInterval(1200);

	connect(m_prevBtn, &QPushButton::clicked, this, [this]() { navigate(false); });
	connect(m_nextBtn, &QPushButton::clicked, this, [this]() { navigate(true); });
	connect(m_recompareBtn, &QPushButton::clicked, this, &CompareWindow::recompare);
	connect(m_applyBtn, &QPushButton::clicked, this, &CompareWindow::applyChanges);
	connect(m_recompTimer, &QTimer::timeout, this, &CompareWindow::recompare);
	connect(m_autoCheck, &QCheckBox::toggled, this, [this](bool on)
	{
		if (!on)
			m_recompTimer->stop();
	});
}

void CompareWindow::setCallbacks(RecomputeFn recompute, ApplyFn apply)
{
	m_recompute = std::move(recompute);
	m_apply = std::move(apply);
}

// Подключает раскраску синтаксиса: лексер по имени языка у лексера QScintilla редактора-источника.
// Возвращает true, если лексер подключился (тогда панель красит себя сама, в том числе при правке).
bool CompareWindow::setupHighlighting(QsciScintilla* view, QsciScintilla* styleSrc)
{
	QsciLexer* lex = (styleSrc != nullptr) ? styleSrc->lexer() : nullptr;
	if (lex == nullptr)
		return false;

	const char* lang = lex->lexer();
	if (lang == nullptr || lang[0] == '\0')
		return false; // лексер-контейнер (свой код стилизации в NDD): работает только снимок стилей

	view->SendScintilla(SCI_SETLEXERLANGUAGE, (uintptr_t)0, lang);

	// Наборы ключевых слов: как в QsciScintilla::setLexer (номера наборов у QsciLexer начинаются с 1).
	for (int k = 0; k <= 8; ++k)
	{
		const char* kw = lex->keywords(k + 1);
		if (kw != nullptr)
			view->SendScintilla(SCI_SETKEYWORDS, (uintptr_t)k, kw);
	}

	const long id = view->SendScintilla(SCI_GETLEXER, 0UL, 0L);
	return id > SCLEX_NULL; // 0 — контейнер, 1 — «нет лексера»: язык не распознан
}

// Создаёт панель с оформлением, скопированным с редактора NDD.
QsciScintilla* CompareWindow::createView(QsciScintilla* styleSrc)
{
	QsciScintilla* v = new QsciScintilla(this);
	v->setUtf8(true);
	v->setWrapMode(QsciScintilla::WrapNone);

	if (styleSrc != nullptr)
	{
		char fontName[128] = { 0 };
		styleSrc->SendScintilla(SCI_STYLEGETFONT, (unsigned long)STYLE_DEFAULT, (void*)fontName);
		const long size = styleSrc->SendScintilla(SCI_STYLEGETSIZE, (unsigned long)STYLE_DEFAULT, 0L);
		const long fore = styleSrc->SendScintilla(SCI_STYLEGETFORE, (unsigned long)STYLE_DEFAULT, 0L);
		const long back = styleSrc->SendScintilla(SCI_STYLEGETBACK, (unsigned long)STYLE_DEFAULT, 0L);
		const long zoom = styleSrc->SendScintilla(SCI_GETZOOM, 0UL, 0L);

		if (fontName[0] != '\0')
			v->SendScintilla(SCI_STYLESETFONT, (uintptr_t)STYLE_DEFAULT, (const char*)fontName);
		if (size > 0)
			v->SendScintilla(SCI_STYLESETSIZE, (unsigned long)STYLE_DEFAULT, size);
		v->SendScintilla(SCI_STYLESETFORE, (unsigned long)STYLE_DEFAULT, fore);
		v->SendScintilla(SCI_STYLESETBACK, (unsigned long)STYLE_DEFAULT, back);
		v->SendScintilla(SCI_STYLECLEARALL, 0UL, 0L); // применить стиль по умолчанию ко всем стилям

		// Оформление всех стилей (включая стили лексера и номера строк) — как в редакторе-источнике.
		for (int st = 0; st <= STYLE_MAX; ++st)
		{
			if (st == STYLE_DEFAULT)
				continue;
			char fn[128] = { 0 };
			styleSrc->SendScintilla(SCI_STYLEGETFONT, (unsigned long)st, (void*)fn);
			if (fn[0] != '\0')
				v->SendScintilla(SCI_STYLESETFONT, (uintptr_t)st, (const char*)fn);
			v->SendScintilla(SCI_STYLESETSIZE, (unsigned long)st, styleSrc->SendScintilla(SCI_STYLEGETSIZE, (unsigned long)st, 0L));
			v->SendScintilla(SCI_STYLESETFORE, (unsigned long)st, styleSrc->SendScintilla(SCI_STYLEGETFORE, (unsigned long)st, 0L));
			v->SendScintilla(SCI_STYLESETBACK, (unsigned long)st, styleSrc->SendScintilla(SCI_STYLEGETBACK, (unsigned long)st, 0L));
			v->SendScintilla(SCI_STYLESETBOLD, (unsigned long)st, styleSrc->SendScintilla(SCI_STYLEGETBOLD, (unsigned long)st, 0L));
			v->SendScintilla(SCI_STYLESETITALIC, (unsigned long)st, styleSrc->SendScintilla(SCI_STYLEGETITALIC, (unsigned long)st, 0L));
			v->SendScintilla(SCI_STYLESETUNDERLINE, (unsigned long)st, styleSrc->SendScintilla(SCI_STYLEGETUNDERLINE, (unsigned long)st, 0L));
			v->SendScintilla(SCI_STYLESETEOLFILLED, (unsigned long)st, styleSrc->SendScintilla(SCI_STYLEGETEOLFILLED, (unsigned long)st, 0L));
		}
		v->SendScintilla(SCI_SETZOOM, (unsigned long)zoom, 0L);
	}

	v->SendScintilla(SCI_SETTABWIDTH, 4UL, 0L);
	v->SendScintilla(SCI_SETEOLMODE, (unsigned long)SC_EOL_LF, 0L);

	// Маркеры строк и индикатор внутристрочных отличий определяются один раз на панель.
	cmpDefineAllMarkers(v);
	v->SendScintilla(SCI_INDICSETSTYLE, (unsigned long)IND_INTRA, (long)INDIC_STRAIGHTBOX);
	v->SendScintilla(SCI_INDICSETFORE, (unsigned long)IND_INTRA, (long)CLR_INTRA);
	v->SendScintilla(SCI_INDICSETALPHA, (unsigned long)IND_INTRA, 110L);
	v->SendScintilla(SCI_INDICSETOUTLINEALPHA, (unsigned long)IND_INTRA, 220L);
	v->SendScintilla(SCI_INDICSETUNDER, (unsigned long)IND_INTRA, 1L);
	return v;
}

// «Снимок» раскраски: стили каждой строки документа-источника по тексту строки.
// Нужен, когда лексер подключить не удалось (в NDD есть лексеры, которые красят сами, без имени языка).
void CompareWindow::collectStyles(QsciScintilla* src)
{
	if (src == nullptr)
		return;
	if (src->SendScintilla(SCI_GETCODEPAGE, 0UL, 0L) != SC_CP_UTF8)
		return; // позиции в байтах совпадают с UTF-8 панели только для UTF-8 документа

	src->SendScintilla(SCI_COLOURISE, 0UL, -1L); // дораскрасить невидимую часть

	const long len = src->SendScintilla(SCI_GETLENGTH, 0UL, 0L);
	if (len <= 0)
		return;

	QByteArray buf((int)(2 * len + 2), '\0');
	Sci_TextRange tr;
	tr.chrg.cpMin = 0;
	tr.chrg.cpMax = (Sci_PositionCR)len;
	tr.lpstrText = buf.data();
	if (src->SendScintilla(SCI_GETSTYLEDTEXT, 0UL, (void*)&tr) <= 0)
		return;

	const long lineCount = src->SendScintilla(SCI_GETLINECOUNT, 0UL, 0L);
	for (long ln = 0; ln < lineCount; ++ln)
	{
		const long s = src->SendScintilla(SCI_POSITIONFROMLINE, (unsigned long)ln, 0L);
		const long e = src->SendScintilla(SCI_GETLINEENDPOSITION, (unsigned long)ln, 0L);
		if (e <= s)
			continue;

		QByteArray text, styles;
		text.reserve((int)(e - s));
		styles.reserve((int)(e - s));
		for (long p = s; p < e; ++p)
		{
			text.append(buf.at((int)(2 * p)));
			styles.append(buf.at((int)(2 * p + 1)));
		}
		const QString key = QString::fromUtf8(text);
		if (!m_styleMap.contains(key))
			m_styleMap.insert(key, styles);
	}
}

// Заполняет панель: тексты рядов, номера строк (исходные; у заполнителей пусто), маркеры, раскраска.
void CompareWindow::fillView(QsciScintilla* view, const QStringList& lines, bool left, bool editable)
{
	QStringList rowsText;
	rowsText.reserve((int)m_al.rows.size());
	for (const AlignedRow& r : m_al.rows)
	{
		const intptr_t idx = left ? r.a : r.b;
		rowsText << ((idx >= 0 && idx < lines.size()) ? lines.at((int)idx) : QString());
	}

	view->setReadOnly(false);
	view->markerDeleteAll(-1);
	view->SendScintilla(SCI_MARGINTEXTCLEARALL, 0UL, 0L);
	view->setText(rowsText.join(QLatin1Char('\n')));

	// Нумерация: свои номера (без заполнителей) в поле 0; остальные поля убираем.
	view->SendScintilla(SCI_SETMARGINTYPEN, 0UL, (long)SC_MARGIN_RTEXT);
	view->SendScintilla(SCI_SETMARGINWIDTHN, 1UL, 0L);
	view->SendScintilla(SCI_SETMARGINWIDTHN, 2UL, 0L);

	int maxNum = 1;
	for (const AlignedRow& r : m_al.rows)
		maxNum = std::max<int>(maxNum, (int)(left ? r.a : r.b) + 1);
	const QByteArray widthSample = "_" + QByteArray(QString::number(maxNum).size(), '9');
	const long w = view->SendScintilla(SCI_TEXTWIDTH, (uintptr_t)STYLE_LINENUMBER, widthSample.constData());
	view->SendScintilla(SCI_SETMARGINWIDTHN, 0UL, w);

	for (int row = 0; row < (int)m_al.rows.size(); ++row)
	{
		const AlignedRow& r = m_al.rows[(size_t)row];
		const intptr_t idx = left ? r.a : r.b;
		const int mark = left ? r.markA : r.markB;

		if (idx >= 0)
		{
			const QByteArray num = QByteArray::number((int)idx + 1);
			view->SendScintilla(SCI_MARGINSETSTYLE, (unsigned long)row, (long)STYLE_LINENUMBER);
			view->SendScintilla(SCI_MARGINSETTEXT, (uintptr_t)row, num.constData());
		}

		if (idx < 0)
			view->markerAdd(row, MK_FILLER);
		else if (mark == ALN_ADDED)
			view->markerAdd(row, MK_ADDED);
		else if (mark == ALN_REMOVED)
			view->markerAdd(row, MK_REMOVED);
		else if (mark == ALN_CHANGED)
			view->markerAdd(row, MK_CHANGED);

		// Раскраска синтаксиса снимком стилей (только если лексер у панели не подключён).
		if (m_needSnapshot && idx >= 0 && idx < lines.size())
		{
			const auto it = m_styleMap.constFind(lines.at((int)idx));
			if (it != m_styleMap.constEnd())
			{
				const long pos = view->SendScintilla(SCI_POSITIONFROMLINE, (unsigned long)row, 0L);
				view->SendScintilla(SCI_STARTSTYLING, (unsigned long)pos, 0L);
				view->SendScintilla(SCI_SETSTYLINGEX, (uintptr_t)it->size(), it->constData());
			}
		}
	}

	view->SendScintilla(SCI_EMPTYUNDOBUFFER, 0UL, 0L);
	view->setReadOnly(!editable);
	view->setCaretWidth(editable ? 1 : 0);
}

// Подсветка внутри изменённых строк (ряды, где строка есть с обеих сторон и помечена «изменена»).
void CompareWindow::applyIntraline()
{
	m_left->SendScintilla(SCI_SETINDICATORCURRENT, (unsigned long)IND_INTRA, 0L);
	m_right->SendScintilla(SCI_SETINDICATORCURRENT, (unsigned long)IND_INTRA, 0L);

	for (int row = 0; row < (int)m_al.rows.size(); ++row)
	{
		const AlignedRow& r = m_al.rows[(size_t)row];
		if (r.a < 0 || r.b < 0 || r.markA != ALN_CHANGED || r.markB != ALN_CHANGED)
			continue;
		if (r.a >= m_leftLines.size() || r.b >= m_rightLines.size())
			continue;

		const QString& sa = m_leftLines.at((int)r.a);
		const QString& sb = m_rightLines.at((int)r.b);
		if (sa.size() > INTRA_MAX_LINE || sb.size() > INTRA_MAX_LINE)
			continue;

		const std::u16string ua(reinterpret_cast<const char16_t*>(sa.utf16()), (size_t)sa.size());
		const std::u16string ub(reinterpret_cast<const char16_t*>(sb.utf16()), (size_t)sb.size());
		const IntraResult res = intralineDiff(ua, ub, m_intraIgnoreCase);

		markRanges(m_left, row, sa, res.a);
		markRanges(m_right, row, sb, res.b);
	}
}

void CompareWindow::markRanges(QsciScintilla* view, int row, const QString& text, const std::vector<IntraRange>& ranges)
{
	if (ranges.empty())
		return;
	const long lineStart = view->SendScintilla(SCI_POSITIONFROMLINE, (unsigned long)row, 0L);
	for (const IntraRange& rg : ranges)
	{
		const long s = utf8Prefix(text, rg.pos);
		const long e = utf8Prefix(text, rg.pos + rg.len);
		if (e > s)
			view->SendScintilla(SCI_INDICATORFILLRANGE, (unsigned long)(lineStart + s), e - s);
	}
}

// Перестраивает обе панели по выравниванию (тексты — m_leftLines/m_rightLines).
void CompareWindow::rebuild(const Alignment& al)
{
	m_building = true;

	m_al = al;
	m_rowOfA.assign((size_t)m_leftLines.size(), 0);
	m_rowOfB.assign((size_t)m_rightLines.size(), 0);
	for (int row = 0; row < (int)m_al.rows.size(); ++row)
	{
		const AlignedRow& r = m_al.rows[(size_t)row];
		if (r.a >= 0 && r.a < (intptr_t)m_rowOfA.size())
			m_rowOfA[(size_t)r.a] = row;
		if (r.b >= 0 && r.b < (intptr_t)m_rowOfB.size())
			m_rowOfB[(size_t)r.b] = row;
	}

	fillView(m_left, m_leftLines, true, m_leftEditable);
	fillView(m_right, m_rightLines, false, m_rightEditable);
	applyIntraline();

	m_blockStarts = m_al.blockStarts;
	m_curBlock = -1;
	m_building = false;

	m_prevBtn->setEnabled(!m_blockStarts.empty());
	m_nextBtn->setEnabled(!m_blockStarts.empty());
	updateStatus();
}

void CompareWindow::setContent(const QString& leftTitle, const QStringList& leftLines,
                               const QString& rightTitle, const QStringList& rightLines,
                               const Alignment& alignment, QsciScintilla* leftSrc, QsciScintilla* rightSrc,
                               bool leftEditable, bool rightEditable)
{
	m_leftEditable = leftEditable;
	m_rightEditable = rightEditable;
	m_leftLines = leftLines;
	m_rightLines = rightLines;

	m_leftTitle->setText(leftEditable ? leftTitle : tr("%1 (read-only)").arg(leftTitle));
	m_rightTitle->setText(rightEditable ? rightTitle : tr("%1 (read-only)").arg(rightTitle));
	m_leftTitle->setToolTip(leftTitle);
	m_rightTitle->setToolTip(rightTitle);
	setWindowTitle(tr("ComparePlus: %1 <-> %2").arg(leftTitle, rightTitle));

	m_left = createView(leftSrc);
	m_right = createView(leftSrc);

	// Раскраска синтаксиса: лексер по языку документа (для обеих панелей — язык текущего документа).
	const bool lexL = setupHighlighting(m_left, leftSrc);
	const bool lexR = setupHighlighting(m_right, leftSrc);
	m_needSnapshot = !(lexL && lexR);
	if (m_needSnapshot)
	{
		m_styleMap.clear();
		collectStyles(leftSrc);
		collectStyles(rightSrc);
	}

	// Панели добавляются в свои контейнеры (после заголовков).
	m_leftTitle->parentWidget()->layout()->addWidget(m_left);
	m_rightTitle->parentWidget()->layout()->addWidget(m_right);

	rebuild(alignment);

	// Синхронная прокрутка: по вертикали и горизонтали, в обе стороны.
	connect(m_left->verticalScrollBar(), &QScrollBar::valueChanged, this, [this](int) { syncFrom(m_left, m_right); });
	connect(m_right->verticalScrollBar(), &QScrollBar::valueChanged, this, [this](int) { syncFrom(m_right, m_left); });
	connect(m_left->horizontalScrollBar(), &QScrollBar::valueChanged, this, [this](int) { syncFrom(m_left, m_right); });
	connect(m_right->horizontalScrollBar(), &QScrollBar::valueChanged, this, [this](int) { syncFrom(m_right, m_left); });
	connect(m_syncCheck, &QCheckBox::toggled, this, [this](bool on) { if (on) syncFrom(m_left, m_right); });

	// Правка текста панелей.
	connect(m_left, &QsciScintilla::textChanged, this, [this]() { onPaneEdited(true); });
	connect(m_right, &QsciScintilla::textChanged, this, [this]() { onPaneEdited(false); });
}

void CompareWindow::onPaneEdited(bool left)
{
	if (m_building)
		return;

	if (left)
		m_dirtyLeft = true;
	else
		m_dirtyRight = true;

	if (m_autoCheck->isChecked())
		m_recompTimer->start();

	updateStatus();
}

void CompareWindow::syncFrom(QsciScintilla* src, QsciScintilla* dst)
{
	if (m_building || m_syncing || !m_syncCheck->isChecked() || src == nullptr || dst == nullptr)
		return;

	m_syncing = true;
	const long first = src->SendScintilla(SCI_GETFIRSTVISIBLELINE, 0UL, 0L);
	const long xoff = src->SendScintilla(SCI_GETXOFFSET, 0UL, 0L);
	dst->SendScintilla(SCI_SETFIRSTVISIBLELINE, (unsigned long)first, 0L);
	dst->SendScintilla(SCI_SETXOFFSET, (unsigned long)xoff, 0L);
	m_syncing = false;
}

// ---- Правка: строки панели без заполнителей ---------------------------------------------------

// Заполнитель — пустая строка с маркером MK_FILLER. Если в такой строке что-то набрали, она уже обычная.
bool CompareWindow::isFillerLine(QsciScintilla* view, int line) const
{
	if ((view->markersAtLine(line) & (1u << MK_FILLER)) == 0)
		return false;
	const long s = view->SendScintilla(SCI_POSITIONFROMLINE, (unsigned long)line, 0L);
	const long e = view->SendScintilla(SCI_GETLINEENDPOSITION, (unsigned long)line, 0L);
	return e == s;
}

QStringList CompareWindow::realLines(QsciScintilla* view) const
{
	QStringList all = view->text().split(QLatin1Char('\n'));
	const int n = std::min<int>(all.size(), view->lines());

	QStringList out;
	for (int i = 0; i < n; ++i)
	{
		if (all.at(i).isEmpty() && isFillerLine(view, i))
			continue;
		QString s = all.at(i);
		if (s.endsWith(QLatin1Char('\r')))
			s.chop(1);
		out << s;
	}
	// Пустой документ — это ноль строк, а не одна пустая.
	if (out.size() == 1 && out.first().isEmpty() && n == 1)
		out.clear();
	return out;
}

// Индекс «настоящей» строки для ряда: сколько настоящих строк лежит выше него.
int CompareWindow::realIndexOfRow(QsciScintilla* view, int row) const
{
	int idx = 0;
	for (int i = 0; i < row; ++i)
	{
		if (!isFillerLine(view, i))
			++idx;
	}
	return idx;
}

CompareWindow::PaneState CompareWindow::captureState(QsciScintilla* view) const
{
	PaneState st;
	const long pos = view->SendScintilla(SCI_GETCURRENTPOS, 0UL, 0L);
	const long row = view->SendScintilla(SCI_LINEFROMPOSITION, (unsigned long)pos, 0L);
	st.caretIdx = realIndexOfRow(view, (int)row);
	st.caretCol = pos - view->SendScintilla(SCI_POSITIONFROMLINE, (unsigned long)row, 0L);
	st.firstIdx = realIndexOfRow(view, (int)view->SendScintilla(SCI_GETFIRSTVISIBLELINE, 0UL, 0L));
	return st;
}

void CompareWindow::restoreState(QsciScintilla* view, const PaneState& st, const std::vector<int>& rowOf)
{
	const int lastRow = std::max<int>((int)m_al.rows.size() - 1, 0);
	auto rowFor = [&](int idx) { return (idx >= 0 && idx < (int)rowOf.size()) ? rowOf[(size_t)idx] : lastRow; };

	const int row = rowFor(st.caretIdx);
	const long s = view->SendScintilla(SCI_POSITIONFROMLINE, (unsigned long)row, 0L);
	const long e = view->SendScintilla(SCI_GETLINEENDPOSITION, (unsigned long)row, 0L);
	const long col = (st.caretIdx < (int)rowOf.size()) ? std::min<long>(st.caretCol, e - s) : 0L;
	view->SendScintilla(SCI_SETEMPTYSELECTION, (unsigned long)(s + col), 0L);
}

// ---- Пересравнить и применить ---------------------------------------------------------------

void CompareWindow::recompare()
{
	if (m_building || !m_recompute)
		return;
	m_recompTimer->stop();

	const QStringList l = realLines(m_left);
	const QStringList r = realLines(m_right);

	Alignment al;
	if (!m_recompute(l, r, al))
		return;

	// Положение курсора и прокрутки запоминаем по «настоящим» строкам, а не по рядам.
	const bool rightActive = m_right->hasFocus();
	const PaneState stL = captureState(m_left);
	const PaneState stR = captureState(m_right);
	const PaneState& act = rightActive ? stR : stL;

	m_leftLines = l;
	m_rightLines = r;
	rebuild(al);

	m_building = true;
	restoreState(m_left, stL, m_rowOfA);
	restoreState(m_right, stR, m_rowOfB);

	const std::vector<int>& actRows = rightActive ? m_rowOfB : m_rowOfA;
	const int lastRow = std::max<int>((int)m_al.rows.size() - 1, 0);
	const int firstRow = (act.firstIdx >= 0 && act.firstIdx < (int)actRows.size()) ? actRows[(size_t)act.firstIdx] : lastRow;
	m_left->SendScintilla(SCI_SETFIRSTVISIBLELINE, (unsigned long)firstRow, 0L);
	m_right->SendScintilla(SCI_SETFIRSTVISIBLELINE, (unsigned long)firstRow, 0L);
	m_building = false;
}

void CompareWindow::applyChanges()
{
	if (!m_apply)
		return;

	if (m_dirtyLeft && m_leftEditable && m_apply(true, realLines(m_left)))
		m_dirtyLeft = false;
	if (m_dirtyRight && m_rightEditable && m_apply(false, realLines(m_right)))
		m_dirtyRight = false;

	updateStatus();
}

void CompareWindow::closeEvent(QCloseEvent* e)
{
	m_recompTimer->stop();

	if (m_dirtyLeft || m_dirtyRight)
	{
		const QMessageBox::StandardButton b = QMessageBox::question(this, tr("ComparePlus"),
			tr("Apply changes to the documents before closing?"),
			QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel, QMessageBox::Yes);

		if (b == QMessageBox::Cancel)
		{
			e->ignore();
			return;
		}
		if (b == QMessageBox::Yes)
		{
			applyChanges();
			if (m_dirtyLeft || m_dirtyRight)
			{
				e->ignore(); // не удалось записать — окно остаётся, правки не пропадают
				return;
			}
		}
	}
	e->accept();
}

// ---- Навигация ----------------------------------------------------------------------------

int CompareWindow::currentRow() const
{
	if (m_left == nullptr)
		return 0;
	const long pos = m_left->SendScintilla(SCI_GETCURRENTPOS, 0UL, 0L);
	return (int)m_left->SendScintilla(SCI_LINEFROMPOSITION, (unsigned long)pos, 0L);
}

// Показывает ряд в обеих панелях (курсор + прокрутка так, чтобы ряд был в верхней трети окна).
void CompareWindow::showRow(int row)
{
	for (QsciScintilla* v : { m_left, m_right })
	{
		if (v == nullptr)
			continue;
		v->SendScintilla(SCI_GOTOLINE, (unsigned long)row, 0L);
		const long onScreen = v->SendScintilla(SCI_LINESONSCREEN, 0UL, 0L);
		v->SendScintilla(SCI_SETFIRSTVISIBLELINE, (unsigned long)std::max<long>(row - onScreen / 3, 0), 0L);
	}
}

void CompareWindow::navigate(bool forward)
{
	if (m_blockStarts.empty())
		return;

	const int n = (int)m_blockStarts.size();

	if (m_curBlock < 0 || m_curBlock >= n)
	{
		// Первый переход: от текущей строки.
		const int row = currentRow();
		int found = -1;
		if (forward)
		{
			for (int i = 0; i < n; ++i)
			{
				if ((int)m_blockStarts[(size_t)i] > row) { found = i; break; }
			}
			if (found < 0) found = 0;
		}
		else
		{
			for (int i = n - 1; i >= 0; --i)
			{
				if ((int)m_blockStarts[(size_t)i] < row) { found = i; break; }
			}
			if (found < 0) found = n - 1;
		}
		m_curBlock = found;
	}
	else
	{
		m_curBlock = forward ? (m_curBlock + 1) % n : (m_curBlock + n - 1) % n;
	}

	showRow((int)m_blockStarts[(size_t)m_curBlock]);
	updateStatus();
}

void CompareWindow::updateStatus()
{
	QString s;
	if (m_blockStarts.empty())
		s = tr("No differences");
	else if (m_curBlock < 0)
		s = tr("Differences: %1").arg(m_blockStarts.size());
	else
		s = tr("Difference %1 of %2").arg(m_curBlock + 1).arg(m_blockStarts.size());

	const bool dirty = m_dirtyLeft || m_dirtyRight;
	if (dirty)
		s += tr(" | modified");
	m_status->setText(s);
	m_applyBtn->setEnabled(dirty);
}
