QT       += core gui widgets sql network serialport printsupport charts

CONFIG   += c++17

TARGET    = SmartFireStation
TEMPLATE  = app

INCLUDEPATH += \
    Database \
    MainWindow \
    Shared \
    Personnel \
    Vehicles \
    Missions

SOURCES += \
    main.cpp \
    Database/databasemanager.cpp \
    MainWindow/smartfirestationwindow.cpp \
    Shared/donutchartwidget.cpp \
    Personnel/personnel.cpp \
    Personnel/pointage.cpp \
    Vehicles/vehicule.cpp \
    Vehicles/maintenancemail.cpp \
    Vehicles/rfidmanager.cpp \
    Vehicles/rfidservice.cpp \
    Vehicles/rfiddialog.cpp \
    Missions/mission.cpp \
    Missions/missionswidget.cpp

HEADERS += \
    Database/databasemanager.h \
    MainWindow/smartfirestationwindow.h \
    Shared/styleutils.h \
    Shared/donutchartwidget.h \
    Personnel/personnel.h \
    Personnel/pointage.h \
    Vehicles/vehicule.h \
    Vehicles/maintenancemail.h \
    Vehicles/rfidprotocol.h \
    Vehicles/rfidmanager.h \
    Vehicles/rfidservice.h \
    Vehicles/rfiddialog.h \
    Missions/mission.h \
    Missions/missionswidget.h

FORMS += \
    Vehicles/vehicules.ui \
    Missions/missionswidget.ui

RESOURCES += \
    Resources/resources.qrc
