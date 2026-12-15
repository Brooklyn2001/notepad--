#ifndef COMPAREWINDOW_H
#define COMPAREWINDOW_H

#include <functional>
#include <vector>

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QWidget>

#include "alignment.h"
#include "intraline.h"

class QCheckBox;
class QCloseEvent;
class QLabel;
class QPushButton;
class QTimer;
class QsciScintilla;

// Окно «две панели рядом»: слева текущий документ, справа эталон.
// Тексты в панелях — копии, выровненные пустыми строками-заполнителями (они помечены маркером MK_FILLER),
// поэтому синхронная прокрутка — это одинаковая первая видимая строка в обеих панелях.
// Панели можно редактировать; «Применить» переносит текст обратно в документы NDD (без заполнителей),
// «Пересравнить» заново строит выравнивание по текущему тексту панелей.
class CompareWindow : public QWidget
{
	Q_OBJECT
public:
	// Пересчёт выравнивания по строкам панелей (учитывает текущие опции игнорирования).
	using RecomputeFn = std::function<bool(const QStringList& left, const QStringList& right, Alignment& out)>;
	// Запись строк панели обратно в документ NDD; false — документ недоступен или только для чтения.
	using ApplyFn = std::function<bool(bool left, const QStringList& lines)>;

	explicit CompareWindow(QWidget* parent);

	// leftSrc/rightSrc — редакторы NDD, откуда копируются шрифт, цвета, масштаб и раскраска синтаксиса
	// (rightSrc может быть nullptr, если эталон — файл). *Editable — можно ли править панель.
	void setContent(const QString& leftTitle, const QStringList& leftLines,
	                const QString& rightTitle, const QStringList& rightLines,
	                const Alignment& alignment, QsciScintilla* leftSrc, QsciScintilla* rightSrc,
	                bool leftEditable, bool rightEditable);

	void setCallbacks(RecomputeFn recompute, ApplyFn apply);
	void setIntralineIgnoreCase(bool on) { m_intraIgnoreCase = on; }

	size_t blockCount() const { return m_blockStarts.size(); }
	void navigate(bool forward);

protected:
	void closeEvent(QCloseEvent* e) override;

private slots:
	void recompare();
	void applyChanges();

private:
	struct PaneState
	{
		int caretIdx = 0;
		long caretCol = 0;
		int firstIdx = 0;
	};

	QsciScintilla* createView(QsciScintilla* styleSrc);
	bool setupHighlighting(QsciScintilla* view, QsciScintilla* styleSrc);
	void collectStyles(QsciScintilla* src);

	void rebuild(const Alignment& al);
	void fillView(QsciScintilla* view, const QStringList& lines, bool left, bool editable);
	void applyIntraline();
	void markRanges(QsciScintilla* view, int row, const QString& text, const std::vector<IntraRange>& ranges);

	QStringList realLines(QsciScintilla* view) const;
	bool isFillerLine(QsciScintilla* view, int line) const;
	int realIndexOfRow(QsciScintilla* view, int row) const;
	PaneState captureState(QsciScintilla* view) const;
	void restoreState(QsciScintilla* view, const PaneState& st, const std::vector<int>& rowOf);

	void syncFrom(QsciScintilla* src, QsciScintilla* dst);
	void showRow(int row);
	int currentRow() const;
	void updateStatus();
	void onPaneEdited(bool left);

	QsciScintilla* m_left = nullptr;
	QsciScintilla* m_right = nullptr;
	QLabel* m_leftTitle = nullptr;
	QLabel* m_rightTitle = nullptr;
	QLabel* m_status = nullptr;
	QPushButton* m_prevBtn = nullptr;
	QPushButton* m_nextBtn = nullptr;
	QPushButton* m_recompareBtn = nullptr;
	QPushButton* m_applyBtn = nullptr;
	QCheckBox* m_syncCheck = nullptr;
	QCheckBox* m_autoCheck = nullptr;
	QTimer* m_recompTimer = nullptr;

	QStringList m_leftLines;
	QStringList m_rightLines;
	Alignment m_al;
	std::vector<int> m_rowOfA; // индекс строки левого текста -> ряд
	std::vector<int> m_rowOfB;
	std::vector<size_t> m_blockStarts;
	int m_curBlock = -1;

	// Раскраска синтаксиса: если лексер редактора-источника удалось подключить, панель красит себя сама;
	// иначе стили копируются «снимком» построчно (ключ — текст строки).
	bool m_needSnapshot = false;
	QHash<QString, QByteArray> m_styleMap;

	RecomputeFn m_recompute;
	ApplyFn m_apply;

	bool m_leftEditable = false;
	bool m_rightEditable = false;
	bool m_dirtyLeft = false;
	bool m_dirtyRight = false;
	bool m_intraIgnoreCase = false;
	bool m_syncing = false;
	bool m_building = false;
};

#endif // COMPAREWINDOW_H
