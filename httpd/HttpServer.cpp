///////////////////////////////////////////////////////////////////////////////
// 文件名: HttpServer.cpp
// 模块: httpd
// 功能描述: HttpServer 实现（cpp-httplib）
// 作者: PhotoNest Team
// 创建日期: 2026-07-16
// 修改记录:
//   2026-07-16  PhotoNest Team  初始创建
///////////////////////////////////////////////////////////////////////////////

#include "HttpServer.h"

#include <memory>
#include <thread>
#include <vector>
#include <fstream>
#include <sstream>
#include <cstdlib>

// cpp-httplib 单头文件，HTTP_ONLY 模式（无需 OpenSSL）。
// 将 httplib.h 放在本目录或加入 include 路径。
#include "httplib.h"

namespace {

// 统一设置 JSON 响应
void Json(httplib::Response& res, const std::string& body, int status = 200) {
    res.status = status;
    res.set_header("Content-Type", "application/json; charset=utf-8");
    res.set_content(body, "application/json");
}

void Error(httplib::Response& res, const std::string& msg, int status) {
    Json(res, "{\"error\":\"" + msg + "\"}", status);
}

// 扩展名 -> MIME（用于 SPA 静态资源）
std::string MimeOf(const std::string& path) {
    auto dot = path.find_last_of('.');
    if (dot == std::string::npos) return "application/octet-stream";
    std::string ext = path.substr(dot + 1);
    for (auto& c : ext) c = (char)::tolower(c);
    if (ext == "html") return "text/html; charset=utf-8";
    if (ext == "js")   return "application/javascript; charset=utf-8";
    if (ext == "css")  return "text/css; charset=utf-8";
    if (ext == "json") return "application/json; charset=utf-8";
    if (ext == "svg")  return "image/svg+xml";
    if (ext == "png")  return "image/png";
    if (ext == "jpg" || ext == "jpeg") return "image/jpeg";
    if (ext == "gif")  return "image/gif";
    if (ext == "webp") return "image/webp";
    if (ext == "ico")  return "image/x-icon";
    if (ext == "woff2")return "font/woff2";
    if (ext == "woff") return "font/woff";
    if (ext == "ttf")  return "font/ttf";
    if (ext == "map")  return "application/json";
    return "application/octet-stream";
}

// 尝试以二进制读取并发送静态文件；返回 false 表示不存在
bool ServeFile(httplib::Response& res, const std::string& root, const std::string& rel) {
    std::string p = root;
    if (!p.empty() && p.back() != '/' && p.back() != '\\') p += '/';
    // 规整相对路径，避免越界
    if (rel.empty() || rel == "/" || rel.back() == '/') p += "index.html";
    else p += rel;
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    std::stringstream ss; ss << f.rdbuf();
    std::string body = ss.str();
    res.set_header("Content-Type", MimeOf(p).c_str());
    res.set_content(std::move(body), MimeOf(p).c_str());
    return true;
}

}  // namespace

HttpServer::HttpServer(IBackendApi* api) : api_(api) {}

HttpServer::~HttpServer() {
    Stop();
}

void HttpServer::RegisterRoutes(const std::string& www_root) {
    auto* svr = static_cast<httplib::Server*>(svr_);

    // ---- 库状态 ----
    svr->Get("/api/status", [this](const httplib::Request&, httplib::Response& res) {
        StatusInfo s = api_->GetStatus();
        std::string body = "{\"galleries\":" + std::to_string(s.galleries) +
            ",\"images\":" + std::to_string(s.images) +
            ",\"storage\":\"" + s.storage + "\"" +
            ",\"version\":\"" + s.version + "\"}";
        Json(res, body);
    });

    // ---- 图库列表（精确路径优先） ----
    svr->Get("/api/galleries", [this](const httplib::Request&, httplib::Response& res) {
        Json(res, api_->ListGalleries());
    });

    // ---- 图片列表（分页，特异性优先于 /api/galleries/(.+)） ----
    svr->Get("/api/galleries/(.+)/images", [this](const httplib::Request& req, httplib::Response& res) {
        int page = 1, size = 60;
        if (req.has_param("page")) page = std::max(1, std::atoi(req.get_param_value("page").c_str()));
        if (req.has_param("size")) size = std::max(1, std::atoi(req.get_param_value("size").c_str()));
        Json(res, api_->ListImages(req.matches[1], page, size));
    });

    // ---- 单图库信息 ----
    svr->Get("/api/galleries/(.+)", [this](const httplib::Request& req, httplib::Response& res) {
        Json(res, api_->GetGallery(req.matches[1]));
    });

    // ---- 图片字节流（解密 .krf，特异性优先于 /api/images/(.+)） ----
    svr->Get("/api/images/(.+)/(thumb|full)", [this](const httplib::Request& req, httplib::Response& res) {
        std::vector<uint8_t> out;
        std::string mime;
        if (api_->GetImageBytes(req.matches[1], req.matches[2], out, mime)) {
            res.set_header("Content-Type", mime.c_str());
            res.set_header("Cache-Control", "private, max-age=300");
            res.set_content(reinterpret_cast<const char*>(out.data()),
                            out.size(), mime.c_str());
        } else {
            Error(res, "image not found", 404);
        }
    });

    // ---- 单图元信息 ----
    svr->Get("/api/images/(.+)", [this](const httplib::Request& req, httplib::Response& res) {
        Json(res, api_->GetImage(req.matches[1]));
    });

    // ---- 搜索 ----
    svr->Get("/api/search", [this](const httplib::Request& req, httplib::Response& res) {
        int page = 1, size = 60;
        if (req.has_param("page")) page = std::max(1, std::atoi(req.get_param_value("page").c_str()));
        if (req.has_param("size")) size = std::max(1, std::atoi(req.get_param_value("size").c_str()));
        std::string q = req.has_param("q") ? req.get_param_value("q") : "";
        Json(res, api_->Search(q, page, size));
    });

    // ---- 上传（multipart） ----
    svr->Post("/api/galleries/([^/]+)/images", [this](const httplib::Request& req, httplib::Response& res) {
        const auto& files = req.files;
        auto it = files.find("file");
        if (it == files.end()) { Error(res, "no file field", 400); return; }
        const auto& f = it->second;
        std::vector<uint8_t> data(f.content.begin(), f.content.end());
        Json(res, api_->Upload(req.matches[1], f.filename, data));
    });

    // ---- 实验开关 ----
    svr->Get("/api/flags", [this](const httplib::Request&, httplib::Response& res) {
        Json(res, api_->GetFlags());
    });
    svr->Post("/api/flags", [this](const httplib::Request& req, httplib::Response& res) {
        Json(res, api_->SetFlags(req.body));
    });

    // ---- 静态资源 + SPA history 回退（替代 set_mount_point，避免遮蔽 /api 与 history 路由） ----
    svr->Get(R"(.*)", [www_root](const httplib::Request& req, httplib::Response& res) {
        if (req.path.compare(0, 4, "/api") == 0) { res.status = 404; return; }
        // 命中实际文件则发送；否则回退到 index.html（客户端路由）
        if (ServeFile(res, www_root, req.path)) return;
        std::string idx = www_root;
        if (!idx.empty() && idx.back() != '/' && idx.back() != '\\') idx += '/';
        idx += "index.html";
        std::ifstream f(idx, std::ios::binary);
        if (!f) { res.status = 404; return; }
        std::stringstream ss; ss << f.rdbuf();
        res.set_header("Content-Type", "text/html; charset=utf-8");
        res.set_content(ss.str(), "text/html");
    });
}

bool HttpServer::Start(const std::string& host, int port, const std::string& www_root) {
    if (running_) return false;
    svr_ = new httplib::Server();
    RegisterRoutes(www_root);

    // listen() 阻塞，放到独立线程。
    std::thread([this, host, port]() {
        static_cast<httplib::Server*>(svr_)->listen(host.c_str(), port);
    }).detach();

    running_ = true;
    return true;
}

void HttpServer::Stop() {
    if (svr_) {
        static_cast<httplib::Server*>(svr_)->stop();
        delete static_cast<httplib::Server*>(svr_);
        svr_ = nullptr;
    }
    running_ = false;
}
