#include "ConnectionDialog.h"
#include <QSerialPortInfo>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QDialogButtonBox>

static const qint32 BAUD_RATES[] = {
    9600, 19200, 38400, 57600, 115200
};

ConnectionDialog::ConnectionDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Serial Connection");
    setMinimumWidth(350);

    auto *mainLayout = new QVBoxLayout(this);

    auto *formLayout = new QFormLayout;

    m_portCombo = new QComboBox(this);
    refreshPorts();
    formLayout->addRow("Port:", m_portCombo);

    m_baudCombo = new QComboBox(this);
    for (qint32 rate : BAUD_RATES)
        m_baudCombo->addItem(QString::number(rate), rate);
    m_baudCombo->setCurrentIndex(4);
    formLayout->addRow("Baud rate:", m_baudCombo);

    m_refreshBtn = new QPushButton("Refresh", this);
    formLayout->addRow("", m_refreshBtn);

    mainLayout->addLayout(formLayout);

    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    m_connectBtn = new QPushButton("Connect", this);
    m_cancelBtn = new QPushButton("Cancel", this);
    buttonLayout->addWidget(m_connectBtn);
    buttonLayout->addWidget(m_cancelBtn);
    mainLayout->addLayout(buttonLayout);

    connect(m_refreshBtn, &QPushButton::clicked, this, &ConnectionDialog::refreshPorts);
    connect(m_connectBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

QString ConnectionDialog::selectedPort() const
{
    return m_portCombo->currentText();
}

qint32 ConnectionDialog::selectedBaudRate() const
{
    return m_baudCombo->currentData().toInt();
}

void ConnectionDialog::setLastPort(const QString &port)
{
    int idx = m_portCombo->findText(port);
    if (idx >= 0)
        m_portCombo->setCurrentIndex(idx);
}

void ConnectionDialog::setLastBaudRate(qint32 baud)
{
    int idx = m_baudCombo->findData(baud);
    if (idx >= 0)
        m_baudCombo->setCurrentIndex(idx);
}

void ConnectionDialog::refreshPorts()
{
    m_portCombo->clear();
    const auto ports = QSerialPortInfo::availablePorts();
    for (const auto &port : ports)
        m_portCombo->addItem(port.portName());
    if (m_portCombo->count() == 0)
        m_portCombo->addItem("(no ports available)");
}
