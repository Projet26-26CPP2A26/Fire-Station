QT       += core gui sql printsupport charts

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = SmartFireStation
TEMPLATE = app

INCLUDEPATH += entete

SOURCES += \
    source/main.cpp \
    source/mainwindow.cpp \
    source/mission.cpp \
    source/connection.cpp

HEADERS += \
    entete/mainwindow.h \
    entete/mission.h \
    entete/connection.h

FORMS += \
    formulaire/mainwindow.ui

RESOURCES += \
    ressources.qrc
