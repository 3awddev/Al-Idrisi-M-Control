#pragma once
#include <QWidget>
#include <QLabel>
#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DCore/QEntity>
#include <Qt3DCore/QTransform>
#include "core/TelemetryData.h"

namespace Qt3DExtras {
    class QOrbitCameraController;
    class QCylinderMesh;
    class QPhongMaterial;
    class QPlaneMesh;
}

class AttitudeWidget : public QWidget {
    Q_OBJECT
public:
    explicit AttitudeWidget(QWidget *parent = nullptr);
    ~AttitudeWidget() override;

public slots:
    void onFrameUpdate(const TelemetryFrame &frame);

private:
    void buildScene();

    Qt3DExtras::Qt3DWindow *m_3dWindow = nullptr;
    Qt3DCore::QEntity *m_root = nullptr;
    Qt3DCore::QTransform *m_satTransform = nullptr;
    QLabel *m_rollLabel = nullptr;
    QLabel *m_pitchLabel = nullptr;
    QLabel *m_yawLabel = nullptr;
};
