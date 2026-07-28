///////////////////////////////////////////////////////////////////////////////
// 文件名: MainWindow.cpp
// 模块: webview2_host
// 功能描述: 基于 Microsoft Edge WebView2 的桌面外壳（替代原 cefclient）
//           1) 启动 httpd 本地服务（http://127.0.0.1:8080），托管 Vue SPA
//           2) 创建 Win32 窗口并嵌入 WebView2 控件
//           3) 导航到 http://localhost:8080
// 作者: PhotoNest Team
// 创建日期: 2026-07-16
// 修改记录:
//   2026-07-16  PhotoNest Team  初始创建（替代 cefclient 入口）
//
// 依赖: NuGet 包 Microsoft.Web.WebView2（WebView2.h / WebView2Loader.dll）
//       目标机需安装 WebView2 Runtime（Win11 自带，Win10 需安装）。
///////////////////////////////////////////////////////////////////////////////

#include <windows.h>
#include <wrl.h>
#include <shlobj.h>
#include <string>
#include <memory>

#include "WebView2.h"

// httpd 模块
#include "HttpServer.h"
#include "SchemeBackend.h"

using namespace Microsoft::WRL;

static const wchar_t* kClassName = L"PhotoNestWebView2";
static const wchar_t* kHomeUrl = L"http://localhost:8080/";

// ---- 全局状态 ----
static HttpServer* g_server = nullptr;
static IBackendApi* g_backend = nullptr;
static HWND g_hwnd = nullptr;
static ComPtr<ICoreWebView2Controller> g_controller;
static ComPtr<ICoreWebView2> g_webview;

// ---- WebView2 初始化 ----
static void ResizeWebView() {
    if (g_controller && g_hwnd) {
        RECT rc;
        GetClientRect(g_hwnd, &rc);
        g_controller->put_Bounds(rc);
    }
}

static HRESULT OnControllerCreated(HRESULT hr, ICoreWebView2Controller* controller) {
    if (FAILED(hr)) return hr;
    g_controller = controller;
    hr = g_controller->get_CoreWebView2(&g_webview);
    if (FAILED(hr)) return hr;

    ComPtr<ICoreWebView2Settings> settings;
    hr = g_webview->get_Settings(&settings);
    if (FAILED(hr)) return hr;
    settings->put_IsStatusBarEnabled(FALSE);
    settings->put_AreDefaultContextMenusEnabled(TRUE);

    hr = g_webview->Navigate(kHomeUrl);
    if (FAILED(hr)) return hr;
    ResizeWebView();
    return S_OK;
}

static HRESULT OnEnvironmentCreated(HRESULT hr, ICoreWebView2Environment* env) {
    if (FAILED(hr)) return hr;
    return env->CreateCoreWebView2Controller(g_hwnd, Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
        [](HRESULT hr, ICoreWebView2Controller* controller) -> HRESULT {
            return OnControllerCreated(hr, controller);
        }).Get());
}

// ---- 窗口过程 ----
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_SIZE:
        ResizeWebView();
        return DefWindowProc(hwnd, msg, wParam, lParam);
    case WM_DESTROY:
        if (g_server) { g_server->Stop(); delete g_server; g_server = nullptr; }
        if (g_backend) { delete g_backend; g_backend = nullptr; }
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
}

// 取当前 exe 所在目录
static std::wstring ModuleDir() {
    wchar_t buf[MAX_PATH] = { 0 };
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring s(buf);
    auto pos = s.find_last_of(L"\\/");
    return pos == std::wstring::npos ? L"" : s.substr(0, pos);
}

// ---- 入口 ----
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow) {
    // 1) 应用数据目录（与 IsoHandler::get_appdata_path() 保持一致）
    wchar_t adir[MAX_PATH] = { 0 };
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, adir);
    std::wstring appData = std::wstring(adir) + L"\\PhotoNest";
    CreateDirectoryW(appData.c_str(), nullptr);

    // 2) 启动本地 HTTP 后端（:8080），托管 Vue SPA 并提供 /api
    //    公开库默认密钥 "123456"（与 scheme_test.cc 一致）。
    std::wstring wwwRoot = ModuleDir() + L"\\webui\\dist";
    g_backend = new SchemeBackend(appData, "123456", /*isPrivate=*/false);
    g_server = new HttpServer(g_backend);
    if (!g_server->Start("127.0.0.1", 8080, wwwRoot)) {
        MessageBoxW(nullptr, L"无法在 8080 端口启动本地服务（端口被占用？）", L"PhotoNest", MB_ICONERROR);
    }

    // 3) 注册窗口类并创建主窗口
    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = kClassName;
    RegisterClass(&wc);

    g_hwnd = CreateWindowEx(0, kClassName, L"PhotoNest",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1280, 800,
        nullptr, nullptr, hInstance, nullptr);
    ShowWindow(g_hwnd, nCmdShow);

    // 4) 初始化 WebView2 环境（UserDataFolder 用本地 AppData）
    std::wstring userData = appData + L"\\WebView2";
    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr, userData.c_str(), nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            &OnEnvironmentCreated).Get());
    if (FAILED(hr)) {
        MessageBoxW(nullptr, L"WebView2 初始化失败，请确认已安装 WebView2 Runtime。", L"PhotoNest", MB_ICONERROR);
        return 1;
    }

    // 5) 消息循环
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
