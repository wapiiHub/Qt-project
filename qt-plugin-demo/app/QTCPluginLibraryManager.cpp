#include "QTCPluginLibraryManager.h"
#include "IGreetPlugin.h"

#include <QDir>
#include <QLibrary>
#include <QPluginLoader>
#include <QJsonObject>

QTCPluginLibraryManager::QTCPluginLibraryManager(QObject *parent)
    : QObject(parent)
{
}

QTCPluginLibraryManager::~QTCPluginLibraryManager()
{
    unloadAll();
}

int QTCPluginLibraryManager::loadPlugins(const QString &dirPath, const QStringList &allowedLanguages)
{
    QDir dir(dirPath);
    if (!dir.exists())
        return 0;

    int loaded = 0;
    const QStringList files = dir.entryList(QDir::Files, QDir::Name);
    for (const QString &fileName : files) {
        const QString fullPath = dir.absoluteFilePath(fileName);

        // 1) 只处理动态库（.so/.dll/.dylib），跳过 json、符号链接等杂项
        if (!QLibrary::isLibrary(fullPath))
            continue;

        QPluginLoader *loader = new QPluginLoader(fullPath, this);

        // 2) 先读元数据（json）。这一步不会实例化插件，成本很低，
        //    可用于在加载前做版本/能力校验。metaData() 顶层含 IID、className、
        //    以及我们在 json 里写的自定义字段（放在 "MetaData" 子对象里）。
        const QJsonObject meta = loader->metaData().value("MetaData").toObject();
        const QString version  = meta.value("version").toString(QStringLiteral("?"));
        const QString language = meta.value("language").toString();

        // 2.5) 按 allowedLanguages 预筛选：不匹配的直接跳过，不调用 instance()，
        //      即不 dlopen 真正的库代码。这是"多现场只装现场需要的插件"的低成本做法。
        if (!allowedLanguages.isEmpty() && !allowedLanguages.contains(language)) {
            emit pluginSkipped(fileName, QStringLiteral("语言 '%1' 不在本次允许列表内，跳过（未实例化）").arg(language));
            loader->deleteLater();
            continue;
        }

        // 3) instance() 触发真正的 dlopen + 构造插件对象（惰性、只做一次）
        QObject *instance = loader->instance();
        if (!instance) {
            emit pluginFailed(fileName, loader->errorString());
            loader->deleteLater();
            continue;
        }

        // 4) 用 qobject_cast 把 QObject* 转成接口指针。
        //    IID 不匹配 / 未 Q_INTERFACES 声明 => 返回 nullptr，这就是类型安全边界。
        IGreetPlugin *plugin = qobject_cast<IGreetPlugin *>(instance);
        if (!plugin) {
            emit pluginFailed(fileName, QStringLiteral("不是 IGreetPlugin 插件（IID 不匹配）"));
            loader->unload();
            loader->deleteLater();
            continue;
        }

        m_loaders.append(loader);
        m_plugins.append(plugin);
        ++loaded;
        emit pluginLoaded(plugin->name(), version, fileName);
    }
    return loaded;
}

IGreetPlugin *QTCPluginLibraryManager::pluginByLanguage(const QString &language) const
{
    for (IGreetPlugin *p : m_plugins) {
        if (p->language() == language)
            return p;
    }
    return nullptr;
}

IGreetPlugin *QTCPluginLibraryManager::pluginByLanguageOrDefault(const QString &language,
                                                                   const QString &defaultLanguage) const
{
    if (IGreetPlugin *exact = pluginByLanguage(language))
        return exact;
    return pluginByLanguage(defaultLanguage);
}

void QTCPluginLibraryManager::unloadAll()
{
    for (QPluginLoader *loader : m_loaders) {
        loader->unload();      // 释放动态库；插件实例随之失效，不要手动 delete
        loader->deleteLater();
    }
    m_loaders.clear();
    m_plugins.clear();
}
