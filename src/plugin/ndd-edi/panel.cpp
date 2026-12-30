#include "panel.h"

#include <QTableWidget>
#include <QTreeWidget>
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QHeaderView>
#include <QCoreApplication>

// Описание служебных сегментов EDIFACT/X12: в справочнике NppEdiAnalyzer.db
// описаний сегментов нет (только элементы и компоненты), поэтому короткий
// список заголовков задан здесь.
static QString segmentTitle(const EdiDocSegment &seg)
{
    const QString &tag = seg.tag;
    QString desc;

    if (tag == QLatin1String("UNB")) desc = QCoreApplication::translate("EdiPanel", "Interchange header");
    else if (tag == QLatin1String("UNG")) desc = QCoreApplication::translate("EdiPanel", "Functional group header");
    else if (tag == QLatin1String("UNH")) desc = QCoreApplication::translate("EdiPanel", "Message header");
    else if (tag == QLatin1String("UNT")) desc = QCoreApplication::translate("EdiPanel", "Message trailer");
    else if (tag == QLatin1String("UNE")) desc = QCoreApplication::translate("EdiPanel", "Functional group trailer");
    else if (tag == QLatin1String("UNZ")) desc = QCoreApplication::translate("EdiPanel", "Interchange trailer");
    else if (tag == QLatin1String("BGM")) desc = QCoreApplication::translate("EdiPanel", "Beginning of message");
    else if (tag == QLatin1String("DTM")) desc = QCoreApplication::translate("EdiPanel", "Date/time");
    else if (tag == QLatin1String("NAD")) desc = QCoreApplication::translate("EdiPanel", "Name and address");
    else if (tag == QLatin1String("LIN")) desc = QCoreApplication::translate("EdiPanel", "Line item");
    else if (tag == QLatin1String("UNS")) desc = QCoreApplication::translate("EdiPanel", "Section control");
    else if (tag == QLatin1String("CNT")) desc = QCoreApplication::translate("EdiPanel", "Control total");
    else if (tag == QLatin1String("ISA")) desc = QCoreApplication::translate("EdiPanel", "Interchange control header");
    else if (tag == QLatin1String("GS"))  desc = QCoreApplication::translate("EdiPanel", "Functional group header");
    else if (tag == QLatin1String("ST"))  desc = QCoreApplication::translate("EdiPanel", "Transaction set header");
    else if (tag == QLatin1String("SE"))  desc = QCoreApplication::translate("EdiPanel", "Transaction set trailer");
    else if (tag == QLatin1String("GE"))  desc = QCoreApplication::translate("EdiPanel", "Functional group trailer");
    else if (tag == QLatin1String("IEA")) desc = QCoreApplication::translate("EdiPanel", "Interchange control trailer");

    QString title = desc.isEmpty() ? tag : tag + QLatin1String(" - ") + desc;
    if (!seg.preview.isEmpty())
        title += QLatin1String("  [") + seg.preview + QLatin1Char(']');
    return title;
}

EdiPanel::EdiPanel(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);

    auto *bar = new QHBoxLayout;
    bar->addWidget(new QLabel(tr("Document structure"), this));
    bar->addStretch();
    auto *refreshBtn = new QPushButton(tr("Refresh"), this);
    refreshBtn->setToolTip(tr("Rebuild the structure from the current document text"));
    bar->addWidget(refreshBtn);
    layout->addLayout(bar);

    auto *splitter = new QSplitter(Qt::Vertical, this);

    // Дерево структуры всего документа.
    m_tree = new QTreeWidget(splitter);
    m_tree->setHeaderHidden(true);
    m_tree->setUniformRowHeights(true);
    m_tree->setAnimated(false);

    // Детали разобранного сегмента (как в оригинальном listview).
    auto *detail = new QWidget(splitter);
    auto *detailLayout = new QVBoxLayout(detail);
    detailLayout->setContentsMargins(0, 0, 0, 0);

    m_segmentName = new QLabel(tr("Segment"), detail);
    detailLayout->addWidget(m_segmentName);

    m_table = new QTableWidget(0, 3, detail);
    m_table->setHorizontalHeaderLabels({tr("Value"), tr("Element"), tr("Component")});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    detailLayout->addWidget(m_table);

    m_showEmpty = new QCheckBox(tr("Show empty values"), detail);
    detailLayout->addWidget(m_showEmpty);

    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    layout->addWidget(splitter, 1);

    connect(refreshBtn, &QPushButton::clicked, this, &EdiPanel::refreshRequested);
    connect(m_tree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *item, int) {
        emit segmentActivated(item->data(0, Qt::UserRole).toInt(),
                              item->data(0, Qt::UserRole + 1).toInt());
    });
    connect(m_tree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *item, int) {
        emit segmentAnalyzeRequested(item->data(0, Qt::UserRole).toInt(),
                                     item->data(0, Qt::UserRole + 1).toInt());
    });
}

void EdiPanel::clear()
{
    m_table->setRowCount(0);
    m_segmentName->setText(tr("Segment"));
}

void EdiPanel::showSegment(const EdiSegment &seg)
{
    clear();

    m_segmentName->setText(seg.tag + QLatin1Char(' ') + seg.description);

    int row = 0;
    const bool showEmpty = m_showEmpty->isChecked();

    // Колонки: 0=Value, 1=Element, 2=Component (как в оригинальном listview).
    for (const EdiElement &el : seg.elements)
    {
        if (!el.value.isNull() || showEmpty)
        {
            m_table->insertRow(row);
            m_table->setItem(row, 0, new QTableWidgetItem(el.value));
            m_table->setItem(row, 1, new QTableWidgetItem(el.description));
            m_table->setItem(row, 2, new QTableWidgetItem(QString()));
            ++row;
        }

        for (const EdiComponent &comp : el.components)
        {
            if (!comp.value.isEmpty() || showEmpty)
            {
                m_table->insertRow(row);
                m_table->setItem(row, 0, new QTableWidgetItem(comp.value));
                m_table->setItem(row, 1, new QTableWidgetItem(QString()));
                m_table->setItem(row, 2, new QTableWidgetItem(comp.description));
                ++row;
            }
        }
    }
}

void EdiPanel::showStructure(const QList<EdiDocSegment> &segs)
{
    m_tree->clear();

    // Вложенность по конвертам EDIFACT (UNB/UNG/UNH) и X12 (ISA/GS/ST).
    // Сегмент-заголовок конверта сам становится узлом-контейнером для вложенных.
    QTreeWidgetItem *interchange = nullptr;
    QTreeWidgetItem *group = nullptr;
    QTreeWidgetItem *message = nullptr;

    for (const EdiDocSegment &seg : segs)
    {
        const QString &tag = seg.tag;

        const bool opensInterchange = (tag == QLatin1String("UNB") || tag == QLatin1String("ISA"));
        const bool opensGroup = (tag == QLatin1String("UNG") || tag == QLatin1String("GS"));
        const bool opensMessage = (tag == QLatin1String("UNH") || tag == QLatin1String("ST"));
        const bool closesMessage = (tag == QLatin1String("UNT") || tag == QLatin1String("SE"));
        const bool closesGroup = (tag == QLatin1String("UNE") || tag == QLatin1String("GE"));
        const bool closesInterchange = (tag == QLatin1String("UNZ") || tag == QLatin1String("IEA"));

        if (opensInterchange)
        {
            interchange = nullptr;
            group = nullptr;
            message = nullptr;
        }
        else if (opensGroup)
        {
            group = nullptr;
            message = nullptr;
        }
        else if (opensMessage)
        {
            message = nullptr;
        }

        QTreeWidgetItem *parent = message ? message : group ? group : interchange;
        auto *item = new QTreeWidgetItem(parent ? parent : m_tree->invisibleRootItem());
        item->setText(0, segmentTitle(seg));
        item->setToolTip(0, tr("Line %1").arg(seg.line + 1));
        item->setData(0, Qt::UserRole, seg.pos);
        item->setData(0, Qt::UserRole + 1, seg.line);

        if (opensInterchange)
            interchange = item;
        else if (opensGroup)
            group = item;
        else if (opensMessage)
            message = item;
        else if (closesMessage)
            message = nullptr;
        else if (closesGroup)
            group = nullptr;
        else if (closesInterchange)
            interchange = nullptr;
    }

    // Небольшие документы раскрываем целиком, большие — только до уровня сообщений.
    if (segs.size() <= 200)
        m_tree->expandAll();
    else
        m_tree->expandToDepth(1);
}
