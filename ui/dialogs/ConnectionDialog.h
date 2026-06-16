#pragma once
#include <QDialog>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>

class ConnectionDialog : public QDialog {
    Q_OBJECT
public:
    explicit ConnectionDialog(QWidget *parent = nullptr);

    [[nodiscard]] QString selectedPort() const;
    [[nodiscard]] qint32 selectedBaudRate() const;

    void setLastPort(const QString &port);
    void setLastBaudRate(qint32 baud);

private:
    void refreshPorts();

    QComboBox *m_portCombo = nullptr;
    QComboBox *m_baudCombo = nullptr;
    QPushButton *m_refreshBtn = nullptr;
    QPushButton *m_connectBtn = nullptr;
    QPushButton *m_cancelBtn = nullptr;
};
