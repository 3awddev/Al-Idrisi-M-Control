#include "MainWindow.h"
#include "dialogs/ConnectionDialog.h"
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QDockWidget>
#include <QStatusBar>
#include <QLabel>
#include <QFileDialog>
#include <QMessageBox>
#include <QCloseEvent>
#include <QApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Al-Idrisi M-1 Control");

    m_store = new TelemetryStore(this);
    m_parser = new PacketParser(this);
    m_logger = new MissionLogger(this);
    m_serial = new SerialLink(this);

    createMenus();
    createToolbar();
    createDockWidgets();
    connectSignals();

    restoreSettings();

    m_mapWidget->setHomePosition(m_homeLat, m_homeLon);
    m_telemetryPanel->setHomePosition(m_homeLat, m_homeLon);

    statusBar()->showMessage("Disconnected");
}

MainWindow::~MainWindow() = default;

void MainWindow::createMenus()
{
    auto *fileMenu = menuBar()->addMenu("&File");

    auto *connectMenu = fileMenu->addMenu("&Connect");

    m_connectAction = connectMenu->addAction("&Serial Port...");
    m_connectAction->setShortcut(QKeySequence("Ctrl+O"));

    m_disconnectAction = connectMenu->addAction("&Disconnect");
    m_disconnectAction->setEnabled(false);

    fileMenu->addSeparator();

    auto *exportAction = fileMenu->addAction("&Save Log As...");
    exportAction->setShortcut(QKeySequence("Ctrl+S"));

    fileMenu->addSeparator();

    auto *quitAction = fileMenu->addAction("&Quit");
    quitAction->setShortcut(QKeySequence("Ctrl+Q"));

    auto *simMenu = menuBar()->addMenu("&Simulation");

    m_simStartAction = simMenu->addAction("&Start Simulation");

    m_simStopAction = simMenu->addAction("S&top Simulation");
    m_simStopAction->setEnabled(false);

    connect(m_connectAction, &QAction::triggered, this, &MainWindow::onConnect);
    connect(m_disconnectAction, &QAction::triggered, this, &MainWindow::onDisconnect);
    connect(exportAction, &QAction::triggered, this, &MainWindow::onExportCSV);
    connect(quitAction, &QAction::triggered, qApp, &QApplication::quit);
    connect(m_simStartAction, &QAction::triggered, this, &MainWindow::onStartSimulation);
    connect(m_simStopAction, &QAction::triggered, this, &MainWindow::onStopSimulation);

    auto *camMenu = menuBar()->addMenu("&Camera");

    m_camStartAction = camMenu->addAction("&Start Recording");
    m_camStartAction->setShortcut(QKeySequence("Ctrl+R"));

    m_camStopAction = camMenu->addAction("S&top Recording");
    m_camStopAction->setEnabled(false);

    connect(m_camStartAction, &QAction::triggered, this, &MainWindow::onCamStart);
    connect(m_camStopAction, &QAction::triggered, this, &MainWindow::onCamStop);

    menuBar()->addSeparator();

    auto *helpMenu = menuBar()->addMenu("&Help");
    auto *aboutAction = helpMenu->addAction("&About");
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, "About Al-Idrisi M-1 Control",
            "Al-Idrisi M-1 Control v1.0.0\n\n"
            "Mission monitoring software for the\n"
            "Al-Idrisi M-1 high-altitude balloon payload.\n\n"
            "Built with Qt6.");
    });
}

void MainWindow::createToolbar()
{
    auto *tb = addToolBar("Status");
    tb->setObjectName("StatusToolBar");
    tb->setMovable(false);
    tb->setIconSize(QSize(16, 16));
    tb->setStyleSheet(
        "QToolBar { background: #f5f5f5; border-bottom: 1px solid #ddd;"
        " spacing: 8px; padding: 2px 4px; }"
        "QLabel { padding: 2px 8px; font-size: 11px; }");

    m_tbStatus  = new QLabel("● Disconnected", this);
    m_tbStatus->setStyleSheet(
        "QLabel { color: #888; font-weight: bold; padding: 2px 8px; }");
    m_tbPackets = new QLabel("Pkts: 0", this);
    m_tbTime    = new QLabel("Time: 00:00:00", this);
    m_tbBattery = new QLabel("Batt: ---", this);

    tb->addWidget(m_tbStatus);
    tb->addSeparator();
    tb->addWidget(m_tbPackets);
    tb->addSeparator();
    tb->addWidget(m_tbTime);
    tb->addSeparator();
    tb->addWidget(m_tbBattery);
    tb->addSeparator();

    m_tbCam = new QLabel("REC OFF", this);
    m_tbCam->setStyleSheet(
        "QLabel { color: #888; font-weight: bold; padding: 2px 8px; }");
    tb->addWidget(m_tbCam);
}

void MainWindow::createDockWidgets()
{
    m_mapWidget = new MapWidget(this);
    setCentralWidget(m_mapWidget);

    auto createDock = [&](const QString &title, const QString &objName, QWidget *widget, Qt::DockWidgetArea area) -> QDockWidget * {
        auto *dock = new QDockWidget(title, this);
        dock->setObjectName(objName);
        dock->setWidget(widget);
        dock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
        addDockWidget(area, dock);
        return dock;
    };

    m_telemetryPanel = new TelemetryPanel(this);
    m_telemetryDock = createDock("Telemetry", "Telemetry", m_telemetryPanel, Qt::LeftDockWidgetArea);

    m_envPanel = new EnvironmentPanel(this);
    m_envDock = createDock("Environment", "Environment", m_envPanel, Qt::LeftDockWidgetArea);

    m_attitudeWidget = new AttitudeWidget(this);
    createDock("Attitude", "Attitude", m_attitudeWidget, Qt::RightDockWidgetArea);

    m_missionLog = new MissionLog(this);
    auto *logDock = createDock("Mission Log", "MissionLog", m_missionLog, Qt::BottomDockWidgetArea);
    logDock->setMinimumHeight(120);

    tabifyDockWidget(m_telemetryDock, m_envDock);
}

void MainWindow::connectSignals()
{
    connect(m_serial, &SerialLink::rawPacketReceived,
            m_parser, &PacketParser::onRawPacket);
    connect(m_parser, &PacketParser::frameReady,
            m_store, &TelemetryStore::onFrameReady);
    connect(m_parser, &PacketParser::parseError,
            this, [this](const QString &reason, const QByteArray &) {
        if (reason.contains("Checksum"))
            m_store->logBadChecksum();
        else
            m_store->logParseError();
        onNewEvent("WARNING", "Parse: " + reason);
    });
    connect(m_serial, &SerialLink::connectionStatusChanged,
            this, [this](bool connected) {
        m_connectAction->setEnabled(!connected);
        m_disconnectAction->setEnabled(connected);
        m_camStartAction->setEnabled(connected);
        if (!connected) {
            m_camStopAction->setEnabled(false);
            m_tbCam->setText("REC OFF");
            m_tbCam->setStyleSheet(
                "QLabel { color: #888; font-weight: bold; padding: 2px 8px; }");
        }
        statusBar()->showMessage(connected ? "Connected" : "Disconnected");
        if (connected) {
            m_tbStatus->setText("● Connected");
            m_tbStatus->setStyleSheet(
                "QLabel { color: #2a82da; font-weight: bold; padding: 2px 8px; }");
            m_logger->startAutoLog();
        } else {
            m_tbStatus->setText("● Disconnected");
            m_tbStatus->setStyleSheet(
                "QLabel { color: #888; font-weight: bold; padding: 2px 8px; }");
            m_logger->stopAutoLog();
        }
    });
    connect(m_serial, &SerialLink::errorOccurred,
            this, [this](const QString &msg) {
        onNewEvent("ERROR", msg);
    });
    connect(m_serial, &SerialLink::linkStale,
            this, [this]() {
        onNewEvent("CRITICAL", "No packet received for 30 seconds — link stale");
    });

    connect(m_store, &TelemetryStore::currentFrameChanged,
            this, &MainWindow::onFrameReady);
    connect(m_store, &TelemetryStore::newEvent,
            this, &MainWindow::onNewEvent);
    connect(m_store, &TelemetryStore::statsUpdated,
            m_telemetryPanel, &TelemetryPanel::onStatsUpdate);
    connect(m_store, &TelemetryStore::historyUpdated,
            this, [this](const TelemetryFrame &frame) {
        m_mapWidget->appendPosition(frame.latitude, frame.longitude);
    });

    connect(m_logger, &MissionLogger::newEvent,
            this, &MainWindow::onNewEvent);
}

void MainWindow::onConnect()
{
    ConnectionDialog dialog(this);
    dialog.setLastPort(m_serial->property("lastPort").toString());
    dialog.setLastBaudRate(m_serial->property("lastBaudRate").toInt());

    if (dialog.exec() != QDialog::Accepted)
        return;

    QString port = dialog.selectedPort();
    qint32 baud = dialog.selectedBaudRate();

    m_serial->setProperty("lastPort", port);
    m_serial->setProperty("lastBaudRate", baud);

    if (m_store->isSimulationRunning())
        onStopSimulation();

    if (!m_serial->connectToPort(port, baud)) {
        onNewEvent("ERROR", "Failed to connect to " + port);
    } else {
        onNewEvent("INFO", "Connected to " + port + " at " + QString::number(baud));
    }
}

void MainWindow::onDisconnect()
{
    m_serial->disconnectFromPort();
    onNewEvent("INFO", "Disconnected");
}

void MainWindow::onFrameReady(const TelemetryFrame &frame)
{
    m_telemetryPanel->onFrameUpdate(frame);
    m_envPanel->onFrameUpdate(frame);
    m_attitudeWidget->onFrameUpdate(frame);
    m_logger->onFrameReady(frame);
    m_mapWidget->updatePosition(frame.latitude, frame.longitude);

    ++m_packetCount;
    m_packetCount = frame.sequenceNum;
    m_elapsedSeconds = frame.timeS;
    m_tbPackets->setText(QString("Pkts: %1").arg(m_packetCount));
    int h = static_cast<int>(m_elapsedSeconds) / 3600;
    int m = (static_cast<int>(m_elapsedSeconds) % 3600) / 60;
    int s = static_cast<int>(m_elapsedSeconds) % 60;
    m_tbTime->setText(QString("Time: %1:%2:%3")
                      .arg(h, 2, 10, QChar('0'))
                      .arg(m, 2, 10, QChar('0'))
                      .arg(s, 2, 10, QChar('0')));
    if (frame.batteryMV > 0)
        m_tbBattery->setText(QString("Batt: %1V")
                             .arg(frame.batteryMV / 1000.0, 0, 'f', 2));

    if (frame.batteryMV > 0 && frame.batteryMV < 3100)
        onNewEvent("WARNING", "Low battery: " + QString::number(frame.batteryMV / 1000.0, 'f', 3) + "V");
    if (frame.pressure > 0.0 && frame.pressure < 300.0)
        onNewEvent("WARNING", "Pressure below 300 hPa — BME280 near limit");
}

void MainWindow::onNewEvent(const QString &level, const QString &message)
{
    m_missionLog->onNewEvent(level, message);
}

void MainWindow::onStartSimulation()
{
    m_store->startSimulation();
    m_simStartAction->setEnabled(false);
    m_simStopAction->setEnabled(true);
    m_connectAction->setEnabled(false);
    m_logger->startAutoLog();
    m_tbStatus->setText("● Simulation");
    m_tbStatus->setStyleSheet(
        "QLabel { color: #e94560; font-weight: bold; padding: 2px 8px; }");
    m_packetCount = 0;
    m_elapsedSeconds = 0.0;
    m_tbPackets->setText("Pkts: 0");
    m_tbTime->setText("Time: 00:00:00");
    m_tbBattery->setText("Batt: ---");
    statusBar()->showMessage("Simulation running");
}

void MainWindow::onStopSimulation()
{
    m_store->stopSimulation();
    m_simStartAction->setEnabled(true);
    m_simStopAction->setEnabled(false);
    m_connectAction->setEnabled(true);
    statusBar()->showMessage("Simulation stopped");
}

void MainWindow::onCamStart()
{
    if (!m_serial->isConnected()) {
        onNewEvent("WARNING", "Cannot start camera: not connected");
        return;
    }
    m_serial->sendCommand("$CAMSTART");
    m_camStartAction->setEnabled(false);
    m_camStopAction->setEnabled(true);
    m_tbCam->setText("● REC");
    m_tbCam->setStyleSheet(
        "QLabel { color: #e94560; font-weight: bold; padding: 2px 8px; }");
    onNewEvent("INFO", "Camera recording started");
}

void MainWindow::onCamStop()
{
    if (!m_serial->isConnected()) {
        onNewEvent("WARNING", "Cannot stop camera: not connected");
        return;
    }
    m_serial->sendCommand("$CAMSTOP");
    m_camStartAction->setEnabled(true);
    m_camStopAction->setEnabled(false);
    m_tbCam->setText("REC OFF");
    m_tbCam->setStyleSheet(
        "QLabel { color: #888; font-weight: bold; padding: 2px 8px; }");
    onNewEvent("INFO", "Camera recording stopped");
}

void MainWindow::onExportCSV()
{
    QString path = QFileDialog::getSaveFileName(
        this, "Export CSV", "logs/", "CSV Files (*.csv)");
    if (path.isEmpty())
        return;
    (void)m_logger->exportCSV(path, m_store->history());
}

void MainWindow::saveSettings()
{
    QSettings settings;
    settings.setValue("window/geometry", saveGeometry());
    settings.setValue("window/state", saveState());
    settings.setValue("connection/port", m_serial->property("lastPort"));
    settings.setValue("connection/baudRate", m_serial->property("lastBaudRate"));
    settings.setValue("map/homeLat", m_homeLat);
    settings.setValue("map/homeLon", m_homeLon);
}

void MainWindow::restoreSettings()
{
    QSettings settings;
    if (settings.contains("window/geometry"))
        restoreGeometry(settings.value("window/geometry").toByteArray());
    if (settings.contains("window/state"))
        restoreState(settings.value("window/state").toByteArray());
    m_serial->setProperty("lastPort", settings.value("connection/port"));
    m_serial->setProperty("lastBaudRate", settings.value("connection/baudRate", 115200));
    m_homeLat = settings.value("map/homeLat", 31.6295).toDouble();
    m_homeLon = settings.value("map/homeLon", -7.9811).toDouble();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveSettings();
    m_serial->disconnectFromPort();
    m_logger->stopAutoLog();
    m_store->stopSimulation();
    QMainWindow::closeEvent(event);
}
