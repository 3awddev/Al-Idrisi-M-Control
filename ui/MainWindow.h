#pragma once
#include <QMainWindow>
#include <QDockWidget>
#include <QToolBar>
#include <QLabel>
#include <QSettings>
#include "core/TelemetryStore.h"
#include "core/PacketParser.h"
#include "core/MissionLogger.h"
#include "comms/SerialLink.h"
#include "widgets/TelemetryPanel.h"
#include "widgets/EnvironmentPanel.h"
#include "widgets/MapWidget.h"
#include "widgets/AttitudeWidget.h"
#include "widgets/MissionLog.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onConnect();
    void onDisconnect();
    void onFrameReady(const TelemetryFrame &frame);
    void onNewEvent(const QString &level, const QString &message);
    void onStartSimulation();
    void onStopSimulation();
    void onExportCSV();
    void onCamStart();
    void onCamStop();

private:
    void createMenus();
    void createToolbar();
    void createDockWidgets();
    void connectSignals();
    void saveSettings();
    void restoreSettings();

    TelemetryStore *m_store = nullptr;
    PacketParser *m_parser = nullptr;
    MissionLogger *m_logger = nullptr;
    SerialLink *m_serial = nullptr;

    TelemetryPanel *m_telemetryPanel = nullptr;
    EnvironmentPanel *m_envPanel = nullptr;
    MapWidget *m_mapWidget = nullptr;
    AttitudeWidget *m_attitudeWidget = nullptr;
    MissionLog *m_missionLog = nullptr;

    QDockWidget *m_telemetryDock = nullptr;
    QDockWidget *m_envDock = nullptr;

    QAction *m_connectAction = nullptr;
    QAction *m_disconnectAction = nullptr;
    QAction *m_simStartAction = nullptr;
    QAction *m_simStopAction = nullptr;
    QAction *m_camStartAction = nullptr;
    QAction *m_camStopAction = nullptr;

    QLabel *m_tbStatus  = nullptr;
    QLabel *m_tbPackets = nullptr;
    QLabel *m_tbTime    = nullptr;
    QLabel *m_tbBattery = nullptr;
    QLabel *m_tbCam     = nullptr;

    int m_packetCount = 0;
    double m_elapsedSeconds = 0.0;

    double m_homeLat = 31.6295;
    double m_homeLon = -7.9811;
};
