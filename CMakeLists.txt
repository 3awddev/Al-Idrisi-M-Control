cmake_minimum_required(VERSION 3.16)
project(AlIdrisiMControl VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core
    Widgets
    SerialPort
    WebEngineWidgets
    WebChannel
    3DCore
    3DExtras
    3DRender
    OpenGL
)

qt_add_executable(AlIdrisiMControl
    main.cpp
    core/PacketParser.h   core/PacketParser.cpp
    core/TelemetryStore.h core/TelemetryStore.cpp
    core/MissionLogger.h  core/MissionLogger.cpp
    core/TelemetryData.h
    core/GeoCalculator.h
    comms/SerialLink.h    comms/SerialLink.cpp
    ui/MainWindow.h       ui/MainWindow.cpp
    ui/dialogs/ConnectionDialog.h ui/dialogs/ConnectionDialog.cpp
    ui/widgets/TelemetryPanel.h   ui/widgets/TelemetryPanel.cpp
    ui/widgets/EnvironmentPanel.h ui/widgets/EnvironmentPanel.cpp
    ui/widgets/MapWidget.h        ui/widgets/MapWidget.cpp
    ui/widgets/StripChartWidget.h ui/widgets/StripChartWidget.cpp
    ui/widgets/AttitudeWidget.h   ui/widgets/AttitudeWidget.cpp
    ui/widgets/MissionLog.h       ui/widgets/MissionLog.cpp
)

qt_add_resources(AlIdrisiMControl "app_resources"
    PREFIX "/"
    BASE "resources"
    FILES
        resources/map/map.html
        resources/map/leaflet/leaflet.css
        resources/map/leaflet/leaflet.js
)

target_include_directories(AlIdrisiMControl PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(AlIdrisiMControl PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::SerialPort
    Qt6::WebEngineWidgets
    Qt6::WebChannel
    Qt6::3DCore
    Qt6::3DExtras
    Qt6::3DRender
    Qt6::OpenGL
)
