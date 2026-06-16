#pragma once
#include <QObject>
#include <QSerialPort>
#include <QByteArray>
#include <QTimer>

class SerialLink : public QObject {
    Q_OBJECT
public:
    explicit SerialLink(QObject *parent = nullptr);
    ~SerialLink() override;

    bool connectToPort(const QString &portName, qint32 baudRate);
    void disconnectFromPort();
    [[nodiscard]] bool isConnected() const;
    void sendCommand(const QString &cmd);

signals:
    void rawPacketReceived(const QByteArray &line);
    void connectionStatusChanged(bool connected);
    void errorOccurred(const QString &msg);
    void linkStale();

private slots:
    void onReadyRead();
    void onErrorOccurred(QSerialPort::SerialPortError error);
    void onWatchdogTimeout();

private:
    QSerialPort *m_serial = nullptr;
    QByteArray m_buffer;
    QTimer *m_watchdog = nullptr;

    static constexpr int WATCHDOG_MS = 30000;
};
