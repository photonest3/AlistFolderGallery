下面是 AlistFolderGallery 的英文版 README.md，延续你之前中文 README 的 12 章结构，术语对齐国际开源社区（S3 / Alist / cpp-httplib / Vue SPA / SchemeBackend），可直接存为 README.md 或 README.en.md 👇

# AlistFolderGallery

A self-hosted **photo / file gallery** that pulls files from an **S3-backed cloud drive through [AList](https://github.com/alist-org/alist)**, syncs them to a local folder, and serves them via a **C++ backend (cpp-httplib + custom SchemeBackend)** with a **pre-built Vue 3 SPA** — all in one lightweight, dependency-light open-source stack.

> 💡 *From cloud S3 → AList → local folder → C++ HTTP server → Vue gallery, fully offline-capable after sync.*

---

## 📌 Introduction

Managing private photos stored in S3 (or any AList-supported storage) usually means dealing with heavy web consoles or fragile mount tools. **AlistFolderGallery** simplifies this into a clean local workflow:

1. **Sync**: An AListDownloader pulls files from your S3 mount (via AList's `/api/fs/get` + direct link) into a local `gallery/` folder — incremental by mtime/size.
2. **Serve**: A C++ backend built on **cpp-httplib** exposes a `SchemeBackend` that streams images, generates thumbnails, and provides a small JSON API.
3. **Render**: A compiled **Vue 3 + Vite** SPA is mounted as static files, talking to the C++ API for a smooth gallery UX.

No Node server, no Python, no Nginx required — just one C++ binary + static frontend.

---

## ✨ Features

- ☁️ **S3 via AList**: Mount S3 / MinIO / any AList storage without writing S3 SDK code.
- 🔄 **Incremental Sync**: Only downloads new/changed files; skips unchanged ones.
- 🖼️ **C++ Image Backend**: `SchemeBackend` serves originals + on-the-fly thumbnails with proper MIME.
- 🌐 **cpp-httplib Server**: Single-header, zero-heavy-deps HTTP server for API + static files.
- ⚡ **Prebuilt Vue SPA**: `npm run build` once, serve `dist/` directly from C++.
- 📱 **Responsive Gallery**: Masonry grid, lightbox, folder navigation.
- 🔒 **Local-First**: After sync, works fully offline; no data leaves your machine.
- 🐳 **Optional Docker**: One-container build for quick deployment.

---

## 🏗️ Architecture

text
┌──────────────┐   AList API    ┌────────────┐   sync    ┌─────────────────┐
│ S3 / MinIO   │ ─────────────▶ │   AList    │ ───────▶ │  local gallery/ │
│ (any storage)│                │ :5244      │           └─────────────────┘
└──────────────┘                └────────────┘                  │
                                                              │ read
                                                              ▼
                        ┌─────────────────────────────────────────────┐
                        │  C++ Backend (cpp-httplib + SchemeBackend)   │
                        │  - /api/files  /api/thumb/:id  /api/meta    │
                        │  - mount Vue dist/ as static SPA             │
                        └─────────────────────────────────────────────┘
                                    │ HTTP │
                                    ▼
                            ┌──────────────┐
                            │ Vue 3 SPA    │
                            │ (built dist) │
                            └──────────────┘


---

## 🛠️ Tech Stack

| Layer | Technology |
| :--- | :--- |
| Sync | AList v3 REST API, curl / C++ HTTP client |
| Backend | C++17, [cpp-httplib](https://github.com/yhirose/cpp-httplib), nlohmann/json |
| Image | stb_image / OpenCV (optional), in-memory thumbnail cache |
| Frontend | Vue 3, Vite, Element Plus / Naive UI |
| Storage | S3 via AList, local filesystem |
| Build | CMake + npm |

---

## 📂 Project Structure

text
AlistFolderGallery/
├── sync/                      # AList → local downloader
│   ├── alist_client.hpp
│   ├── downloader.cpp
│   └── config.json
├── backend/                   # C++ cpp-httplib server
│   ├── main.cpp
│   ├── scheme_backend.hpp     # SchemeBackend: image/thumb routing
│   └── CMakeLists.txt
├── frontend/                  # Vue 3 SPA
│   ├── src/
│   ├── vite.config.ts
│   └── dist/                  # built static files (served by C++)
├── gallery/                   # synced images land here
├── CMakeLists.txt
├── LICENSE
└── README.md


---

## 🚀 Quick Start

### 1. Prerequisites
- AList running with S3 mounted (`http://localhost:5244`, admin token)
- C++17 compiler, CMake, OpenSSL (for HTTPS)
- Node 18+ for building the Vue frontend

### 2. Configure sync
`sync/config.json`:
json
{
  "alist_url": "http://localhost:5244",
  "alist_token": "YOUR_ALIST_ADMIN_TOKEN",
  "remote_dir": "/S3/Photos",
  "local_dir": "../gallery",
  "incremental": true
}


### 3. Sync from AList → local
bash
cd sync && g++ downloader.cpp -o sync && ./sync
or use the bundled script

python3 sync_all.py


### 4. Build & run C++ backend (+ serve Vue)
bash
cd backend
cmake -S . -B build && cmake --build build
./build/alist_gallery --static ../frontend/dist --port 8080

Open `http://localhost:8080` 🎉

### 5. (Optional) Build Vue frontend
bash
cd frontend
npm install && npm run build   # outputs to dist/


---

## 🔌 API Reference

| Method | Endpoint | Description |
| :--- | :--- | :--- |
| GET | `/api/files?dir=` | List synced images (JSON) |
| GET | `/api/thumb/:id?w=320` | Generated thumbnail (cached) |
| GET | `/api/image/:name` | Original file stream |
| GET | `/api/meta/:id` | EXIF / size / mtime |
| GET | `/api/reload` | Re-scan `gallery/` folder |

Example:
json
GET /api/files → {
  "count": 42,
  "items": [{ "id": "a1", "name": "beach.jpg", "thumb": "/api/thumb/a1" }]
}


---

## 🧩 C++ Core Snippets

### SchemeBackend + cpp-httplib static + API
cpp
include <httplib.h>

include "scheme_backend.hpp"

int main() {
  httplib::Server svr;

  // 1. API routes (priority over static)
  svr.Get("/api/files", const httplib::Request&, httplib::Response& res {
    res.set_content(R"({"count":0,"items":[]})", "application/json");
  });

  // 2. SchemeBackend: image + thumb streaming
  SchemeBackend backend("../gallery");
  svr.Get("/api/image/(.*)", const httplib::Request& req, httplib::Response& res {
    backend.serveOriginal(req.matches[1], res);
  });

  // 3. Vue SPA (history-mode fallback)
  svr.set_mount_point("/", "../frontend/dist");
  svr.Get("/(.*)", const httplib::Request& req, httplib::Response& res {
    if (!httplib::detail::read_file("../frontend/dist/index.html", res.body))
      res.status = 404;
    res.set_header("Content-Type", "text/html");
  });

  svr.listen("0.0.0.0", 8080);
}


---

## 🔐 Security Notes

1. **AList Token**: Never commit `alist_token` to git — use env vars or a local untracked config.
2. **Path Traversal**: `SchemeBackend` must sanitize `../` in image paths to avoid leaking files.
3. **Local-Only**: Default binds to `127.0.0.1`; expose publicly only behind a reverse proxy with auth.
4. **S3 Credentials**: Handled by AList — your C++ backend never touches S3 keys.

---

## 🛣️ Roadmap

- [x] AList incremental sync
- [x] cpp-httplib + Vue SPA hosting
- [ ] EXIF-based smart albums
- [ ] Watch-mode auto-resync (inotify)
- [ ] Docker Compose (AList + C++ + Vue)
- [ ] Optional S3 SDK direct mode (skip AList)

---

## 🤝 Contributing

PRs welcome! Please run `clang-format` on C++ and `eslint` on Vue before submitting.

## 📄 License

MIT License — free for personal and commercial use.


🌍 英文润色要点

• SchemeBackend 保留原名（你项目里的自定义概念），加一句 "image/thumb routing" 让老外一眼懂；

• AList API 用 /api/fs/get + direct link 的国际通用说法，避免中文"网盘"歧义；

- cpp-httplib SPA fallback 写成 "history-mode fallback"，契合 Vue Router 习惯；
• 命令保持 Bash 风格，符合 GitHub 国际读者预期。

需要我接着帮你生成配套的 CMakeLists.txt（把 cpp-httplib 作为 single-header 引入）+ Vue vite.config.ts 的 base:'./' 配置，让这个英文 README 能真正跑起来吗？