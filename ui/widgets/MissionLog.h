#pragma once
#include <QWidget>
#include <QListWidget>
#include <QPushButton>
#include <QCheckBox>
#include <QString>

class MissionLog : public QWidget {
    Q_OBJECT
public:
    explicit MissionLog(QWidget *parent = nullptr);

public slots:
    void onNewEvent(const QString &level, const QString &message);

private:
    QListWidget *m_list = nullptr;
    QCheckBox *m_autoScroll = nullptr;
    QPushButton *m_clearBtn = nullptr;

    static constexpr int MAX_LOG_ENTRIES = 10000;
};
