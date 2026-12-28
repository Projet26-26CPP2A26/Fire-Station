QT       += core gui widgets sql serialport

CONFIG   += c++17

TARGET    = Personnel
TEMPLATE  = app

SOURCES += \
    main.cpp \
    personnel.cpp \
    pointage.cpp

HEADERS += \
    personnel.h \
    pointage.h

RESOURCES += resources.qrc
