# httpd — 本地 HTTP 服务（端口 8080）

基于 **cpp-httplib**（单头文件、`CPPHTTPLIB_HTTP_ONLY` 模式，无需 OpenSSL）的嵌入式 HTTP 服务。
它同时承担两件事：

1. 托管 Vue SPA 的构建产物（`webui/dist/`）。
2. 提供 `/api/*` JSON 接口与图片字节流，后端逻辑通过 `IBackendApi` 抽象接口注入。

> 这一层**完全取代**原来的 CEF 自定义协议 `nest1.pc` / `nest2.pc` 与 `mygetfunc` 服务端生成 HTML 的方案。

## 目录

```
httpd/
├── BackendApi.h      # 抽象接口（IBackendApi）
├── HttpServer.h
├── HttpServer.cpp    # cpp-httplib 路由实现（含 SPA 静态回退）
├── SchemeBackend.h   # IBackendApi 真实实现（.krf 解密 + 文件系统枚举）
├── SchemeBackend.cpp
├── thirdparty/
│   └── httplib.h     # cpp-httplib 单头文件（运行 fetch_deps.ps1 获取）
└── README.md
```

## 接入 cpp-httplib

1. 在本仓库根目录运行 `.\fetch_deps.ps1`（需联网），把 `httplib.h` 下载到 `httpd/thirdparty/`。
   或手动从 https://github.com/yhirose/cpp-httplib 取 `httplib.h` 放到该目录。
2. 预处理器已定义 `CPPHTTPLIB_HTTP_ONLY`（关闭 HTTPS，localhost 无需 TLS）。
3. 编译时链接 `ws2_32.lib`、`crypt32.lib`、`wsock32.lib`（Windows），用 C++17（`/std:c++17`）。

## 后端实现（SchemeBackend）

`SchemeBackend : public IBackendApi` 是 Vue SPA 的真实数据源，**替代**原 `mygetfunc` 的 HTML 服务端渲染：

- **图片读取**：直接读取 `data1/`（公开）或 `data2/`（私有）下的 `.krf` 文件。
  文件结构 = 8 字节 `DeHeader`（含 `type` 与 `offset`）+ 可选 Blowfish 密文。
  `type != 0` 时用 `CBlowfish::Decrypt` 还原原图（仅引入 `photol/Blowfish.*`，不链接整个 photol DLL）。
- **图库/图片列表**：枚举 `dataDir` 下的目录与 `.krf` 文件（不依赖 scheme DLL / DB 初始化，更轻量稳健）。
- **实验开关**：`GetFlags` / `SetFlags` 持久化到 `appData/flags.json`。
- **MIME**：由去 `.krf` 后的原始扩展名推断。

```cpp
// 在 webview2_host/MainWindow.cpp 中：
auto* backend = new SchemeBackend(appData, "123456", /*isPrivate=*/false);
HttpServer server(backend);
server.Start("127.0.0.1", 8080, L"webui/dist");
// 随后 WebView2 导航到 http://localhost:8080
```

## 线程安全

cpp-httplib 默认多线程处理请求。`SchemeBackend` 当前以只读方式枚举文件系统 / 读取图片，
`CBlowfish` 实例在 `SchemeBackend` 构造时创建并被多线程共享——由于解密是纯函数式（无实例状态），
并发调用安全。`Upload` 写入时建议后续加锁（见代码注释）。

## 已知占位 / 后续

- `Upload` 当前以 `type=0`（不加密）直接写 `.krf`，未接入原 `photol` 缩略图/加密管线。
- 与旧 `scheme` DLL 的数据库（标签、拍摄时间等元数据）未打通——v1 通过解码原图头获取宽高，
  标签/时间后续可接 `CDataSrv` / `Cimagedal` 单例补充。
- 本模块在沙箱中**未编译**（无 MSBuild / VS 环境），请在 Visual Studio 中验证。
