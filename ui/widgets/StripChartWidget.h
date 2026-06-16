#pragma once
#include <QWidget>
#include <QVector>
#include <QColor>
#include <QString>
#include <QLabel>
#include <QVBoxLayout>

class StripChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit StripChartWidget(const QString &title, const QString &unit,
                              int maxSamples = 120, QWidget *parent = nullptr);

    void addSample(double value);
    void clear();
    void setYRange(double min, double max);
    void autoRange();

protected:
    void paintEvent(QPaintEvent *event) override;
    QSize minimumSizeHint() const override { return QSize(120, 80); }
    QSize sizeHint() const override { return QSize(200, 140); }

private:
    QString m_title;
    QString m_unit;
    int m_maxSamples;
    double m_rangeMin = 0.0, m_rangeMax = 100.0;
    bool m_fixedRange = false;
    QVector<double> m_data;
    void computeAutoRange();
};
