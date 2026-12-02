#ifndef HEIGHTCHART_H
#define HEIGHTCHART_H

#include <QWidget>
#include <QVector>
#include <QPointF>

class HeightChart : public QWidget {
    Q_OBJECT
public:
    explicit HeightChart(QWidget *parent = nullptr);

    // Добавить точку (высота, флаг ошибки)
    void addPoint(double altitude, bool isError);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    struct DataPoint {
        double alt;
        bool isError;
    };
    QVector<DataPoint> m_data;
    const int MAX_POINTS = 300; // 30 секунд при 10 Гц
};

#endif
