#pragma once
#include <QObject>
#include "IGreetPlugin.h"

// 中文问候插件。与英文插件结构完全相同，只是 FILE 指向自己的元数据、实现不同。
// 这正是插件机制的价值：新增一种“语言”，只要照接口再写一个库，host 一行都不用改。
class ChinesePlugin : public QObject, public IGreetPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IGreetPlugin_IID FILE "chinese.json")
    Q_INTERFACES(IGreetPlugin)

public:
    QString name() const override;
    QString language() const override;
    QString greet(const QString &who) const override;
};
