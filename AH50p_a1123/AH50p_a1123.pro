QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    backgrounddialog.cpp \
    histogramdialog.cpp \
    histogramwidget.cpp \
    imageprocessor.cpp \
    main.cpp \
    mainwindow.cpp \
    settingsdialog.cpp

HEADERS += \
    backgrounddialog.h \
    histogramdialog.h \
    histogramwidget.h \
    imageprocessor.h \
    mainwindow.h \
    settingsdialog.h

FORMS += \
    backgrounddialog.ui \
    mainwindow.ui \
    settingsdialog.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
RC_ICONS = app.ico

RESOURCES += \
    resources.qrc
