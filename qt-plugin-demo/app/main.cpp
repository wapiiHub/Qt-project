#include <QCoreApplication>
#include <QTextStream>

#include "QTCPluginLibraryManager.h"
#include "IGreetPlugin.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);

    QTCPluginLibraryManager manager;

    // 订阅加载过程的信号，实时打印结果
    QObject::connect(&manager, &QTCPluginLibraryManager::pluginLoaded,
                     [&](const QString &name, const QString &ver, const QString &file) {
        out << "  [OK]   " << name << "  v" << ver << "   <- " << file << '\n';
    });
    QObject::connect(&manager, &QTCPluginLibraryManager::pluginFailed,
                     [&](const QString &file, const QString &reason) {
        out << "  [FAIL] " << file << "  (" << reason << ")\n";
    });
    QObject::connect(&manager, &QTCPluginLibraryManager::pluginSkipped,
                     [&](const QString &file, const QString &reason) {
        out << "  [SKIP] " << file << "  (" << reason << ")\n";
    });

    // 插件目录：可执行文件同级的 plugins/ 子目录
    // 注意：legacy 插件也被编译进了这个目录（见 legacy.pro 的 DESTDIR），
    // 模拟"同一批部署产物里混进了一个没跟着接口升级重新编译的旧插件"。
    const QString pluginDir = QCoreApplication::applicationDirPath() + "/plugins";
    out << QStringLiteral("扫描插件目录: ") << pluginDir << "\n\n";

    out << QStringLiteral("== 场景一：全量加载（不限语言）==\n");
    const int n = manager.loadPlugins(pluginDir);
    out << QStringLiteral("共加载 ") << n << QStringLiteral(" 个插件（legacy 插件应因 IID 不匹配被 [FAIL]，")
        << QStringLiteral("这就是接口版本升级后、插件没跟着重编译时的真实报错方式：\n")
        << QStringLiteral("干净地被拒绝，而不是崩溃或调用出错）\n\n");

    // 用法一：遍历全部已加载插件
    out << QStringLiteral("== 遍历所有已成功加载的插件 ==\n");
    for (IGreetPlugin *p : manager.plugins())
        out << "  [" << p->language() << "] " << p->name()
            << "  ->  " << p->greet(QStringLiteral("ZCS")) << '\n';

    // 用法二：按语言查找特定插件
    out << QStringLiteral("\n== 按语言精确查找 ==\n");
    if (IGreetPlugin *zh = manager.pluginByLanguage(QStringLiteral("zh")))
        out << QStringLiteral("  找到 zh: ") << zh->greet(QStringLiteral("张三")) << '\n';
    else
        out << QStringLiteral("  未找到 zh 插件\n");

    // 用法三：找不到精确匹配时降级到默认插件（对应"现场类型没有专属插件时兜底"）
    out << QStringLiteral("\n== 按语言查找 + 默认插件兜底 ==\n");
    if (IGreetPlugin *fr = manager.pluginByLanguageOrDefault(QStringLiteral("fr"), QStringLiteral("en")))
        out << QStringLiteral("  未找到 fr 插件，降级用默认(en): ") << fr->greet(QStringLiteral("Guest")) << '\n';
    else
        out << QStringLiteral("  连默认插件都没有\n");

    manager.unloadAll();

    // 场景二：按 allowedLanguages 预筛选，模拟"某个变电站现场只需要中文插件"
    out << QStringLiteral("\n== 场景二：按现场类型预筛选（只装 zh，不实例化其他库）==\n");
    QTCPluginLibraryManager stationManager;
    QObject::connect(&stationManager, &QTCPluginLibraryManager::pluginLoaded,
                     [&](const QString &name, const QString &ver, const QString &file) {
        out << "  [OK]   " << name << "  v" << ver << "   <- " << file << '\n';
    });
    QObject::connect(&stationManager, &QTCPluginLibraryManager::pluginFailed,
                     [&](const QString &file, const QString &reason) {
        out << "  [FAIL] " << file << "  (" << reason << ")\n";
    });
    QObject::connect(&stationManager, &QTCPluginLibraryManager::pluginSkipped,
                     [&](const QString &file, const QString &reason) {
        out << "  [SKIP] " << file << "  (" << reason << ")\n";
    });
    stationManager.loadPlugins(pluginDir, {QStringLiteral("zh")});
    out << QStringLiteral("该现场共加载 ") << stationManager.plugins().size() << QStringLiteral(" 个插件")
        << QStringLiteral("（english 插件因不在 allowedLanguages 里被 [SKIP]，连 instance() 都没调用；")
        << QStringLiteral("legacy 插件仍会尝试 instance() 后因 IID 不匹配被 [FAIL]）\n");

    out.flush();
    return 0;   // 演示程序：跑完即退出（析构时 manager 会自动卸载全部插件）
}
