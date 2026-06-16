#pragma once
#include <QObject>
#include <QString>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include "TelemetryData.h"

class MissionLogger : public QObject {
    Q_OBJECT
public:
    explicit MissionLogger(QObject *parent = nullptr);
    ~MissionLogger() override;

    void startAutoLog();
    void stopAutoLog();
    [[nodiscard]] bool exportCSV(const QString &filePath,
                                  const QVector<TelemetryFrame> &history);

signals:
    void newEvent(const QString &level, const QString &message);

public slots:
    void onFrameReady(const TelemetryFrame &frame);

private:
    void writeHeader(QTextStream &stream);
    void writeFrame(QTextStream &stream, const TelemetryFrame &frame);

    QFile m_autoFile;
    QTextStream m_autoStream;
    bool m_autoLogging = false;
};
