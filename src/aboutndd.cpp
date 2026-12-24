#include "aboutndd.h"

#include <QHeaderView>
#include <QPixmap>
#include <QPushButton>
#include <QTableWidgetItem>

#include "Qsci/qsciglobal.h"

AboutNdd::AboutNdd(QWidget *parent)
	: QDialog(parent)
{
	ui.setupUi(this);

	QPixmap icon(QStringLiteral(":/icons/ndd.png"));
	ui.nddIcon->setPixmap(icon.scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));

	QFont titleFont = ui.nddTitle->font();
	titleFont.setBold(true);
	titleFont.setPointSizeF(titleFont.pointSizeF() + 2);
	ui.nddTitle->setFont(titleFont);

	// 隐藏最大化、最小化按钮
	setWindowFlags(windowFlags() & ~Qt::WindowMinMaxButtonsHint);

	// Собственные переводы Qt (qtbase_*.qm) не загружаются, поэтому текст
	// стандартной кнопки переводим вручную.
	ui.buttonBox->button(QDialogButtonBox::Close)->setText(tr("Close"));
	connect(ui.buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

	ui.componentsTable->setHorizontalHeaderLabels({tr("Component"), tr("Version")});
	ui.componentsTable->verticalHeader()->hide();
	ui.componentsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
	ui.componentsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);

	// Версии вендоренных компонентов без собственных макросов версии:
	// Scintilla и Boost — по комментарию в scintilla/boostregex/BoostRegExSearch.cpp,
	// uchardet — по src/uchardet/CMakeLists.txt.
	const QVector<QPair<QString, QString>> components = {
		{QStringLiteral("Qt"), QString::fromLatin1(qVersion())},
		{QStringLiteral("QScintilla"), QString::fromLatin1(QSCINTILLA_VERSION_STR)},
		{QStringLiteral("Scintilla"), QStringLiteral("4.1.4")},
		{QStringLiteral("uchardet"), QStringLiteral("0.0.8")},
		{QStringLiteral("Boost.Regex"), QStringLiteral("1.70")},
	};
	ui.componentsTable->setRowCount(components.size());
	for (int i = 0; i < components.size(); ++i)
	{
		ui.componentsTable->setItem(i, 0, new QTableWidgetItem(components[i].first));
		ui.componentsTable->setItem(i, 1, new QTableWidgetItem(components[i].second));
	}
}

AboutNdd::~AboutNdd()
{}

void AboutNdd::appendText(QString text)
{
	if (ui.nddTitle->text().isEmpty())
	{
		ui.nddTitle->setText(text);
		return;
	}

	const QString cur = ui.nddMsgText->text();
	ui.nddMsgText->setText(cur.isEmpty() ? text : cur + QStringLiteral("<br>") + text);
}
