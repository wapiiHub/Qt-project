#include "ChinesePlugin.h"

QString ChinesePlugin::name() const
{
    return QStringLiteral("中文问候");
}

QString ChinesePlugin::language() const
{
    return QStringLiteral("zh");
}

QString ChinesePlugin::greet(const QString &who) const
{
    if (who.isEmpty())
        return QStringLiteral("你好呀！");
    return QStringLiteral("你好，%1！欢迎来到 Qt 插件的世界。").arg(who);
}
