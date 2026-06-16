#include "AttitudeWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QString>
#include <QWidget>
#include <QWindow>

#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DExtras/QOrbitCameraController>
#include <Qt3DExtras/QCylinderMesh>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DExtras/QPlaneMesh>
#include <Qt3DCore/QEntity>
#include <Qt3DCore/QTransform>
#include <Qt3DRender/QCamera>
#include <Qt3DRender/QPointLight>
#include <Qt3DExtras/QForwardRenderer>

AttitudeWidget::AttitudeWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    m_3dWindow = new Qt3DExtras::Qt3DWindow();
    auto *forwardRenderer = qobject_cast<Qt3DExtras::QForwardRenderer *>(
        m_3dWindow->activeFrameGraph());
    if (forwardRenderer)
        forwardRenderer->setClearColor(QColor(200, 200, 200));
    m_3dWindow->camera()->lens()->setPerspectiveProjection(45.0f, 1.0f, 0.1f, 100.0f);
    m_3dWindow->camera()->setPosition(QVector3D(2.5f, 2.0f, 2.5f));
    m_3dWindow->camera()->setViewCenter(QVector3D(0.0f, 0.0f, 0.0f));

    m_root = new Qt3DCore::QEntity();
    m_3dWindow->setRootEntity(m_root);

    auto *camController = new Qt3DExtras::QOrbitCameraController(m_root);
    camController->setCamera(m_3dWindow->camera());

    buildScene();

    auto *container = QWidget::createWindowContainer(m_3dWindow);
    container->setMinimumSize(200, 200);
    mainLayout->addWidget(container, 1);

    auto *labelBar = new QHBoxLayout;
    m_rollLabel = new QLabel("Roll: ---", this);
    m_pitchLabel = new QLabel("Pitch: ---", this);
    m_yawLabel = new QLabel("Yaw: ---", this);
    labelBar->addWidget(m_rollLabel);
    labelBar->addWidget(m_pitchLabel);
    labelBar->addWidget(m_yawLabel);
    mainLayout->addLayout(labelBar);
}

AttitudeWidget::~AttitudeWidget() = default;

void AttitudeWidget::buildScene()
{
    auto *lightEntity = new Qt3DCore::QEntity(m_root);
    auto *light = new Qt3DRender::QPointLight(lightEntity);
    light->setColor(Qt::white);
    light->setIntensity(1.0f);
    auto *lightTransform = new Qt3DCore::QTransform(lightEntity);
    lightTransform->setTranslation(QVector3D(5.0f, 5.0f, 5.0f));

    auto *ground = new Qt3DCore::QEntity(m_root);
    auto *groundMesh = new Qt3DExtras::QPlaneMesh(ground);
    groundMesh->setWidth(4.0f);
    groundMesh->setHeight(4.0f);
    auto *groundMat = new Qt3DExtras::QPhongMaterial(ground);
    groundMat->setDiffuse(QColor(180, 180, 180));
    groundMat->setSpecular(QColor(40, 40, 40));
    auto *groundTransform = new Qt3DCore::QTransform(ground);
    groundTransform->setTranslation(QVector3D(0.0f, -0.6f, 0.0f));
    groundTransform->setRotationX(-90.0f);

    auto *satellite = new Qt3DCore::QEntity(m_root);

    auto *bodyMesh = new Qt3DExtras::QCylinderMesh(satellite);
    bodyMesh->setRadius(0.25f);
    bodyMesh->setLength(0.6f);
    bodyMesh->setRings(32);
    bodyMesh->setSlices(32);

    auto *bodyMat = new Qt3DExtras::QPhongMaterial(satellite);
    bodyMat->setDiffuse(QColor(180, 180, 200));
    bodyMat->setSpecular(QColor(60, 60, 60));

    auto *capMesh = new Qt3DExtras::QCylinderMesh(satellite);
    capMesh->setRadius(0.3f);
    capMesh->setLength(0.05f);
    capMesh->setRings(16);
    capMesh->setSlices(32);

    auto *capMat = new Qt3DExtras::QPhongMaterial(satellite);
    capMat->setDiffuse(QColor(80, 80, 90));
    capMat->setSpecular(QColor(30, 30, 30));

    m_satTransform = new Qt3DCore::QTransform(satellite);

    auto *bodyEntity = new Qt3DCore::QEntity(satellite);
    bodyEntity->addComponent(bodyMesh);
    bodyEntity->addComponent(bodyMat);

    auto *topCapEntity = new Qt3DCore::QEntity(satellite);
    auto *topCapTransform = new Qt3DCore::QTransform(topCapEntity);
    topCapTransform->setTranslation(QVector3D(0.0f, 0.325f, 0.0f));
    topCapEntity->addComponent(capMesh);
    topCapEntity->addComponent(capMat);
    topCapEntity->addComponent(topCapTransform);

    auto *bottomCapEntity = new Qt3DCore::QEntity(satellite);
    auto *bottomCapTransform = new Qt3DCore::QTransform(bottomCapEntity);
    bottomCapTransform->setTranslation(QVector3D(0.0f, -0.325f, 0.0f));
    bottomCapEntity->addComponent(capMesh);
    bottomCapEntity->addComponent(capMat);
    bottomCapEntity->addComponent(bottomCapTransform);

    satellite->addComponent(m_satTransform);
}

void AttitudeWidget::onFrameUpdate(const TelemetryFrame &frame)
{
    m_satTransform->setRotation(
        QQuaternion::fromEulerAngles(
            static_cast<float>(frame.pitch),
            static_cast<float>(frame.yaw),
            static_cast<float>(frame.roll)));

    m_rollLabel->setText(QString("Roll: %1°").arg(frame.roll, 0, 'f', 1));
    m_pitchLabel->setText(QString("Pitch: %1°").arg(frame.pitch, 0, 'f', 1));
    m_yawLabel->setText(QString("Yaw: %1°").arg(frame.yaw, 0, 'f', 1));
}
