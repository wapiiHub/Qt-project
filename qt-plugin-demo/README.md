# Qt 插件机制示例：QTCPluginLibraryManager

一个最小但完整的 Qt 插件（QPluginLoader）示例，演示如何：
**定义接口 → 把实现编译成独立动态库 → host 在运行时按目录扫描加载。**

## 目录结构

```
qt-plugin-demo/
├── qt-plugin-demo.pro          # 顶层 subdirs 工程
├── interface/
│   └── IGreetPlugin.h          # 插件接口（host 与插件共用的唯一契约）
├── plugins/
│   ├── english/                # 英文问候插件 → libgreet_english.so
│   │   ├── english.pro
│   │   ├── EnglishPlugin.{h,cpp}
│   │   └── english.json        # 插件元数据（不实例化即可读取）
│   └── chinese/                # 中文问候插件 → libgreet_chinese.so
│       ├── chinese.pro
│       ├── ChinesePlugin.{h,cpp}
│       └── chinese.json
├── app/
│   ├── app.pro
│   ├── QTCPluginLibraryManager.{h,cpp}   # 插件管理器：扫描/加载/查找/卸载
│   └── main.cpp                          # 使用示例
└── bin/                        # 构建产物（自动生成）
    ├── greet-host              # 可执行文件
    └── plugins/                # 两个插件库落在这里，host 从此目录扫描
```

## 构建与运行

在你们的 WSL / Linux Qt5 环境里：

```bash
cd qt-plugin-demo
qmake            # 顶层 .pro，生成 Makefile
make -j4         # 依次编译两个插件库 + host
./bin/greet-host
```

预期输出：

```
扫描插件目录: /.../qt-plugin-demo/bin/plugins
  [OK]   English Greeter  v1.0   <- libgreet_english.so
  [OK]   中文问候  v1.0   <- libgreet_chinese.so
共加载 2 个插件

== 遍历所有插件 ==
  [en] English Greeter  ->  Hello, ZCS! Welcome to the Qt plugin world.
  [zh] 中文问候  ->  你好，ZCS！欢迎来到 Qt 插件的世界。

== 按语言查找 ==
  找到 zh: 你好，张三！欢迎来到 Qt 插件的世界。
  未找到 fr 插件（因为还没写法语插件——加一个库即可，host 无需改动）
```

## Qt 插件机制的三个关键点

1. **接口 = 纯虚基类 + 两个宏**
   - `Q_DECLARE_INTERFACE(IGreetPlugin, "com.zcs.demo.IGreetPlugin/1.0")`
     把接口登记进元对象系统，末尾的 `/1.0` 是版本号。
   - host 与插件必须用**完全一致的 IID**，否则 `qobject_cast` 返回 `nullptr`——
     这是插件机制的类型安全边界，也是版本隔离手段。

2. **插件 = QObject 子类 + 三个宏**
   - `Q_OBJECT`、`Q_INTERFACES(IGreetPlugin)`、
     `Q_PLUGIN_METADATA(IID IGreetPlugin_IID FILE "xxx.json")`。
   - `CONFIG += plugin` 让 qmake 把它编成动态库而不是可执行文件。

3. **加载 = QPluginLoader**
   - `loader.metaData()` 先读 json 元数据（**不实例化**，可用于加载前校验版本/能力）。
   - `loader.instance()` 惰性 `dlopen` + 构造插件对象。
   - `qobject_cast<IGreetPlugin*>(instance)` 拿到接口指针。
   - 卸载用 `loader.unload()`，**不要 `delete` 插件指针**（所有权在库内部）。

## 为什么这是“接口先行”的活教材

host（`QTCPluginLibraryManager` + `main`）从头到尾**只依赖 `IGreetPlugin` 接口**，
对 `EnglishPlugin` / `ChinesePlugin` 的存在一无所知。想新增一种语言，只要照着接口
再写一个动态库丢进 `bin/plugins/`，host 一行代码都不用改、甚至不用重新编译——
这正是「面向接口编程 + 依赖倒置」在框架层面的强制体现。

## 补充的三个场景（对应此前讨论但最初版本没覆盖的点）

1. **`plugins/legacy_chinese/`：接口版本没同步升级会怎样**

   这个插件故意 include 一份**旧快照**接口头（`IGreetPluginLegacy.h`，IID 停在
   `/0.9`），模拟"公共接口头文件已经升级到 `/1.0`，但这个插件目录没有跟着重新
   编译"——这正是你们实际遇到的"DLL 编了、上层调用方没跟着编"问题的插件版：
   `main.cpp` 把它和另两个正常插件放进**同一个** `bin/plugins/` 目录一起加载，
   运行时会看到它被干净地标为 `[FAIL] ... IID 不匹配`，而不是崩溃或调用出错。
   这证明了此前讨论的结论：**QPluginLoader 不能阻止"没重新编译"这件事本身
   发生（那是构建依赖问题，得靠 `.pro` 里的 `SUBDIRS`/`DEPENDS` 声明去修），
   但能把它的后果从"运行时未定义行为"改善成"加载时的清晰报错"**。

2. **`loadPlugins(dir, allowedLanguages)`：按现场类型预筛选**

   对应"不同变电站现场用不同插件"的真实需求。`QTCPluginLibraryManager` 现在
   会先读 `metaData()`（不实例化，成本很低）里的 `language` 字段，不在允许
   列表里的库直接跳过、**连 `instance()`/`dlopen` 都不触发**，而不是全量加载
   完再筛选。`main.cpp` 的"场景二"演示了只给某个现场装 `zh` 插件的效果。

3. **`pluginByLanguageOrDefault()`：默认兜底插件**

   现场类型没有精确匹配的插件时，降级用一个通用/默认实现，而不是直接报错或
   崩溃——这也是此前讨论里提到的、多现场适配必须要有的兜底机制。

## 这个 demo 依然没有、也不打算演示的东西

- **ABI / 编译器一致性**：host 和所有插件必须用同一个 Qt 版本、同一个编译器、
  同样的 Debug/Release 配置编译，这是 QPluginLoader 机制本身的硬要求，无法
  用代码演示，只能写进构建规范里靠流程约束。
- **构建依赖声明本身怎么修**：demo 里的 legacy 插件是*故意*手写出来的坏场景，
  用来证明失败表现会变好；但实际项目里"改了公共头文件、下游没重新编译"这个
  根因，要靠检查 `.pro` 里 `SUBDIRS`/`DEPENDS` 是否声明完整来解决，这个 demo
  不涉及。
