///////////////////////////////////////////////////////////////////////////////
// 文件名: HttpServer.h
// 模块: httpd
// 功能描述: 基于 cpp-httplib 的本地 HTTP 服务（端口 8080）
//           1) 托管 Vue SPA 静态文件（webui/dist）
//           2) 提供 /api/* JSON 接口（委托 IBackendApi）
//           3) 提供 /api/images/:id/thumb|full 图片字节流（解密 .krf）
// 作者: PhotoNest Team
// 创建日期: 2026-07-16
// 修改记录:
//   2026-07-16  PhotoNest Team  初始创建
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include <string>
#include "BackendApi.h"

/// @brief 本地 HTTP 服务
/// @details 使用 cpp-httplib（HTTP_ONLY 模式，无需 OpenSSL）监听 127.0.0.1:8080。
///          显式路由优先于静态挂载点；SPA history 模式回退到 index.html。
class HttpServer {
public:
    /// @brief 构造
    /// @param[in] api 后端数据访问实现（生命周期由调用方管理）
    explicit HttpServer(IBackendApi* api);

    ~HttpServer();

    /// @brief 启动服务
    /// @param[in] host 监听地址（建议 127.0.0.1）
    /// @param[in] port 监听端口（8080）
    /// @param[in] www_root Vue 构建产物目录（webui/dist）
    /// @return true 启动成功；false 端口占用等
    bool Start(const std::string& host, int port, const std::string& www_root);

    /// @brief 停止并等待退出
    void Stop();

    /// @brief 是否正在运行
    bool IsRunning() const { return running_; }

private:
    void RegisterRoutes(const std::string& www_root);

    IBackendApi* api_ = nullptr;
    void* svr_ = nullptr;     ///< 实际为 httplib::Server*（前置声明避免暴露依赖）
    bool running_ = false;
};
