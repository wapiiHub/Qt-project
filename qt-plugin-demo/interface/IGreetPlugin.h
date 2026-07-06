#pragma once
#include <QString>
#include <QtPlugin>

// ============================================================================
//  插件接口（契约）—— host 和插件双方都只依赖这个头文件。
//
//  这是 Qt 插件机制的核心：一个纯虚基类。host 通过它调用插件，
//  插件通过继承它来提供实现。两边在编译期都不知道对方的具体类型。
//
//  给它配上契约注释：说明每个函数的语义、边界，和“接口先行”里的做法一致。
// ============================================================================
class IGreetPlugin
{
public:
    virtual ~IGreetPlugin() = default;

    // 插件的人类可读名称，用于展示/日志。
    virtual QString name() const = 0;

    // 语言标识（如 "en" / "zh"），host 用它来按语言查找插件。
    // 约定：全小写、无空格。
    virtual QString language() const = 0;

    // 核心功能：对 who 生成一句问候语。who 为空时应返回一句通用问候，不得崩溃。
    virtual QString greet(const QString &who) const = 0;
};

// 接口的全局唯一标识（IID）。host 与插件必须完全一致，否则 qobject_cast 会失败。
// 末尾的 /1.0 是版本号：接口不兼容变更时递增，可让旧插件被安全拒绝加载。
#define IGreetPlugin_IID "com.zcs.demo.IGreetPlugin/1.0"

// 把接口登记到 Qt 元对象系统，使 qobject_cast<IGreetPlugin*>(obj) 可用。
Q_DECLARE_INTERFACE(IGreetPlugin, IGreetPlugin_IID)
