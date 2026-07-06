# Qt 插件开发详解 —— 以 qt-plugin-demo 为例

本文档详细讲解 `qt-plugin-demo` 工程的结构、原理，以及 Qt 插件机制里
`Q_DECLARE_INTERFACE`、`Q_OBJECT`、`Q_INTERFACES`、`Q_PLUGIN_METADATA`
这几个核心宏各自的作用。目标是让你不仅会跑这个 demo，还能照着它在自己的项目里
落地"接口先行 + 运行时按需加载"的插件架构。

---

## 目录

1. [这个 demo 解决什么问题](#1-这个-demo-解决什么问题)
2. [目录结构](#2-目录结构)
3. [构建与运行](#3-构建与运行)
4. [核心概念：Qt 插件的四块拼图](#4-核心概念qt-插件的四块拼图)
   - 4.1 接口：纯虚基类 + `Q_DECLARE_INTERFACE`
   - 4.2 插件类：`Q_OBJECT` / `Q_INTERFACES` / `Q_PLUGIN_METADATA`
   - 4.3 插件工程：`CONFIG += plugin`
   - 4.4 加载端：`QPluginLoader`
5. [三个场景逐行拆解](#5-三个场景逐行拆解)
6. [完整调用链路（从磁盘上的 .dll 到一句问候语）](#6-完整调用链路从磁盘上的-dll-到一句问候语)
7. [常见坑 / FAQ](#7-常见坑--faq)
8. [如何新增一个插件](#8-如何新增一个插件)
9. [与手搓 QLibrary 方案的对比](#9-与手搓-qlibrary-方案的对比)

---

## 1. 这个 demo 解决什么问题

一句话："host 程序在**编译期完全不知道**具体有哪些实现，运行时才去磁盘扫描、
按需加载、按类型选用。" 典型应用场景（也是本项目讨论的出发点）：

> 同一套主程序，不同变电站/现场，需要替换不同的协议解析/业务实现，
> 且不同现场部署的插件数量、种类不完全一样，还要有找不到匹配实现时的默认兜底。

demo 里用"问候语插件"（中文/英文）做了一个最小但完整的类比：
`host` 只认识 `IGreetPlugin` 这一个接口，`greet_chinese.dll` / `greet_english.dll`
是两个互相替换的实现，谁在，谁被扫到，就用谁。

## 2. 目录结构

```
qt-plugin-demo/
├── qt-plugin-demo.pro              # 顶层 subdirs 工程
├── interface/
│   └── IGreetPlugin.h              # 插件接口（host 与插件共用的唯一契约）
├── plugins/
│   ├── english/                    # 正常插件 → greet_english.dll
│   │   ├── english.pro
│   │   ├── EnglishPlugin.{h,cpp}
│   │   └── english.json
│   ├── chinese/                    # 正常插件 → greet_chinese.dll
│   │   ├── chinese.pro
│   │   ├── ChinesePlugin.{h,cpp}
│   │   └── chinese.json
│   └── legacy_chinese/             # 故意"过期"的插件，用来演示接口版本不匹配
│       ├── legacy_chinese.pro
│       ├── IGreetPluginLegacy.h    # 接口的旧快照（IID 停在 /0.9）
│       ├── LegacyChinesePlugin.{h,cpp}
│       └── legacy.json
├── app/
│   ├── app.pro
│   ├── QTCPluginLibraryManager.{h,cpp}   # 插件管理器：扫描/筛选/加载/查找/卸载
│   └── main.cpp                          # 三段式使用示例
└── bin/                             # 构建产物（qmake/make 自动生成）
    ├── greet-host(.exe)
    └── plugins/                     # english、chinese、legacy_chinese 三个库都落在这里
```

**关键点**：`interface/IGreetPlugin.h` 是全工程唯一的"契约"。`app/` 和
`plugins/*/` 各自独立编译成不同的二进制（1 个可执行文件 + 3 个动态库），
彼此之间**没有编译期依赖**，只有运行时通过 `QPluginLoader` 发生关系。

## 3. 构建与运行

```bash
# 用你机器上的 Qt5 或 Qt6 + 对应编译器都可以，demo 已在 Qt 6.8.3 MinGW 验证通过
mkdir build && cd build
qmake ../qt-plugin-demo.pro
make -j4          # Windows 下用 mingw32-make

./bin/greet-host        # Linux/Mac
bin\greet-host.exe      # Windows（记得把 Qt 的 bin 目录加到 PATH，或用 windeployqt）
```

预期输出（节选，完整版见第 5 节）：

```
== 场景一：全量加载（不限语言）==
  [OK]   中文问候  v1.0   <- greet_chinese.dll
  [OK]   English Greeter  v1.0   <- greet_english.dll
  [FAIL] greet_legacy_chinese.dll  (不是 IGreetPlugin 插件（IID 不匹配）)
```

## 4. 核心概念：Qt 插件的四块拼图

Qt 的插件机制由四个部分拼起来：**接口**、**插件类**、**插件工程配置**、
**加载端**。缺一不可，下面逐个拆解涉及的宏。

### 4.1 接口：纯虚基类 + `Q_DECLARE_INTERFACE`

`interface/IGreetPlugin.h`：

```cpp
#pragma once
#include <QString>
#include <QtPlugin>

class IGreetPlugin
{
public:
    virtual ~IGreetPlugin() = default;
    virtual QString name() const = 0;
    virtual QString language() const = 0;
    virtual QString greet(const QString &who) const = 0;
};

#define IGreetPlugin_IID "com.zcs.demo.IGreetPlugin/1.0"
Q_DECLARE_INTERFACE(IGreetPlugin, IGreetPlugin_IID)
```

要点：

- **接口本身是普通 C++ 纯虚基类**，不继承 `QObject`，这是 Qt 插件接口的标准写法
  （接口类保持"轻"，谁来实现它才需要 `QObject`）。
- **`Q_DECLARE_INTERFACE(接口类名, IID字符串)`** 做了两件事：
  1. 把 `接口类名` 登记进 Qt 的元对象系统，使得 `qobject_cast<接口类名*>(obj)`
     可以工作（否则 `qobject_cast` 只认识 `QObject` 继承体系里已知的类型）。
  2. 把这个字符串 IID（Interface ID）跟这个 C++ 类型**在当前编译单元里**绑定起来。
     之后 `qobject_cast` 在做类型转换时，本质上是在比较"调用方(host) 编译时
     绑定的 IID"和"被转换对象 (插件) 编译时绑定的 IID"这两个字符串是否相等。
- **IID 字符串里的 `/1.0` 是版本号**，纯粹是约定俗成的写法，Qt 本身只把整个
  字符串当普通文本比较，并不会解析版本号做语义化判断。但正因为是"整串比较"，
  只要你把版本号递增（比如接口加了新的纯虚函数、改了某个方法的语义），
  没跟着重新编译的旧插件会因为 IID 整串不相等而被拒绝——demo 里的
  `legacy_chinese` 插件就是靠这个机制被识别出来的（细节见第 5 节场景一）。

> **常见误区**：以为 IID 只是给插件“打标签”用来分类，实际上它是
> `qobject_cast` 判定类型是否匹配的**唯一依据**，比较的是**字符串**，
> 不是类名、不是内存布局。这也是为什么 demo 里 legacy 插件的类名、方法签名
> 都和正常插件一模一样，只有 IID 尾号不同，也照样会被拒绝加载。

### 4.2 插件类：`Q_OBJECT` / `Q_INTERFACES` / `Q_PLUGIN_METADATA`

`plugins/chinese/ChinesePlugin.h`：

```cpp
#pragma once
#include <QObject>
#include "IGreetPlugin.h"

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
```

逐个宏讲清楚：

- **`Q_OBJECT`**
  必须写在任何要用 Qt 元对象系统（signal/slot、`qobject_cast`、属性系统……）的
  类里。插件类要能被 `qobject_cast` 成接口指针，必须先是一个 `QObject`。
  这也是为什么插件类要**多继承** `QObject` 和 `IGreetPlugin`——接口本身不带
  `QObject`，元对象能力得靠这边补上。

- **`Q_INTERFACES(IGreetPlugin)`**
  告诉 moc（Meta-Object Compiler）："`ChinesePlugin` 实现了 `IGreetPlugin` 这个
  接口"。moc 会据此生成 `qt_metacast()` 的重载代码，里面会拿本类知道的
  `IGreetPlugin` 的 IID（来自它 `#include` 的那份 `IGreetPlugin.h` 里的
  `Q_DECLARE_INTERFACE`）跟外部请求转换时传入的 IID 做比较。
  **可以多写几个**：如果一个插件类同时实现多个接口，`Q_INTERFACES(IfaceA IfaceB)`
  即可，用空格分隔。

- **`Q_PLUGIN_METADATA(IID "..." FILE "xxx.json")`**
  这个宏是给 **`CONFIG += plugin`（插件工程）** 用的，跟 `Q_INTERFACES` 是两码事，
  容易搞混：
  - `IID` 参数：告诉 Qt 构建系统"这个库导出的插件对象对应哪个接口 IID"，
    最终会被写进这个动态库的**插件元数据**里（不是运行期读头文件算出来的，
    是 moc/qmake 在编译期生成并嵌入二进制的一段 JSON）。
  - `FILE "xxx.json"` 参数：可选，指向一份你自己写的 JSON 文件，
    里面随便加什么自定义字段都行（demo 里放了 `name`/`language`/`version`/`author`）。
    这份 JSON 的内容会被**原样嵌进** `Q_PLUGIN_METADATA` 生成的元数据里，
    可以用 `QPluginLoader::metaData()` 在**不实例化插件对象**的前提下读出来
    （细节见 4.4）。

  一个类里**最多只能有一个** `Q_PLUGIN_METADATA`，因为它是"声明这个动态库
  导出的顶层插件对象是谁"，不是"声明它实现了哪些接口"（那是
  `Q_INTERFACES` 的事）。

### 4.3 插件工程：`CONFIG += plugin`

`plugins/chinese/chinese.pro`：

```qmake
TEMPLATE  = lib
CONFIG   += plugin c++11
TARGET    = greet_chinese
DESTDIR   = $$PWD/../../bin/plugins
```

- `TEMPLATE = lib` + `CONFIG += plugin`：告诉 qmake 这是一个**插件形式的共享库**。
  和普通 `TEMPLATE = lib`（不加 `plugin`）的区别主要在于：Qt 会针对插件做一些
  额外处理（比如导出符号的方式、调试信息的组织），并且这类库不会被当成
  "供其他工程静态/动态链接的普通库"，而是**只期望被 `QPluginLoader` 在运行时
  加载**，其他工程不应该在编译期直接链接它。
- `DESTDIR` 把所有插件统一收拢到 `bin/plugins/`，方便 host 用一个固定目录去扫描。

### 4.4 加载端：`QPluginLoader`

`app/QTCPluginLibraryManager.cpp` 里最核心的一段：

```cpp
QPluginLoader *loader = new QPluginLoader(fullPath, this);

// 1) 只读元数据，不 dlopen 真正的库代码，成本很低
const QJsonObject meta = loader->metaData().value("MetaData").toObject();

// 2) 触发真正的 dlopen + 构造插件对象（惰性，只做一次）
QObject *instance = loader->instance();

// 3) 类型安全的转换：IID 不匹配就是 nullptr，不是崩溃
IGreetPlugin *plugin = qobject_cast<IGreetPlugin *>(instance);
```

- **`QPluginLoader::metaData()`**：只解析动态库文件头里嵌入的元数据段
  （`Q_PLUGIN_METADATA` 编译期生成的那份 JSON），**不会执行库里任何代码**，
  也就不会触发静态初始化、不会分配插件对象。这一步的返回值结构大致是：
  ```json
  {
    "IID": "com.zcs.demo.IGreetPlugin/1.0",
    "className": "ChinesePlugin",
    "version": 393216,
    "debug": false,
    "MetaData": { "name": "中文问候", "language": "zh", "version": "1.0", "author": "ZCS" }
  }
  ```
  注意顶层的 `"MetaData"` 键才是你自己 `FILE "chinese.json"` 里写的内容，
  外层的 `"IID"`/`"className"`/`"version"`/`"debug"` 是 Qt 自动生成的。
  这就是为什么代码里要 `.value("MetaData").toObject()` 再取 `language` 字段。

- **`QPluginLoader::instance()`**：第一次调用时才真正 `dlopen`/`LoadLibrary`
  这个文件、执行库的静态初始化、并构造出插件对象（返回 `QObject*`）。
  多次调用 `instance()` 只会返回同一个缓存的实例，不会重复构造。

- **`qobject_cast<IGreetPlugin*>(instance)`**：把 `QObject*` 转成接口指针。
  转换成功的前提是：这个对象所在类的 `Q_INTERFACES` 声明的 IID，和调用方
  这里 `qobject_cast<IGreetPlugin*>` 编译时绑定的 IID **字符串完全一致**。
  不一致就返回 `nullptr`——这正是 legacy 插件被拒绝的根本原因。

- **卸载**：`loader->unload()`，**不能 `delete` 插件指针**。插件对象的内存
  由动态库自己管理，`unload()` 会先析构这个对象再真正释放动态库映射，
  顺序反了会用悬空指针，是常见的插件相关崩溃原因。

## 5. 三个场景逐行拆解

`main.cpp` 演示了三个场景，分别对应此前讨论的三个真实需求。

### 场景一：全量加载 —— 验证"接口版本没跟着升级"会怎样

```cpp
const int n = manager.loadPlugins(pluginDir);
```

`bin/plugins/` 目录里同时放着 `greet_chinese.dll`、`greet_english.dll`、
`greet_legacy_chinese.dll` 三个库。扫描结果：

```
[OK]   中文问候  v1.0   <- greet_chinese.dll
[OK]   English Greeter  v1.0   <- greet_english.dll
[FAIL] greet_legacy_chinese.dll  (不是 IGreetPlugin 插件（IID 不匹配）)
```

`greet_legacy_chinese.dll` 是故意用 `plugins/legacy_chinese/IGreetPluginLegacy.h`
（一份 IID 写死为 `/0.9` 的旧接口快照）编译出来的，模拟"公共接口头文件已经升级到
`/1.0`，但这个插件目录没有跟着重新编译"的真实场景。运行结果证明：
**这种情况下 `qobject_cast` 会干净地返回 `nullptr`，`instance()` 拿到的对象
不是 `nullptr`（库确实加载成功了，对象也确实构造出来了），但转换失败，
表现为清晰的 `[FAIL]` 日志，而不是调用到不存在的方法、或者内存越界崩溃。**

### 场景二：按现场类型预筛选 —— 对应"不同变电站装不同插件"

```cpp
stationManager.loadPlugins(pluginDir, {QStringLiteral("zh")});
```

```
[OK]   中文问候  v1.0   <- greet_chinese.dll
[SKIP] greet_english.dll  (语言 'en' 不在本次允许列表内，跳过（未实例化）)
[FAIL] greet_legacy_chinese.dll  (不是 IGreetPlugin 插件（IID 不匹配）)
```

这里体现了 `metaData()` 和 `instance()` 分离的价值：`english.dll` 是先读了
`metaData()` 里的 `language` 字段发现不在允许列表里，**直接跳过，
没有调用 `instance()`**（也就没有真正 `dlopen` 这个库）。日志里专门用
`[SKIP]`（预筛选跳过，代价最低）和 `[FAIL]`（真正尝试加载后失败）区分开，
方便排查问题时一眼看出"是我们主动没装，还是它加载失败了"。

### 场景三：默认插件兜底 —— 对应"现场没有专属实现时降级"

```cpp
manager.pluginByLanguageOrDefault(QStringLiteral("fr"), QStringLiteral("en"));
```

```
未找到 fr 插件，降级用默认(en): Hello, Guest! Welcome to the Qt plugin world.
```

先按 `fr` 精确查找，找不到就退回到调用方指定的默认语言（这里是 `en`）。
在真实项目里，这个"默认语言"可以换成"通用协议解析器"、"标准业务规则实现"
之类的兜底插件，保证现场类型识别失败时程序仍能工作，而不是直接报错退出。

## 6. 完整调用链路（从磁盘上的 .dll 到一句问候语）

```
qmake/make
  └─ 编译出 greet_chinese.dll / greet_english.dll / greet_legacy_chinese.dll
       （各自内嵌 Q_PLUGIN_METADATA 生成的元数据段）
  └─ 编译出 greet-host(.exe)
       （只 #include interface/IGreetPlugin.h，完全不知道上面三个库的存在）

运行 greet-host
  └─ QDir 扫描 bin/plugins/ 目录，逐个文件判断 QLibrary::isLibrary()
       └─ new QPluginLoader(文件路径)
            └─ loader->metaData()          # 读元数据段，不执行代码
                 └─ 按需：与 allowedLanguages 比对，不匹配就 SKIP，不再往下走
            └─ loader->instance()          # 触发 dlopen + 构造插件对象
                 └─ 失败 or 返回 QObject*
            └─ qobject_cast<IGreetPlugin*>(obj)   # IID 比较
                 └─ 不匹配 -> nullptr -> FAIL
                 └─ 匹配   -> 存入 m_plugins，可以调用 greet()/name()/language()
  └─ 业务代码全程只认 IGreetPlugin* 接口指针
```

## 7. 常见坑 / FAQ

**Q: 为什么插件类要同时继承 `QObject` 和接口类，接口本身不能直接继承 `QObject` 吗？**
可以让接口继承 `QObject`，但**不建议**：一旦接口继承了 `QObject`，接口本身也得走
moc 处理，且所有实现类只能单继承这一条 `QObject` 链，会限制接口的组合方式。
Qt 官方推荐的写法就是 demo 里这样：接口保持纯虚基类，实现类多继承
`QObject` + 若干个接口。

**Q: `Q_INTERFACES` 和 `Q_PLUGIN_METADATA` 里都写了 IID，是不是重复了？**
不是同一件事：`Q_INTERFACES` 影响的是**运行期 `qobject_cast` 怎么判断类型**
（编译进这个类的 `qt_metacast` 实现里）；`Q_PLUGIN_METADATA` 的 IID 影响的是
**这个动态库对外声明的插件元数据**（外部工具/`QPluginLoader::metaData()`
读到的东西）。正常情况下两处写的 IID 字符串应该完全一致（本 demo 里都用同一个
宏 `IGreetPlugin_IID`，从源头上保证不会写岔）。

**Q: IID 版本号改了，是不是所有插件都要重新编译？**
是的，这正是版本号机制的意义——**强制**所有插件跟着升级重新编译，而不是允许
"看起来能跑但语义已经不对"的旧插件混进来被无声无息地接受。升级 IID 版本号
应该和"接口发生了不兼容变更"（加纯虚函数、改方法语义、改参数类型）同步进行，
而不是每次任何改动都升。

**Q: 这套机制能防止"DLL 编了、上层没跟着编"这个问题吗？**
不能防止它**发生**（那是构建依赖声明的问题，参见 `.pro` 里 `SUBDIRS`/`DEPENDS`），
但能让它**发生后的表现变干净**：从"运行时调用不存在的方法/内存错乱"变成
"加载时清晰的 `[FAIL]` + `errorString()`"。这也是 demo 里 legacy 插件场景
要证明的事。

**Q: 插件和 host 可以用不同版本的 Qt 或不同编译器编译吗？**
不可以。`QPluginLoader` 底层是 `dlopen`/`LoadLibrary`，对 ABI 极其敏感：
host 和所有插件必须用**同一个 Qt 版本 + 同一个编译器 + 同样的 Debug/Release
配置**编译，否则轻则加载失败，重则运行时崩溃且很难定位。这一条无法用代码
保证，只能写进团队的构建规范里。

**Q: 插件目录要放哪？运行时怎么找到它？**
demo 里是显式传一个绝对路径给 `loadPlugins()`（`applicationDirPath() + "/plugins"`），
这是最简单可控的做法。Qt 也支持通过 `QCoreApplication::addLibraryPath()`/
`qt.conf` 配置插件搜索路径，但那一套主要是给 Qt 自己的官方插件体系
（图片格式、平台插件等）用的，业务插件建议还是自己维护一个明确的目录 + 扫描逻辑，
路径的确定性优先于"自动发现"的便利性，尤其是在部署环境比较特殊
（比如只读根文件系统、多现场差异化部署）的场合。

## 8. 如何新增一个插件

以新增一个"日语问候插件"为例：

1. 新建目录 `plugins/japanese/`。
2. 写 `JapanesePlugin.h`：`#include "IGreetPlugin.h"`，
   ```cpp
   class JapanesePlugin : public QObject, public IGreetPlugin
   {
       Q_OBJECT
       Q_PLUGIN_METADATA(IID IGreetPlugin_IID FILE "japanese.json")
       Q_INTERFACES(IGreetPlugin)
   public:
       QString name() const override;
       QString language() const override;   // 返回 "ja"
       QString greet(const QString &who) const override;
   };
   ```
3. 写 `JapanesePlugin.cpp` 实现三个方法。
4. 写 `japanese.json`：`{"name": "...", "language": "ja", "version": "1.0", "author": "..."}`。
5. 照抄 `chinese.pro` 写一份 `japanese.pro`，改 `TARGET = greet_japanese`，
   **`.pro` 文件名必须和子目录同名**（qmake `SUBDIRS` 机制的约定，
   demo 早期版本就因为这个踩过坑：`legacy_chinese/` 目录下的 `.pro` 一开始叫
   `legacy.pro`，被 qmake 按约定去找 `legacy_chinese.pro` 而找不到，
   报错 `Cannot find file`，后来改名才修复）。
6. 在顶层 `qt-plugin-demo.pro` 的 `SUBDIRS` 里加一行 `plugins_japanese`，
   设置 `plugins_japanese.subdir = plugins/japanese`，并加进 `app.depends`。
7. `qmake && make`，新插件会自动出现在 `bin/plugins/` 里，
   **`app/` 下的任何代码都不需要改一行**。

## 9. 与手搓 QLibrary 方案的对比

| | 手搓 `QLibrary` + `resolve()` | `QPluginLoader` + 接口 |
|---|---|---|
| 符号缺失 | `resolve()` 返回 `nullptr`，不检查就是未定义行为 | `qobject_cast` 干净返回 `nullptr` |
| ABI/版本不匹配（符号名对但语义变了） | 完全发现不了，运行时可能内存错乱 | 通过 IID 字符串比较，直接识别并拒绝 |
| 类型安全 | 无，全靠函数指针类型手动对齐 | 编译期由 `Q_DECLARE_INTERFACE`/`Q_INTERFACES` 保证 |
| 元数据/能力发现 | 需要自己设计协议（比如约定导出一个 `getInfo()` 函数） | `Q_PLUGIN_METADATA(FILE ...)` + `metaData()`，不实例化即可读 |
| 生命周期管理 | 自己维护 `QMap<QString, QLibrary*>`，卸载时机、重复卸载都要自己把关 | `QPluginLoader` 自带引用计数和 `unload()` 语义 |

结论和此前讨论一致：**迁移方向是对的**，但要注意迁移的是"机制"，不是简单地
把 `QLibrary` 换成 `QPluginLoader` 的类名——真正的收益来自于把裸函数指针协议
换成"纯虚接口 + IID 版本化"这一整套约定，如果只换 API 不换设计，收益会大打折扣。
