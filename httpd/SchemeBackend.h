///////////////////////////////////////////////////////////////////////////////
// 文件名: SchemeBackend.h
// 模块: httpd
// 功能描述: IBackendApi 的真实实现（替代原 cefclient scheme 处理）
//           1) 直接读取 data1/data2 下的 .krf 加密图片并 Blowfish 解密
//           2) 通过文件系统枚举图库/图片（不依赖 scheme DLL 与 DB 初始化）
//           3) 实验开关持久化到 flags.json
// 作者: PhotoNest Team
// 创建日期: 2026-07-16
// 修改记录:
//   2026-07-16  PhotoNest Team  初始创建（替代 mygetfunc 服务端渲染）
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "BackendApi.h"
#include <string>
#include <vector>

// Blowfish 解密（来自 photol/photol/Blowfish.h，避免链接整个 photol DLL）
class CBlowfish;

/// @brief 基于本地文件系统 + .krf 解密的 IBackendApi 实现
/// @details 这是 Vue SPA 的后端数据来源，完全替代原 CEF scheme 的
///          mygetfunc/html 服务端渲染。图片以 .krf（8 字节头 + 可选
///          Blowfish 密文）存储在 appData/data1（公开）或 data2（私有）。
class SchemeBackend : public IBackendApi {
public:
    /// @brief 构造
    /// @param[in] appDataDir 应用数据目录（里面应有 data1/data2 子目录）
    /// @param[in] encKey     Blowfish 密钥（公开库默认为 "123456"）
    /// @param[in] isPrivate  true=读取 data2（私有库），false=读取 data1
    SchemeBackend(const std::wstring& appDataDir,
                  const std::string& encKey,
                  bool isPrivate);
    ~SchemeBackend() override;

    StatusInfo GetStatus() override;
    std::string ListGalleries() override;
    std::string GetGallery(const std::string& id) override;
    std::string ListImages(const std::string& gallery, int page, int size) override;
    std::string GetImage(const std::string& id) override;
    bool GetImageBytes(const std::string& id,
                       const std::string& kind,
                       std::vector<uint8_t>& out,
                       std::string& mime) override;
    std::string Search(const std::string& q, int page, int size) override;
    std::string Upload(const std::string& gallery,
                       const std::string& filename,
                       const std::vector<uint8_t>& data) override;
    std::string GetFlags() override;
    std::string SetFlags(const std::string& json) override;

private:
    // 把图片 id（可能含斜杠与 URL 编码）解析为 .krf 完整路径
    std::wstring ResolveKrf(const std::string& id) const;
    // 列出 dataDir 下所有 .krf 相对路径（不含扩展名），可限定子目录
    std::vector<std::wstring> EnumKrf(const std::wstring& root) const;
    // 从已解密字节探测 JPEG/PNG 尺寸
    static void ProbeDims(const std::vector<uint8_t>& buf, int& w, int& h);
    // JSON 字符串转义
    static std::string J(const std::string& s);
    // URL 解码（%2F -> /，%20 -> 空格 等）
    static std::string UrlDecode(const std::string& s);
    // 由路径推断 MIME（去掉 .krf 后缀）
    static std::string MimeOf(const std::wstring& krfPath);

    std::wstring dataDir_;       ///< data1 或 data2 绝对路径
    std::wstring flagsPath_;     ///< flags.json 路径
    CBlowfish* bf_ = nullptr;    ///< Blowfish 上下文（type!=0 时解密）
};
