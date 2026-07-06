# 顶层工程：子目录构建。
# interface/ 只是一个纯头文件接口，不单独编译，被各子工程 include。
# 两个插件先编译成动态库（放到 bin/plugins），host 应用再在运行时加载它们。
TEMPLATE = subdirs

SUBDIRS = \
    plugins_english \
    plugins_chinese \
    plugins_legacy \
    app

plugins_english.subdir = plugins/english
plugins_chinese.subdir  = plugins/chinese
plugins_legacy.subdir   = plugins/legacy_chinese
app.subdir              = app

# app 在“运行时”才加载插件，编译期并不链接插件库，
# 所以这里不需要 app.depends。但让插件先构建更直观：
app.depends = plugins_english plugins_chinese plugins_legacy
