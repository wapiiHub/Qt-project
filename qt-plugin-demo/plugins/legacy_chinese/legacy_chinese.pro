QT       += core
QT       -= gui

TEMPLATE  = lib
CONFIG   += plugin c++11
CONFIG   -= app_bundle

TARGET    = greet_legacy_chinese

# 注意：这里不 include ../../interface，而是用本目录下的旧快照头文件，
# 模拟"公共接口头文件已经在别处升级，但这个插件目录没同步"的真实情况。
HEADERS  += LegacyChinesePlugin.h IGreetPluginLegacy.h
SOURCES  += LegacyChinesePlugin.cpp
DISTFILES += legacy.json

# 故意和 english/chinese 放进同一个 bin/plugins 目录 —— 模拟同一批部署产物里
# 混进了一个没跟着接口升级重新编译的旧插件，host 启动时会自动扫到它。
DESTDIR   = $$PWD/../../bin/plugins
