#pragma once
#include <QString>
#include <QtPlugin>

// ============================================================================
//  这不是一个新接口，是"interface/IGreetPlugin.h 被 host 升级到 /1.0 之前"的
//  一份旧快照 —— 用来模拟真实场景：host 那边的公共接口头文件改了版本号，
//  但这个插件模块没有跟着重新编译（只是重新 link 了旧 .o，或者压根没人去碰它）。
//
//  故意让类名、方法签名都跟新接口完全一样，只有 IID 尾号不同（0.9 vs 1.0）。
//  这样才能验证：QPluginLoader + qobject_cast 能不能在这种"符号都对得上，
//  但其实是两个不同版本契约"的情况下,给出干净的拒绝，而不是崩溃或调用出错。
// ============================================================================
class IGreetPlugin
{
public:
    virtual ~IGreetPlugin() = default;
    virtual QString name() const = 0;
    virtual QString language() const = 0;
    virtual QString greet(const QString &who) const = 0;
};

// 关键：故意停留在旧版本号，模拟"接口头文件没同步更新"。
#define IGreetPlugin_IID "com.zcs.demo.IGreetPlugin/0.9"

Q_DECLARE_INTERFACE(IGreetPlugin, IGreetPlugin_IID)
