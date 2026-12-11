QT += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11
CONFIG += sdk_no_version_check

# application version (shown in saved mosaic metadata)
VERSION = 1.0.0
DEFINES += APP_VERSION=\\\"$$VERSION\\\"

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    aboutdialog.cpp \
    cimagedropview.cpp \
    cmatrix.cpp \
    cmetadata.cpp \
    cmosaic.cpp \
    cmosaicparams.cpp \
    cpalette.cpp \
    csearchresult.cpp \
    main.cpp \
    mainwindow.cpp \
    preferencesdialog.cpp \
    qsliderplus.cpp

HEADERS += \
    aboutdialog.h \
    cimagedropview.h \
    cmatrix.h \
    cmetadata.h \
    cmosaic.h \
    cmosaicparams.h \
    cpalette.h \
    csearchresult.h \
    mainwindow.h \
    preferencesdialog.h \
    qsliderplus.h

FORMS += \
    aboutdialog.ui \
    mainwindow.ui \
    preferencesdialog.ui \
    qsliderplus.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    resource.qrc

# Mac-specific Configurations
macx {
    QMAKE_APPLE_DEVICE_ARCHS = x86_64 arm64
    QMAKE_MACOSX_DEPLOYMENT_TARGET = 13.0
    ICON = i2m.icns
}

# Windows-specific Configurations
win32 {
    # ==============================================================================
    # AUTOMATED RUN OVERRIDES (Fixes 'No executable specified')
    # ==============================================================================

    # 1. Force-injects the explicit path of your compiled application binary output
    DESTDIR = "C:/QtBuilds/Image2Mosaic/debug"

    # 2. Directs Qt Creator to read this folder as the explicit runtime execution path
    target.path = "C:/QtBuilds/Image2Mosaic/debug"
}

DISTFILES += \
    README.md
