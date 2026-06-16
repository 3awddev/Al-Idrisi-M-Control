#include "SerialLink.h"
#include <QSerialPortInfo>

SerialLink::SerialLink(QObject *parent)
    : QObject(parent)
    , m_serial(new QSerialPort(this))
    , m_watchdog(new QTimer(this))
{
    m_watchdog->setInterval(WATCHDOG_MS);
    m_watchdog->setSingleShot(true);

    connect(m_serial, &QSerialPort::readyRead, this, &SerialLink::onReadyRead);
    connect(m_serial, &QSerialPort::errorOccurred, this, &SerialLink::onErrorOccurred);
    connect(m_watchdog, &QTimer::timeout, this, &SerialLink::onWatchdogTimeout);
}

SerialLink::~SerialLink()
{
    disconnectFromPort();
}

bool SerialLink::connectToPort(const QString &portName, qint32 baudRate)
{
    if (m_serial->isOpen())
        disconnectFromPort();

    m_serial->setPortName(portName);
    m_serial->setBaudRate(baudRate);
    m_serial->setDataBits(QSerialPort::Data8);
    m_serial->setParity(QSerialPort::NoParity);
    m_serial->setStopBits(QSerialPort::OneStop);
    m_serial->setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serial->open(QIODevice::ReadWrite)) {
        emit errorOccurred("Failed to open port: " + m_serial->errorString());
        return false;
    }

    m_buffer.clear();
    m_watchdog->start();
    emit connectionStatusChanged(true);
    return true;
}

void SerialLink::disconnectFromPort()
{
    m_watchdog->stop();
    if (m_serial->isOpen())
        m_serial->close();
    m_buffer.clear();
    emit connectionStatusChanged(false);
}

bool SerialLink::isConnected() const
{
    return m_serial->isOpen();
}

void SerialLink::sendCommand(const QString &cmd)
{
    if (!m_serial->isOpen()) return;
    QByteArray payload = cmd.toUtf8() + "\n";
    m_serial->write(payload);
}

void SerialLink::onReadyRead()
{
    m_buffer.append(m_serial->readAll());

    int newlineIdx;
    while ((newlineIdx = m_buffer.indexOf('\n')) >= 0) {
        QByteArray line = m_buffer.left(newlineIdx);
        if (line.endsWith('\r'))
            line.chop(1);
        m_buffer.remove(0, newlineIdx + 1);

        if (!line.isEmpty()) {
            m_watchdog->start();
            emit rawPacketReceived(line);
        }
    }

    if (m_buffer.size() > 4096)
        m_buffer.clear();
}

void SerialLink::onErrorOccurred(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError)
        return;
    emit errorOccurred("Serial error: " + m_serial->errorString());
    if (error == QSerialPort::ResourceError) {
        disconnectFromPort();
    }
}

void SerialLink::onWatchdogTimeout()
{
    emit linkStale();
}
