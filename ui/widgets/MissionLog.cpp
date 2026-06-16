#include "MissionLog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDateTime>
#include <QBrush>
#include <QColor>
#include <QMenu>
#include <QApplication>
#include <QClipboard>

MissionLog::MissionLog(QWidget *parent)
    : QWidget(parent)
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    m_list = new QListWidget(this);
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    mainLayout->addWidget(m_list);

    auto *bottomBar = new QHBoxLayout;
    m_autoScroll = new QCheckBox("Auto-scroll", this);
    m_autoScroll->setChecked(true);
    m_clearBtn = new QPushButton("Clear", this);
    bottomBar->addWidget(m_autoScroll);
    bottomBar->addStretch();
    bottomBar->addWidget(m_clearBtn);
    mainLayout->addLayout(bottomBar);

    connect(m_clearBtn, &QPushButton::clicked, m_list, &QListWidget::clear);
    connect(m_list, &QListWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
        QMenu menu;
        QAction *copyAction = menu.addAction("Copy selected");
        connect(copyAction, &QAction::triggered, this, [this]() {
            auto *item = m_list->currentItem();
            if (item)
                QApplication::clipboard()->setText(item->text());
        });
        menu.exec(m_list->mapToGlobal(pos));
    });
}

void MissionLog::onNewEvent(const QString &level, const QString &message)
{
    QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss");
    QString text = QString("[%1] %2: %3").arg(timestamp, level, message);

    auto *item = new QListWidgetItem(text, m_list);

    if (level == "ERROR" || level == "CRITICAL") {
        item->setForeground(QBrush(QColor(200, 40, 40)));
        if (level == "CRITICAL") {
            QFont f = item->font();
            f.setBold(true);
            item->setFont(f);
        }
    } else if (level == "WARNING") {
        item->setForeground(QBrush(QColor(180, 140, 20)));
    } else {
        item->setForeground(QBrush(QColor(0, 0, 0)));
    }

    if (m_list->count() > MAX_LOG_ENTRIES)
        delete m_list->takeItem(0);

    if (m_autoScroll->isChecked())
        m_list->scrollToBottom();
}
