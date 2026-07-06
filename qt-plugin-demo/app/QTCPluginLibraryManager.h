#pragma once
#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>

class IGreetPlugin;
class QPluginLoader;

// ============================================================================
//  QTCPluginLibraryManager
//
//  职责：扫描一个目录下的动态库，用 QPluginLoader 把符合 IGreetPlugin 接口的
//  插件加载进来，统一持有它们的生命周期，并对外提供查找/遍历/卸载。
//
//  设计要点：
//   - 只依赖接口 IGreetPlugin，不依赖任何具体插件类型 —— 这就是依赖倒置。
//   - QPluginLoader 与被加载的插件实例一一对应；卸载必须通过 loader->unload()，
//     不能 delete 插件指针（它的所有权在插件库内部）。
// ============================================================================
class QTCPluginLibraryManager : public QObject
{
    Q_OBJECT
public:
    explicit QTCPluginLibraryManager(QObject *parent = nullptr);
    ~QTCPluginLibraryManager() override;

    // 扫描 dirPath 下所有动态库并尝试加载，返回成功加载的插件个数。
    // 非动态库文件、不实现本接口的库都会被跳过（并发 pluginFailed 信号）。
    //
    // allowedLanguages 非空时，先读 metaData()（不实例化，成本低）里的 "language"
    // 字段做预筛选：不在名单里的库直接跳过、连 instance() 都不调用，
    // 用于"现场只需要哪几种插件就只装哪几种"这类场景（如不同变电站类型）。
    int loadPlugins(const QString &dirPath, const QStringList &allowedLanguages = {});

    // 已成功加载的插件接口列表。
    QList<IGreetPlugin *> plugins() const { return m_plugins; }

    // 按语言标识查找，找不到返回 nullptr。
    IGreetPlugin *pluginByLanguage(const QString &language) const;

    // 按语言查找，找不到时降级返回 defaultLanguage 对应的插件（仍找不到才返回 nullptr）。
    // 用于"现场类型没有精确匹配的插件时，用通用实现兜底"的场景。
    IGreetPlugin *pluginByLanguageOrDefault(const QString &language, const QString &defaultLanguage) const;

    // 卸载全部插件，释放动态库。
    void unloadAll();

signals:
    void pluginLoaded(const QString &name, const QString &version, const QString &file);
    // 真正尝试加载（instance()/qobject_cast）失败：库损坏、IID 不匹配、接口版本过期等。
    void pluginFailed(const QString &file, const QString &reason);
    // 被 allowedLanguages 预筛选跳过：连 instance() 都没调用，成本最低的一种跳过。
    void pluginSkipped(const QString &file, const QString &reason);

private:
    QList<QPluginLoader *> m_loaders;   // 与 m_plugins 一一对应
    QList<IGreetPlugin *>  m_plugins;
};
