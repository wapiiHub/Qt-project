QT       += core
QT       -= gui

TEMPLATE  = lib
CONFIG   += plugin c++11
CONFIG   -= app_bundle

TARGET    = greet_chinese

INCLUDEPATH += $$PWD/../../interface

HEADERS  += ChinesePlugin.h $$PWD/../../interface/IGreetPlugin.h
SOURCES  += ChinesePlugin.cpp
DISTFILES += chinese.json

DESTDIR   = $$PWD/../../bin/plugins
