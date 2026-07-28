///////////////////////////////////////////////////////////////////////////////
// 文件名: BackendApi.h
// 模块: httpd
// 功能描述: 后端数据访问抽象接口
//           定义 HTTP 服务层需要的所有数据操作（图库、图片、搜索、上传、
//           实验开关）。由 scheme 模块适配实现，使 httpd 不依赖具体业务。
// 作者: PhotoNest Team
// 创建日期: 2026-07-16
// 修改记录:
//   2026-07-16  PhotoNest Team  初始创建
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include <cstdint>
#include <string>
#include <vector>

/// @brief 图片元信息
struct ImageMeta {
    std::string id;        ///< 图片唯一 ID（用于 /api/images/:id）
    std::string name;      ///< 文件名
    int width = 0;         ///< 宽度（像素）
    int height = 0;        ///< 高度（像素）
    int64_t size = 0;      ///< 字节大小
    std::string taken;     ///< 拍摄时间（ISO8601）
    std::vector<std::string> tags; ///< 标签列表
};

/// @brief 库统计信息
struct StatusInfo {
    int galleries = 0;       ///< 图库数量
    int64_t images = 0;      ///< 图片总数
    std::string storage;     ///< 存储占用（人类可读）
    std::string version;     ///< 软件版本
};

/// @brief 后端数据访问接口
/// @details HTTP 服务层通过此接口获取/写入数据，不直接接触 DB 与文件。
///          所有返回 JSON 的接口返回 std::string（由实现方构建 JSON）。
/// @note 实现类需保证线程安全（httpd 以多线程处理请求）。
class IBackendApi {
public:
    virtual ~IBackendApi() = default;

    /// @brief 获取库统计
    virtual StatusInfo GetStatus() = 0;

    /// @brief 列出图库（返回 JSON 数组）
    virtual std::string ListGalleries() = 0;

    /// @brief 获取单个图库信息（返回 JSON）
    virtual std::string GetGallery(const std::string& id) = 0;

    /// @brief 分页列出某图库图片（返回 JSON）
    virtual std::string ListImages(const std::string& gallery,
                                   int page, int size) = 0;

    /// @brief 获取图片元信息（返回 JSON）
    virtual std::string GetImage(const std::string& id) = 0;

    /// @brief 获取图片字节（解密 .krf 后返回）
    /// @param[in] id 图片 ID
    /// @param[in] kind "thumb" 缩略图 / "full" 原图
    /// @param[out] out 解密后的字节
    /// @param[out] mime 内容类型（如 image/jpeg）
    /// @return true 成功；false 未找到或解密失败
    virtual bool GetImageBytes(const std::string& id,
                               const std::string& kind,
                               std::vector<uint8_t>& out,
                               std::string& mime) = 0;

    /// @brief 搜索图片（返回 JSON）
    virtual std::string Search(const std::string& q, int page, int size) = 0;

    /// @brief 上传图片（返回 JSON）
    virtual std::string Upload(const std::string& gallery,
                               const std::string& filename,
                               const std::vector<uint8_t>& data) = 0;

    /// @brief 读取实验功能开关（返回 JSON）
    virtual std::string GetFlags() = 0;

    /// @brief 写入实验功能开关（返回 JSON，回显保存后的值）
    virtual std::string SetFlags(const std::string& json) = 0;
};
