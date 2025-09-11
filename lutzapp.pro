TEMPLATE = app
TARGET = lutzapp

## Include the library's .pro file
#include(liblutz/liblutz.pro)

QT       += core gui concurrent

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

INCLUDEPATH += liblutz/

SOURCES += \
    locallystationaryalgorithm.cpp \
    main.cpp \
    mainwindow.cpp \
    renderpackmodel.cpp \
    renderpackwidget.cpp \
    texturemodel.cpp \
    texturewidget.cpp

HEADERS += \
    imageconversions.h \
    locallystationaryalgorithm.h \
    mainwindow.h \
    renderpackmodel.h \
    renderpackwidget.h \
    texturemodel.h \
    texturewidget.h

LIBLUTZ_DIR = $${PWD}/liblutz/build

# PRE_TARGETDEPS += $${LIBLUTZ_DIR}/Desktop-Debug/liblutz.a \
#                   $${LIBLUTZ_DIR}/Desktop-Release/liblutz.a


CONFIG(debug, debug|release) {
    LIBS += -L$${LIBLUTZ_DIR}/Desktop-Debug -llutz
} else {
    LIBS += -L$${LIBLUTZ_DIR}/Desktop-Release -llutz
}

FORMS += \
    mainwindow.ui \
    renderpackwidget.ui \
    texturewidget.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
