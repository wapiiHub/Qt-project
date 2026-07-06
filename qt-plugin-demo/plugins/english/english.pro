QT       += core
QT       -= gui

TEMPLATE  = lib
CONFIG   += plugin c++11
CONFIG   -= app_bundle

TARGET    = greet_english          # 生成 libgreet_english.so / greet_english.dll

INCLUDEPATH += $$PWD/../../interface

HEADERS  += EnglishPlugin.h $$PWD/../../interface/IGreetPlugin.h
SOURCES  += EnglishPlugin.cpp
DISTFILES += english.json

# 所有插件统一输出到 bin/plugins，host 运行时就从这个目录扫描
DESTDIR   = $$PWD/../../bin/plugins
