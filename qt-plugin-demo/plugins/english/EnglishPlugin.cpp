#include "EnglishPlugin.h"

QString EnglishPlugin::name() const
{
    return QStringLiteral("English Greeter");
}

QString EnglishPlugin::language() const
{
    return QStringLiteral("en");
}

QString EnglishPlugin::greet(const QString &who) const
{
    if (who.isEmpty())
        return QStringLiteral("Hello there!");
    return QStringLiteral("Hello, %1! Welcome to the Qt plugin world.").arg(who);
}
