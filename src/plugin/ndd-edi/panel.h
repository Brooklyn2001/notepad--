#pragma once

#include <QWidget>
#include "edianalyzer.h"

class QTableWidget;
class QTreeWidget;
class QCheckBox;
class QLabel;

// Панель "Structure View": дерево структуры всего документа (обмен -> группа ->
// сообщение -> сегменты) и таблица Value / Element / Component разобранного
// сегмента (аналог listview frmGoToLine в оригинале).
class EdiPanel : public QWidget
{
    Q_OBJECT
public:
    explicit EdiPanel(QWidget *parent = nullptr);

    // Очистить и заполнить таблицу данными сегмента.
    void showSegment(const EdiSegment &seg);

    // Перестроить дерево структуры документа.
    void showStructure(const QList<EdiDocSegment> &segs);

    void clear();

signals:
    // Одиночный клик по узлу сегмента: перейти к нему в редакторе.
    void segmentActivated(int pos, int line);
    // Двойной клик по узлу сегмента: разобрать сегмент в таблице.
    void segmentAnalyzeRequested(int pos, int line);
    // Кнопка "Обновить": перестроить структуру по текущему тексту.
    void refreshRequested();

private:
    QTreeWidget *m_tree = nullptr;
    QTableWidget *m_table = nullptr;
    QCheckBox *m_showEmpty = nullptr;
    QLabel *m_segmentName = nullptr;
};
