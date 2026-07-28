# PhotoNest WebUI (Vue 3 + Vite)

PhotoNest 的前端 SPA，由 C++ 内置 HTTP 服务（`httpd/`，端口 **8080**）提供，
并在 **Microsoft Edge WebView2** 控件中渲染。替换原本由 C++ `mygetfunc` 服务端生成 HTML 的方案。

## 目录结构
```
webui/
├── index.html
├── vite.config.js      # 开发服务器代理 /api、/img → :8080
├── src/
│   ├── main.js
│   ├── App.vue
│   ├── theme.js         # 浅色/深色/跟随系统 主题切换
│   ├── router/
│   ├── api/client.js    # 调用 http://localhost:8080/api
│   ├── components/       # AppHeader / ImageCard / FlagToggle
│   └── views/           # Index / Gallery / Viewer / Flags(chrome://flags 风格)
└── public/
```

## 开发
```bash
npm install
npm run dev        # http://localhost:5173，API 通过代理转发到 :8080
```

## 生产构建
```bash
npm run build      # 产物输出到 dist/
```
将 `dist/` 交给 C++ `httpd` 模块在 :8080 提供静态文件；SPA 与 API 同域，
因此 `npm run dev` 与生产环境使用相同的相对路径（`/api`、`/img`）。

## 与后端的约定
- 所有数据接口前缀 `/api`（见 `docs/REST_API规范.md`）。
- 图片字节流：`/api/images/:id/thumb` 与 `/api/images/:id/full`（由 C++ 端解密 `.krf` 后返回）。
- 实验功能开关页 `/flags` 类似 `chrome://flags`：状态存于 localStorage 并最佳努力同步到 `/api/flags`。
