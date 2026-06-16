#include "MapWidget.h"
#include <QVBoxLayout>
#include <QWebEnginePage>
#include <QUrl>

MapBridge::MapBridge(QObject *parent)
    : QObject(parent)
{
}

void MapBridge::onMapReady()
{
    emit mapReady();
}

MapWidget::MapWidget(QWidget *parent)
    : QWidget(parent)
    , m_view(new QWebEngineView(this))
    , m_channel(new QWebChannel(this))
    , m_bridge(new MapBridge(this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_view);

    m_channel->registerObject(QStringLiteral("bridge"), m_bridge);
    m_view->page()->setWebChannel(m_channel);

    connect(m_bridge, &MapBridge::mapReady, this, &MapWidget::onMapReady);

    m_view->setUrl(QUrl(QStringLiteral("qrc:/map/map.html")));
}

MapWidget::~MapWidget() = default;

void MapWidget::setHomePosition(double lat, double lon)
{
    m_homeLat = lat;
    m_homeLon = lon;
    m_homeSet = true;

    if (m_mapLoaded) {
        QString js = QString("setHome(%1, %2);").arg(lat, 0, 'f', 6).arg(lon, 0, 'f', 6);
        m_view->page()->runJavaScript(js);
    }
}

void MapWidget::updatePosition(double lat, double lon)
{
    if (!m_mapLoaded) {
        m_pendingLat = lat;
        m_pendingLon = lon;
        return;
    }

    QString js = QString("updatePosition(%1, %2);").arg(lat, 0, 'f', 6).arg(lon, 0, 'f', 6);
    m_view->page()->runJavaScript(js);
}

void MapWidget::appendPosition(double lat, double lon)
{
    if (!m_mapLoaded) {
        m_pendingLat = lat;
        m_pendingLon = lon;
        return;
    }

    QString js = QString("appendPosition(%1, %2);").arg(lat, 0, 'f', 6).arg(lon, 0, 'f', 6);
    m_view->page()->runJavaScript(js);
}

void MapWidget::onMapReady()
{
    m_mapLoaded = true;

    if (m_homeSet) {
        QString js = QString("setHome(%1, %2);").arg(m_homeLat, 0, 'f', 6).arg(m_homeLon, 0, 'f', 6);
        m_view->page()->runJavaScript(js);
    }

    if (m_pendingLat != 0.0 || m_pendingLon != 0.0) {
        updatePosition(m_pendingLat, m_pendingLon);
        appendPosition(m_pendingLat, m_pendingLon);
        m_pendingLat = 0.0;
        m_pendingLon = 0.0;
    }
}
