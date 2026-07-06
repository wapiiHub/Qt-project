QT       += core
QT       -= gui

TEMPLATE  = app
CONFIG   += console c++11
CONFIG   -= app_bundle

TARGET    = greet-host

INCLUDEPATH += $$PWD/../interface

HEADERS  += QTCPluginLibraryManager.h $$PWD/../interface/IGreetPlugin.h
SOURCES  += main.cpp QTCPluginLibraryManager.cpp

# 可执行文件输出到 bin/，与插件目录 bin/plugins 同级
DESTDIR   = $$PWD/../bin
