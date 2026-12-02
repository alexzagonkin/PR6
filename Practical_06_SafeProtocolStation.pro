QT       += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

SOURCES += \
    heightchart.cpp \
    main.cpp \
    mainwindow.cpp \
    mavlinkmanager.cpp \
    telemetryvalidator.cpp \
    uavsimulator.cpp \
    flightstatemachine.cpp \
    linkmonitor.cpp \
    commandtracker.cpp

HEADERS += \
    heightchart.h \
    mainwindow.h \
    mavlinkmanager.h \
    protocolheader.h \
    telemetryvalidator.h \
    uavsimulator.h \
    flightstatemachine.h \
    linkmonitor.h \
    commandtracker.h
