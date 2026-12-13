#pragma once
#include <QPair>
#include <QString>
#include <QVector>
#include <QWidget>

// Horizontal bar chart comparing the page faults of every algorithm.
class CompareWidget : public QWidget
{
    Q_OBJECT
public:
    explicit CompareWidget(QWidget *parent = nullptr);
    void setData(const QVector<QPair<QString, int>> &items, int selected, int total);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QVector<QPair<QString, int>> m_items;
    int m_selected = 0;
    int m_total = 1;
};
