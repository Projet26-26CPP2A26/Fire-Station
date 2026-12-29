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
    Vehicles/rfid.cpp \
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
    Vehicles/rfid.h \
    Missions/mission.h \
    Missions/missionswidget.h

FORMS += \
    Vehicles/vehicules.ui \
    Missions/missionswidget.ui

RESOURCES += \
    Resources/resources.qrc
