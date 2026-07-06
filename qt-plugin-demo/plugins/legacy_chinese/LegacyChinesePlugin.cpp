#include "LegacyChinesePlugin.h"

QString LegacyChinesePlugin::name() const
{
    return QStringLiteral("过期中文问候（模拟未跟随接口升级）");
}

QString LegacyChinesePlugin::language() const
{
    return QStringLiteral("zh");
}

QString LegacyChinesePlugin::greet(const QString &who) const
{
    if (who.isEmpty())
        return QStringLiteral("（旧版本）你好呀！");
    return QStringLiteral("（旧版本）你好，%1！").arg(who);
}
