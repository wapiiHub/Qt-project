#pragma once
#include <QObject>
#include "IGreetPlugin.h"

// 英文问候插件的具体实现。
// 三个宏是把一个普通类变成“Qt 插件”的关键：
//   Q_PLUGIN_METADATA —— 声明这是插件，IID 必须与接口一致，FILE 指向元数据 json
//   Q_INTERFACES      —— 声明本类实现了哪个接口（供 qobject_cast 识别）
//   Q_OBJECT          —— 启用元对象（信号槽/类型系统），插件必须继承 QObject
class EnglishPlugin : public QObject, public IGreetPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IGreetPlugin_IID FILE "english.json")
    Q_INTERFACES(IGreetPlugin)

public:
    QString name() const override;
    QString language() const override;
    QString greet(const QString &who) const override;
};
