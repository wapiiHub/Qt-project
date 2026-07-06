#pragma once
#include <QObject>
#include "IGreetPluginLegacy.h"

// 功能上和 ChinesePlugin 完全一样，唯一区别是 include 的接口头是旧快照
// （IID 停在 /0.9）。用来证明：host 侧不需要区分"这个插件是不是过期"，
// qobject_cast 会自动因为 IID 不匹配而拒绝它。
class LegacyChinesePlugin : public QObject, public IGreetPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IGreetPlugin_IID FILE "legacy.json")
    Q_INTERFACES(IGreetPlugin)

public:
    QString name() const override;
    QString language() const override;
    QString greet(const QString &who) const override;
};
