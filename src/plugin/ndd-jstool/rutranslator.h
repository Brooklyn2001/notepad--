// Русский перевод интерфейса плагина без .qm-файлов: строки лежат в таблице.
// Переводчик ставится, только если главное окно сейчас работает по-русски; при смене языка главное окно
// заново загружает плагины, поэтому ensureRuTranslator() вызывается при каждой загрузке.
// Контекст не учитывается: строки уникальны в пределах плагина (подходит и для строк из .ui-файлов).
#pragma once

#include <QByteArray>
#include <QCoreApplication>
#include <QHash>
#include <QString>
#include <QTranslator>

struct RuEntry
{
	const char* en;
	const char* ru;
};

class RuTranslator : public QTranslator
{
public:
	RuTranslator(const RuEntry* items, size_t count)
	{
		for (size_t i = 0; i < count; ++i)
			m_table.insert(QByteArray(items[i].en), QString::fromUtf8(items[i].ru));
	}

	QString translate(const char* /*context*/, const char* sourceText, const char* /*disambiguation*/ = nullptr, int /*n*/ = -1) const override
	{
		return m_table.value(QByteArray(sourceText));
	}

	bool isEmpty() const override { return false; }

private:
	QHash<QByteArray, QString> m_table;
};

template <size_t N>
inline void ensureRuTranslator(const RuEntry (&items)[N])
{
	static RuTranslator* s_tr = nullptr;

	// Русский ли интерфейс: строка «Plugin Manager» главного окна переведена на русский.
	const bool russian = QCoreApplication::translate("CCNotePad", "Plugin Manager") == QString::fromUtf8("Менеджер плагинов");

	if (russian && s_tr == nullptr)
	{
		s_tr = new RuTranslator(items, N);
		QCoreApplication::installTranslator(s_tr);
	}
	else if (!russian && s_tr != nullptr)
	{
		QCoreApplication::removeTranslator(s_tr);
		delete s_tr;
		s_tr = nullptr;
	}
}
