QT       += core gui widgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# Boost library configuration
INCLUDEPATH += /usr/include/boost
# For Windows (adjust path):
# INCLUDEPATH += C:/boost_1_xx_x

#LIBS += -lboost_math_c99 -lboost_system
# For Windows add full paths to .lib files

DEFINES += QT_DEPRECATED_WARNINGS
DEFINES += BOOST_ALL_NO_LIB
DEFINES += BOOST_MATH_NO_MUTEX
DEFINES += BOOST_DISABLE_THREADS
DEFINES += BOOST_NO_CXX11_HDR_MUTEX

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    distributions.cpp \
    neldermead.cpp \
    estimation.cpp \
    regression.cpp \
    distributionwidget.cpp \
    estimationwidget.cpp \
    regressionwidget.cpp \
    chartwidget.cpp

HEADERS += \
    mainwindow.h \
    distributions.h \
    neldermead.h \
    estimation.h \
    regression.h \
    distributionwidget.h \
    estimationwidget.h \
    regressionwidget.h \
    chartwidget.h

FORMS += \
    mainwindow.ui

# Boost через vcpkg
INCLUDEPATH += C:/Users/IVAN/vcpkg/installed/x64-windows/include
LIBS += -LC:/Users/IVAN/vcpkg/installed/x64-windows/lib

