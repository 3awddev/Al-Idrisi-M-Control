#pragma once
#include <QWidget>
#include <QWebEngineView>
#include <QWebChannel>
#include <QObject>

class MapBridge : public QObject {
    Q_OBJECT
public:
    explicit MapBridge(QObject *parent = nullptr);

signals:
    void mapReady();

public slots:
    void onMapReady();
};

class MapWidget : public QWidget {
    Q_OBJECT
public:
    explicit MapWidget(QWidget *parent = nullptr);
    ~MapWidget() override;

    void setHomePosition(double lat, double lon);

public slots:
    void updatePosition(double lat, double lon);
    void appendPosition(double lat, double lon);

private slots:
    void onMapReady();

private:
    QWebEngineView *m_view = nullptr;
    QWebChannel *m_channel = nullptr;
    MapBridge *m_bridge = nullptr;
    double m_homeLat = 31.6295;
    double m_homeLon = -7.9811;
    bool m_mapLoaded = false;
    double m_pendingLat = 0.0;
    double m_pendingLon = 0.0;
    bool m_homeSet = false;
};
