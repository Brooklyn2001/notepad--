/* ndd-compareplus — адаптация диф-ядра ComparePlus (pnedev) под NDD.
 * Диф-ядро (diff.h/diff_types.h/histogram_diff.h/myers_diff.h) взято из
 * ComparePlus (C) Pavel Nedev <pg.nedev@gmail.com>, лицензия GPL-3.0.
 * NDD-обёртка: сравнение текущего документа с файлом по строкам,
 * маркеры + навигация prev/next через QsciScintilla.
 */

#include <QObject>
#include <QString>
#include <QMenu>
#include <QAction>
#include <QCoreApplication>
#include <QHash>
#include <QTranslator>
#include <functional>
#include <qsciscintilla.h>
#include <pluginGl.h>
#include "compareimpl.h"

#if defined(Q_OS_WIN)
#include <Windows.h>
#endif

#define NDD_EXPORTDLL

#if defined(Q_OS_WIN)
#if defined(NDD_EXPORTDLL)
#define NDD_EXPORT __declspec(dllexport)
#else
#define NDD_EXPORT __declspec(dllimport)
#endif
#else
#define NDD_EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

NDD_EXPORT bool NDD_PROC_IDENTIFY(NDD_PROC_DATA* pProcData);
NDD_EXPORT int NDD_PROC_MAIN(QWidget* pNotepad, const QString& strFileName, std::function<QsciScintilla*(QWidget*)> getCurEdit, std::function<bool(QWidget*, int, void*)> pluginCallBack, NDD_PROC_DATA* procData);

#ifdef __cplusplus
}
#endif

// Сигнатуры колбэков должны ТОЧНО совпадать с теми, что передаёт главное окно (src/plugin.h):
// с первым аргументом QWidget* (окно). Со старой сигнатурой без аргумента вызов getCurEdit()
// всегда возвращал nullptr, и все пункты меню молча ничего не делали.
std::function<QsciScintilla*(QWidget*)> s_getCurEdit;
std::function<bool(QWidget*, int, void*)> s_invokeMainFun;

// ---- Перевод интерфейса плагина ------------------------------------------------------------
// Плагин не имеет собственных .qm: русские строки лежат в таблице ниже. Переводчик ставится,
// только если главное окно сейчас работает по-русски; при смене языка главное окно заново
// загружает плагины, и состояние обновляется (ensureTranslator() вызывается при каждой загрузке).
class RuTranslator : public QTranslator
{
public:
	RuTranslator()
	{
		const struct { const char* en; const char* ru; } items[] = {
			{ "File compare (diff core from pnedev/ComparePlus)", "Сравнение файлов (диф-ядро из pnedev/ComparePlus)" },
			{ "Compare with open document...", "Сравнить с открытым документом..." },
			{ "Compare with file...", "Сравнить с файлом..." },
			{ "Compare against last reference", "Сравнить с прежним эталоном" },
			{ "Next difference", "Следующее отличие" },
			{ "Previous difference", "Предыдущее отличие" },
			{ "Side-by-side view", "Две панели рядом" },
			{ "Ignore case", "Игнорировать регистр" },
			{ "Ignore leading/trailing spaces", "Игнорировать пробелы в начале и конце строки" },
			{ "Ignore all whitespace", "Игнорировать все пробельные символы" },
			{ "Clear compare markers", "Очистить результаты сравнения" },
			{ "Cannot open reference file:\n%1", "Не удалось открыть файл-эталон:\n%1" },
			{ "Compare failed.", "Сравнение не удалось." },
			{ "Open another text document to compare with.", "Откройте ещё один текстовый документ для сравнения." },
			{ "Compare the current document with:", "Сравнить текущий документ с:" },
			{ "Select reference file", "Выберите файл-эталон" },
			{ "No reference yet. Use \"Compare with open document...\" or \"Compare with file...\" first.",
			  "Эталон ещё не выбран. Сначала выполните «Сравнить с открытым документом...» или «Сравнить с файлом...»." },
			{ "No differences marked. Run a comparison first.", "Отличий не отмечено. Сначала выполните сравнение." },
			{ "Reached the end, continued from the first difference.", "Достигнут конец, переход к первому отличию." },
			{ "Reached the beginning, continued from the last difference.", "Достигнуто начало, переход к последнему отличию." },
			{ "%1: no differences.", "%1: отличий нет." },
			{ "%1: %2 differences (added lines: %3, missing lines: %4, changed lines: %5)",
			  "%1: отличий: %2 (добавлено строк: %3, отсутствует строк: %4, изменено строк: %5)" },
			{ "Current document", "Текущий документ" },
			{ "Previous", "Назад" },
			{ "Next", "Далее" },
			{ "Synchronized scrolling", "Синхронная прокрутка" },
			{ "ComparePlus: %1 <-> %2", "ComparePlus: %1 <-> %2" },
			{ "No differences", "Отличий нет" },
			{ "Differences: %1", "Отличий: %1" },
			{ "Difference %1 of %2", "Отличие %1 из %2" },
			{ "Recompare", "Пересравнить" },
			{ "Rebuild the comparison from the current text of both panes (F5)", "Заново построить сравнение по текущему тексту обеих панелей (F5)" },
			{ "Apply changes", "Применить правки" },
			{ "Write the edited text of the panes back to the documents", "Записать отредактированный текст панелей обратно в документы" },
			{ "Auto recompare", "Пересравнивать автоматически" },
			{ "Recompare after you stop typing. Resets the undo history of the panes.", "Пересравнивать, когда вы закончили печатать. Сбрасывает историю отмены в панелях." },
			{ "%1 (read-only)", "%1 (только чтение)" },
			{ " | modified", " | изменено" },
			{ "Apply changes to the documents before closing?", "Применить правки к документам перед закрытием?" },
			{ "ComparePlus", "ComparePlus" },
			{ "Cannot apply changes: the document was closed.", "Не удалось применить правки: документ закрыт." },
			{ "Cannot apply changes: the document is read-only.", "Не удалось применить правки: документ только для чтения." },
			{ "Changes applied to the document.", "Правки применены к документу." },
		};
		for (const auto& it : items)
			m_table.insert(QByteArray(it.en), QString::fromUtf8(it.ru));
	}

	// Контекст не учитываем: строки уникальны в пределах плагина.
	QString translate(const char* /*context*/, const char* sourceText, const char* /*disambiguation*/ = nullptr, int /*n*/ = -1) const override
	{
		return m_table.value(QByteArray(sourceText));
	}

	bool isEmpty() const override { return false; }

private:
	QHash<QByteArray, QString> m_table;
};

static RuTranslator* s_ruTranslator = nullptr;

static void ensureTranslator()
{
	// Русский ли интерфейс у главного окна: его строка «Plugin Manager» переведена на русский.
	const bool russian = QCoreApplication::translate("CCNotePad", "Plugin Manager") == QString::fromUtf8("Менеджер плагинов");

	if (russian && s_ruTranslator == nullptr)
	{
		s_ruTranslator = new RuTranslator();
		QCoreApplication::installTranslator(s_ruTranslator);
	}
	else if (!russian && s_ruTranslator != nullptr)
	{
		QCoreApplication::removeTranslator(s_ruTranslator);
		delete s_ruTranslator;
		s_ruTranslator = nullptr;
	}
}

bool NDD_PROC_IDENTIFY(NDD_PROC_DATA* pProcData)
{
	if (pProcData == nullptr)
		return false;

	ensureTranslator();

	pProcData->m_strPlugName = QObject::tr("ComparePlus");
	pProcData->m_strComment = QObject::tr("File compare (diff core from pnedev/ComparePlus)");
	pProcData->m_version = QString("v0.1-ndd");
	pProcData->m_auther = QString("comparePlus (pnedev) / ndd port");

	pProcData->m_menuType = 1;

	return true;
}

int NDD_PROC_MAIN(QWidget* pNotepad, const QString& /*strFileName*/,
		std::function<QsciScintilla*(QWidget*)> getCurEdit, std::function<bool(QWidget*, int, void*)> pluginCallBack,
		NDD_PROC_DATA* pProcData)
{
	if (pProcData == nullptr || pProcData->m_rootMenu == nullptr)
		return -1;

	s_getCurEdit = getCurEdit;
	s_invokeMainFun = pluginCallBack;

	ensureTranslator();

	QMenu* menu = pProcData->m_rootMenu;

	CompareImpl* pImpl = new CompareImpl(pNotepad, menu);
	pImpl->setObjectName("nddplg");

	menu->addAction(QObject::tr("Compare with open document..."), [=]() {
		pImpl->compareWithOpenDoc();
	});

	menu->addAction(QObject::tr("Compare with file..."), [=]() {
		pImpl->compareWithFile();
	});

	menu->addAction(QObject::tr("Compare against last reference"), [=]() {
		pImpl->compareWithLast();
	});

	menu->addSeparator();

	menu->addAction(QObject::tr("Next difference"), [=]() {
		pImpl->nextDiff();
	});

	menu->addAction(QObject::tr("Previous difference"), [=]() {
		pImpl->prevDiff();
	});

	menu->addSeparator();

	QAction* sideBySide = menu->addAction(QObject::tr("Side-by-side view"));
	sideBySide->setCheckable(true);
	sideBySide->setChecked(true); // совпадает со значением CompareImpl::m_sideBySide по умолчанию
	QObject::connect(sideBySide, &QAction::toggled, pImpl, &CompareImpl::setSideBySide);

	QAction* ignoreCase = menu->addAction(QObject::tr("Ignore case"));
	ignoreCase->setCheckable(true);
	QObject::connect(ignoreCase, &QAction::toggled, pImpl, &CompareImpl::setIgnoreCase);

	QAction* ignoreEdge = menu->addAction(QObject::tr("Ignore leading/trailing spaces"));
	ignoreEdge->setCheckable(true);
	QObject::connect(ignoreEdge, &QAction::toggled, pImpl, &CompareImpl::setIgnoreEdgeSpace);

	QAction* ignoreAll = menu->addAction(QObject::tr("Ignore all whitespace"));
	ignoreAll->setCheckable(true);
	QObject::connect(ignoreAll, &QAction::toggled, pImpl, &CompareImpl::setIgnoreAllSpace);

	menu->addSeparator();

	menu->addAction(QObject::tr("Clear compare markers"), [=]() {
		pImpl->clearMarkers();
	});

	return 0;
}

#ifdef WIN32
BOOL WINAPI DllMain(HINSTANCE /*hInst*/, DWORD /*fdwReason*/, LPVOID /*lpvReserved*/)
{
	return TRUE;
}
#endif
