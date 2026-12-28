QT       += core gui widgets sql network serialport

DEFINES += STANDALONE_VEHICULES

TARGET = Vehicules
TEMPLATE = app

SOURCES += main.cpp gsmartfirestation.cpp maintenancemail.cpp rfidmanager.cpp rfidservice.cpp rfiddialog.cpp
HEADERS += gsmartfirestation.h maintenancemail.h rfidprotocol.h rfidmanager.h rfidservice.h rfiddialog.h
FORMS   += gsmartfirestation.ui
RESOURCES += resources.qrc
