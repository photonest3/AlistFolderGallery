# AlistFolderGallery

> 一个基于 **C++ + Vue.js** 的开源图片画廊程序：自动从 Alist 挂载的 S3 网盘拉取照片到本地文件夹，通过 C++ 后端服务 + 编译好的 Vue 前端，一键部署你的私有照片墙。

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![C++](https://img.shields.io/badge/C++-17-00599C?logo=cplusplus&logoColor=white)](https://en.cppreference.com/w/)
[![Vue](https://img.shields.io/badge/Vue-3.x-42b883?logo=vue.js&logoColor=white)](https://vuejs.org/)
[![Alist](https://img.shields.io/badge/Alist-S3-FF6F00?logo=openai&logoColor=white)](#)

---

## 📌 项目简介

**AlistFolderGallery** 解决了一个常见的痛点：

> 你的照片存在 S3 兼容网盘（阿里云 OSS、腾讯云 COS、MinIO、AWS S3 等）里，通过 **Alist** 统一挂载管理。你想在本地或服务器上跑一个**轻量、漂亮、无需数据库**的图片画廊，来浏览这些照片。

本项目的工作流极其简洁：

```
┌──────────────┐    ① 下载     ┌──────────────┐    ② 读取     ┌──────────────────────┐
│  S3 网盘     │ ────────────▶ │  本地文件夹   │ ────────────▶ │  C++ 后端 (httplib)  │
│ (via Alist)  │   Alist API  │  ./gallery/  │  文件系统遍历  │  + Vue.js 前端       │
└──────────────┘               └──────────────┘               └──────────────────────┘
                                                                       │
                                                                       ▼
                                                              🖼️ 浏览器画廊页面
```

**核心思路**：用 C++ 程序调用 Alist 的 API，把 S3 网盘里的图片批量下载到本地文件夹；然后同一个 C++ 程序用 `cpp-httplib` 起一个 HTTP 服务，挂载编译好的 Vue 前端静态文件，同时提供图片列表/缩略图的 REST API。

**一个二进制文件 + 一个 dist 文件夹 = 完整的图片画廊服务。**

---

## ✨ 核心特性

| 特性 | 说明 |
| :--- | :--- |
| 🔄 **Alist 自动同步** | 通过 Alist V3 API（`/api/fs/list`、`/api/fs/get`）自动列举并下载 S3 网盘中的图片 |
| 📁 **本地文件夹缓存** | 下载后的照片统一存入 `./gallery/` 目录，支持增量更新（只下载新增/修改过的文件） |
| 🚀 **单文件后端** | 基于 `cpp-httplib`（header-only），零依赖部署，编译出一个可执行文件即可运行 |
| 🎨 **Vue 3 前端** | 编译后的静态文件直接由 C++ 后端托管，SPA 路由无缝支持 |
| 🖼️ **画廊视图** | 瀑布流 / 网格视图切换，支持灯箱预览、EXIF 信息展示 |
| 🔐 **可选访问控制** | 支持 Token 鉴权，防止未授权访问私有照片 |
| 📦 **S3 原生兼容** | 也可跳过 Alist，直接使用 AWS SDK for C++ 从 S3 下载 |
| 🪶 **极低资源占用** | 纯 C++ 服务，空闲内存占用 < 20MB，适合树莓派/NAS 等小型设备 |

---

## 🏗️ 系统架构

```
┌─────────────────────────────────────────────────────────────────┐
│                     AlistFolderGallery                         │
│                                                                 │
│  ┌─────────────────┐         ┌──────────────────────────────┐   │
│  │  AlistDownloader │         │   GalleryBackend (httplib)   │   │
│  │   (C++ Module)   │         │       (C++ Module)           │   │
│  │                  │         │                              │   │
│  │ • Alist Login    │         │ • GET /api/photos  → JSON   │   │
│  │   (/api/auth/    │         │ • GET /api/thumb/:id → IMG  │   │
│  │    login)        │         │ • GET /api/scan   → 触发扫描  │   │
│  │ • List Files     │         │ • Static files (Vue dist)    │   │
│  │   (/api/fs/list) │         │ • History fallback → index  │   │
│  │ • Download Files │         │                              │   │
│  │   (/api/fs/get)  │         │                              │   │
│  │ • Incremental    │         │                              │   │
│  │   Update Check   │         │                              │   │
│  └────────┬─────────┘         └──────────────┬───────────────┘   │
│           │                                  │                   │
│           ▼                                  ▼                   │
│  ┌─────────────────┐         ┌──────────────────────────────┐   │
│  │  ./gallery/     │         │  ./frontend/dist/            │   │
│  │  (本地图片缓存)  │         │  (Vue 3 编译产物)            │   │
│  │  photo_01.jpg   │         │  index.html + assets/         │   │
│  │  photo_02.png   │         │                              │   │
│  │  ...            │         │                              │   │
│  └─────────────────┘         └──────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────┘
```

---

## 🛠️ 技术栈

| 模块 | 技术选型 |
| :--- | :--- |
| 后端语言 | C++17 |
| HTTP 服务器 | [cpp-httplib](https://github.com/yhirose/cpp-httplib) (header-only) |
| JSON 处理 | [nlohmann/json](https://github.com/nlohmann/json) |
| 网络请求 (Alist API) | cpp-httplib Client 模式 / libcurl |
| S3 下载 (可选) | AWS SDK for C++ (`aws-sdk-cpp`) |
| 前端框架 | Vue 3 + Vite + Element Plus |
| 图片处理 | stb_image / OpenCV (缩略图生成) |
| 构建系统 | CMake ≥ 3.16 |
| 浏览器支持 | 现代浏览器 (Chrome/Edge/Firefox/Safari) |

---

## 📂 项目目录结构

```
AlistFolderGallery/
├── src/
│   ├── main.cpp                # 程序入口：启动下载器 + HTTP 服务
│   ├── alist_client.hpp       # Alist V3 API 封装（登录/列举/下载）
│   ├── alist_client.cpp
│   ├── s3_downloader.hpp      # 可选：AWS S3 SDK 直连下载
│   ├── s3_downloader.cpp
│   ├── gallery_backend.hpp    # httplib 路由与 API 处理器
│   ├── gallery_backend.cpp
│   ├── file_scanner.hpp       # 本地文件夹扫描与元数据提取
│   ├── file_scanner.cpp
│   ├── thumbnailer.hpp        # 缩略图生成（stb_image）
│   └── thumbnailer.cpp
├── frontend/                   # Vue 3 前端源码
│   ├── src/
│   │   ├── App.vue
│   │   ├── views/
│   │   │   ├── GalleryView.vue    # 瀑布流画廊
│   │   │   └── PhotoDetail.vue    # 灯箱详情
│   │   ├── router/index.js
│   │   └── main.js
│   ├── package.json
│   └── vite.config.js
├── extern/                     # 第三方依赖（git submodule）
│   ├── cpp-httplib/
│   └── json/
├── gallery/                    # 运行时：下载的图片存放目录
│   └── .gitkeep
├── config.json                 # 运行配置文件（Alist 地址/Token/路径等）
├── CMakeLists.txt
├── LICENSE
└── README.md
```

---

## 🚀 快速开始

### 1️⃣ 环境准备

| 依赖 | 版本要求 | 说明 |
| :--- | :--- | :--- |
| C++ 编译器 | GCC ≥ 9 / Clang ≥ 10 / MSVC ≥ 2019 | 需支持 C++17 |
| CMake | ≥ 3.16 | 构建系统 |
| Node.js | ≥ 18 | 编译 Vue 前端 |
| Alist 服务 | ≥ 3.x | 已挂载 S3 存储的 Alist 实例 |
| OpenSSL | ≥ 1.1.1 | HTTPS 支持（可选） |

### 2️⃣ 克隆与编译

```bash
# 克隆仓库（含 submodule）
git clone --recursive https://github.com/yourusername/AlistFolderGallery.git
cd AlistFolderGallery

# 编译前端
cd frontend
npm install
npm run build          # 产物输出到 frontend/dist/
cd ..

# 编译后端
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j4

# 回到项目根目录
cd ..
```

编译完成后，你会得到：
- `build/alist-gallery` — C++ 可执行文件
- `frontend/dist/` — Vue 前端静态文件

### 3️⃣ 配置文件

编辑根目录下的 `config.json`：

```json
{
  "alist": {
    "base_url": "http://127.0.0.1:5244",
    "username": "admin",
    "password": "your_alist_password",
    "remote_path": "/S3-Mount/Photos",
    "token": ""
  },
  "s3": {
    "enabled": false,
    "bucket": "",
    "access_key": "",
    "secret_key": "",
    "endpoint": "",
    "region": "us-east-1"
  },
  "gallery": {
    "local_dir": "./gallery",
    "frontend_dist": "./frontend/dist",
    "listen_host": "0.0.0.0",
    "listen_port": 8080,
    "thumbnail_size": 400,
    "supported_extensions": [".jpg", ".jpeg", ".png", ".webp", ".gif", ".bmp", ".avif"],
    "auth_token": "",
    "incremental": true
  }
}
```

### 4️⃣ 运行

```bash
# 首次运行：下载图片 + 启动服务
./build/alist-gallery --config config.json --sync

# 仅启动服务（已下载过图片）
./build/alist-gallery --config config.json

# 后台运行
nohup ./build/alist-gallery --config config.json > gallery.log 2>&1 &
```

打开浏览器访问 `http://localhost:8080`，即可看到你的照片画廊！

---

## 📡 API 接口文档

后端基于 `cpp-httplib` 提供以下 REST API：

### `GET /api/photos`
返回本地图片列表的 JSON 数据。

**响应示例：**
```json
{
  "total": 128,
  "photos": [
    {
      "id": "a1b2c3d4",
      "filename": "IMG_20250725_143022.jpg",
      "path": "/gallery/IMG_20250725_143022.jpg",
      "thumbnail": "/api/thumb/a1b2c3d4",
      "url": "/api/file/a1b2c3d4",
      "size": 2048576,
      "modified": "2025-07-25T14:30:22Z",
      "exif": {
        "camera": "Canon EOS R5",
        "date": "2025-07-25",
        "iso": 400,
        "focal_length": "35mm"
      }
    }
  ]
}
```

### `GET /api/thumb/:id`
返回指定图片的缩略图（JPEG，由 `thumbnailer` 模块实时生成并缓存）。

### `GET /api/file/:id`
返回原图文件（支持 `Range` 断点续传）。

### `POST /api/sync`
触发一次 Alist → 本地文件夹的同步（增量下载新文件）。

**请求体：**
```json
{ "force": false }
```

### `GET /api/status`
返回服务状态信息。

**响应示例：**
```json
{
  "status": "running",
  "uptime": "2h 35m",
  "total_photos": 128,
  "disk_usage": "1.2 GB",
  "last_sync": "2025-07-25T14:30:00Z",
  "version": "1.0.0"
}
```

---

## 🔧 C++ 核心代码说明

### Alist 客户端（API 调用）

```cpp
// alist_client.hpp
#pragma once
#include <string>
#include <vector>
#include "httplib.h"
#include "json.hpp"

struct AlistFile {
    std::string name;
    std::string path;
    bool is_dir;
    uint64_t size;
    std::string modified;
};

class AlistClient {
public:
    AlistClient(const std::string& base_url,
                const std::string& username,
                const std::string& password);

    // 登录获取 Token
    bool login();

    // 列举远程目录
    std::vector<AlistFile> list_files(const std::string& path);

    // 下载单个文件到本地
    bool download_file(const std::string& remote_path,
                       const std::string& local_path);

    // 增量同步：只下载新增/修改的文件
    int sync_directory(const std::string& remote_path,
                      const std::string& local_dir);

private:
    std::string base_url_;
    std::string token_;
    httplib::Client client_;
};
```

### Gallery 后端（httplib 路由）

```cpp
// gallery_backend.cpp (核心片段)
#include "httplib.h"
#include "nlohmann/json.hpp"
#include "file_scanner.hpp"

using namespace httplib;
using json = nlohmann::json;

void setup_routes(Server& svr, const Config& cfg) {
    FileScanner scanner(cfg.local_dir, cfg.supported_extensions);

    // API: 获取照片列表
    svr.Get("/api/photos", [&](const Request& req, Response& res) {
        auto photos = scanner.scan();
        json j;
        j["total"] = photos.size();
        j["photos"] = photos;  // 自动序列化
        res.set_content(j.dump(2), "application/json");
    });

    // API: 缩略图
    svr.Get(R"(/api/thumb/(\w+))", [&](const Request& req, Response& res) {
        std::string id = req.matches[1];
        auto img = generate_thumbnail(id, cfg.thumbnail_size);
        res.set_content(img.data, "image/jpeg");
    });

    // API: 触发同步
    svr.Post("/api/sync", [&](const Request& req, Response& res) {
        // 调用 AlistClient::sync_directory()
        json r = {{"status", "ok"}, {"synced", count}};
        res.set_content(r.dump(), "application/json");
    });

    // 挂载 Vue 前端静态文件
    svr.set_mount_point("/", cfg.frontend_dist);

    // SPA History 模式 Fallback：所有未匹配路由返回 index.html
    svr.set_file_request_handler([](const Request& req, Response& res) {
        // 如果请求的不是已存在的静态文件，返回 index.html
        if (res.status == 404) {
            res.set_content(read_file(cfg.frontend_dist + "/index.html"),
                            "text/html");
            res.status = 200;
        }
    });
}
```

### Vue 前端调用后端 API

```javascript
// frontend/src/views/GalleryView.vue (核心片段)
export default {
  data() {
    return {
      photos: [],
      loading: true
    }
  },
  async mounted() {
    try {
      const res = await fetch('/api/photos')
      const data = await res.json()
      this.photos = data.photos
    } finally {
      this.loading = false
    }
  }
}
```

---

## ⚙️ 高级配置

### 使用 AWS S3 SDK 直连（跳过 Alist）

如果你不想经过 Alist，可以直接用 AWS SDK for C++ 从 S3 下载：

```cpp
#include <aws/s3/S3Client.h>
#include <aws/core/Aws.h>

Aws::S3::S3Client s3_client(config);
Aws::S3::Model::GetObjectRequest req;
req.SetBucket("my-photo-bucket");
req.SetKey("2025/photo.jpg");
req.SetResponseStreamFactory([]() {
    return Aws::New<Aws::FStream>("alloc",
        "gallery/photo.jpg",
        std::ios_base::out | std::ios_base::binary);
});
auto outcome = s3_client.GetObject(req);
```

在 `config.json` 中将 `"s3.enabled"` 设为 `true` 即可切换下载源。

### HTTPS 支持

`cpp-httplib` 支持 SSL（需编译时启用 OpenSSL）：

```cpp
// 使用 HTTPS
httplib::SSLServer svr(cert_file, private_key_file);
svr.listen("0.0.0.0", 8443);
```

### Docker 部署（可选）

```dockerfile
FROM alpine:3.20
RUN apk add --no-cache ca-certificates
COPY build/alist-gallery /usr/local/bin/
COPY config.json /etc/alist-gallery/config.json
COPY frontend/dist/ /var/www/gallery/
VOLUME ["/var/lib/gallery"]
EXPOSE 8080
CMD ["alist-gallery", "--config", "/etc/alist-gallery/config.json"]
```

---

## 🔒 安全建议

1. **Alist Token 保护**：Token 仅存储在本地 `config.json`，请勿提交到公开仓库。建议加入 `.gitignore`。
2. **访问控制**：在生产环境中，建议通过 Nginx 反向代理增加 Basic Auth 或 JWT 鉴权层。
3. **HTTPS**：公网部署务必启用 HTTPS（可用 Let's Encrypt 免费证书）。
4. **路径穿越防御**：`/api/file/:id` 接口需校验文件 ID 对应的真实路径是否在 `gallery/` 目录内，防止 `../` 越权读取。

---

## 🛣️ 路线图 (Roadmap)

- [x] Alist V3 API 集成（列举 + 下载）
- [x] 本地文件夹增量同步
- [x] cpp-httplib 后端 + Vue 3 前端托管
- [x] 缩略图自动生成
- [ ] AWS S3 SDK 直连模式
- [ ] 人脸识别自动分类（基于 OpenCV dnn）
- [ ] 按日期/地点/标签自动分组
- [ ] Docker 一键部署镜像
- [ ] 视频文件预览支持
- [ ] 多用户隔离（家庭相册场景）

---

## 🤝 贡献指南

欢迎任何形式的贡献！

1. Fork 本仓库
2. 创建你的特性分支 (`git checkout -b feature/AmazingFeature`)
3. 提交你的修改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 开启一个 Pull Request

请确保：
- C++ 代码遵循 `.clang-format` 格式
- Vue 代码通过 `npm run lint` 检查
- 新功能附带对应的测试或截图

---

## 📄 开源协议

本项目基于 **MIT License** 开源。详见 [LICENSE](LICENSE) 文件。

---

## 🙏 致谢

感谢以下开源项目为本项目提供的强大支撑：

- [cpp-httplib](https://github.com/yhirose/cpp-httplib) — 单头文件 HTTP 服务器/客户端库
- [nlohmann/json](https://github.com/nlohmann/json) — C++ JSON 解析
- [Vue.js](https://vuejs.org/) — 渐进式前端框架
- [Element Plus](https://element-plus.org/) — Vue 3 UI 组件库
- [Alist](https://github.com/AlistGo/alist) — 支持多存储的文件列表程序
- [AWS SDK for C++](https://github.com/aws/aws-sdk-cpp) — 亚马逊 S3 C++ SDK
- [stb_image](https://github.com/nothings/stb) — 轻量级图像解码

---

## 📧 联系方式

- 项目 Issues：[GitHub Issues](https://github.com/yourusername/AlistFolderGallery/issues)
- 讨论区：[GitHub Discussions](https://github.com/yourusername/AlistFolderGallery/discussions)

---

<p align="center">
  用 ❤️ 和 C++ 制作 · 让每一张照片都有属于它的画廊
</p>
