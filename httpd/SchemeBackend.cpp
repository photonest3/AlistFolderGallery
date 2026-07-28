///////////////////////////////////////////////////////////////////////////////
// 文件名: SchemeBackend.cpp
// 模块: httpd
// 功能描述: IBackendApi 实现（.krf 解密 + 文件系统枚举 + 实验开关）
// 作者: PhotoNest Team
// 创建日期: 2026-07-16
// 修改记录:
//   2026-07-16  PhotoNest Team  初始创建
///////////////////////////////////////////////////////////////////////////////

#include "SchemeBackend.h"

#include <windows.h>
#include <stringapiset.h>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cwctype>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "Blowfish.h"

namespace {

// ---- 小工具 ----
std::wstring ToWide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}

std::string ToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

// 8 字节 .krf 文件头（与 scheme_test.cc 中的 DE_HEADER 一致）
#pragma pack(push, 1)
struct DeHeader {
    unsigned char ot1;
    unsigned char crc;
    unsigned char offset;   // 头后填充字节数
    unsigned char type;     // 0=不加密，非0=Blowfish 加密
    unsigned short ot2;
    unsigned short ot3;
};
#pragma pack(pop)
static_assert(sizeof(DeHeader) == 8, "DeHeader must be 8 bytes");

}  // namespace

///////////////////////////////////////////////////////////////////////////////
SchemeBackend::SchemeBackend(const std::wstring& appDataDir,
                             const std::string& encKey,
                             bool isPrivate)
    : dataDir_(appDataDir + (isPrivate ? L"\\data2" : L"\\data1")),
      flagsPath_(appDataDir + L"\\flags.json") {
    if (!encKey.empty()) {
        bf_ = new CBlowfish();
        bf_->SetPassword(const_cast<char*>(encKey.c_str()));
    }
}

SchemeBackend::~SchemeBackend() {
    delete bf_;
}

///////////////////////////////////////////////////////////////////////////////
std::string SchemeBackend::UrlDecode(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size()) {
            auto hx = [](char c) -> int {
                return (c >= '0' && c <= '9') ? c - '0'
                     : (c >= 'a' && c <= 'f') ? c - 'a' + 10
                     : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;
            };
            int hi = hx(s[i + 1]), lo = hx(s[i + 2]);
            if (hi >= 0 && lo >= 0) { out += char(hi * 16 + lo); i += 2; continue; }
        } else if (s[i] == '+') {
            out += ' ';
            continue;
        }
        out += s[i];
    }
    return out;
}

std::string SchemeBackend::J(const std::string& s) {
    std::string out = "\"";
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
    out += "\"";
    return out;
}

std::string SchemeBackend::MimeOf(const std::wstring& krfPath) {
    // 去掉 .krf，取原始扩展名
    std::wstring p = krfPath;
    auto npos = p.rfind(L".krf");
    if (npos != std::wstring::npos && npos == p.size() - 4) p = p.substr(0, npos);
    auto dot = p.rfind(L'.');
    if (dot == std::wstring::npos) return "application/octet-stream";
    std::wstring ext = p.substr(dot + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
    if (ext == L"jpg" || ext == L"jpeg") return "image/jpeg";
    if (ext == L"png") return "image/png";
    if (ext == L"gif") return "image/gif";
    if (ext == L"webp") return "image/webp";
    if (ext == L"bmp") return "image/bmp";
    if (ext == L"mp4") return "video/mp4";
    if (ext == L"webm") return "video/webm";
    if (ext == L"mov") return "video/quicktime";
    return "application/octet-stream";
}

std::wstring SchemeBackend::ResolveKrf(const std::string& id) const {
    std::string decoded = UrlDecode(id);
    // 统一为反斜杠并拼接 dataDir
    std::wstring w = ToWide(decoded);
    for (auto& c : w) if (c == L'/') c = L'\\';
    std::wstring path = dataDir_;
    if (!w.empty()) {
        if (!path.empty() && path.back() != L'\\') path += L'\\';
        path += w;
    }
    path += L".krf";
    return path;
}

std::vector<std::wstring> SchemeBackend::EnumKrf(const std::wstring& root) const {
    std::vector<std::wstring> out;
    WIN32_FIND_DATAW fd{};
    std::wstring pattern = root;
    if (!pattern.empty() && pattern.back() != L'\\') pattern += L'\\';
    pattern += L"*";
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return out;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (wcscmp(fd.cFileName, L"..") == 0) continue;
            // 递归子目录
            std::wstring sub = root;
            if (!sub.empty() && sub.back() != L'\\') sub += L'\\';
            sub += fd.cFileName;
            auto child = EnumKrf(sub);
            for (auto& c : child) out.push_back(c);
        } else {
            std::wstring name = fd.cFileName;
            if (name.size() > 4 && _wcsicmp(name.c_str() + name.size() - 4, L".krf") == 0) {
                std::wstring full = root;
                if (!full.empty() && full.back() != L'\\') full += L'\\';
                full += name;
                // 转为相对 dataDir 的 id（用 '/' 分隔，去掉 .krf）
                if (full.size() > dataDir_.size() && _wcsnicmp(full.c_str(), dataDir_.c_str(), dataDir_.size()) == 0) {
                    std::wstring rel = full.substr(dataDir_.size());
                    if (!rel.empty() && rel[0] == L'\\') rel = rel.substr(1);
                    if (rel.size() > 4) rel = rel.substr(0, rel.size() - 4);
                    for (auto& c : rel) if (c == L'\\') c = L'/';
                    out.push_back(rel);
                }
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(out.begin(), out.end());
    return out;
}

void SchemeBackend::ProbeDims(const std::vector<uint8_t>& b, int& w, int& h) {
    w = 0; h = 0;
    const size_t n = b.size();
    if (n < 4) return;
    // PNG: 8 字节签名 + IHDR width/height (大端)
    if (n > 24 && b[0] == 0x89 && b[1] == 'P' && b[2] == 'N' && b[3] == 'G') {
        w = (b[16] << 24) | (b[17] << 16) | (b[18] << 8) | b[19];
        h = (b[20] << 24) | (b[21] << 16) | (b[22] << 8) | b[23];
        return;
    }
    // JPEG: 扫描 SOF0..SOF15（跳过 D8 后）
    size_t i = 2;
    while (i + 9 < n) {
        if (b[i] != 0xFF) { ++i; continue; }
        unsigned char m = b[i + 1];
        if (m >= 0xC0 && m <= 0xCF && m != 0xC4 && m != 0xC8 && m != 0xCC) {
            h = (b[i + 5] << 8) | b[i + 6];
            w = (b[i + 7] << 8) | b[i + 8];
            return;
        }
        int len = (b[i + 2] << 8) | b[i + 3];
        i += 2 + len;
    }
}

///////////////////////////////////////////////////////////////////////////////
bool SchemeBackend::GetImageBytes(const std::string& id,
                                  const std::string& /*kind*/,
                                  std::vector<uint8_t>& out,
                                  std::string& mime) {
    std::wstring krf = ResolveKrf(id);
    HANDLE hf = CreateFileW(krf.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;

    LARGE_INTEGER sz{};
    GetFileSizeEx(hf, &sz);
    if (sz.QuadPart < 8) { CloseHandle(hf); return false; }

    // 读 8 字节文件头
    DeHeader hdr{};
    DWORD rd = 0;
    ReadFile(hf, &hdr, 8, &rd, nullptr);
    long long dataStart = 8 + hdr.offset;          // 密文起始偏移
    long long cipherLen = sz.QuadPart - dataStart; // 密文长度（应为 8 的倍数）
    if (cipherLen <= 0) { CloseHandle(hf); return false; }

    // 跳到密文起点
    LARGE_INTEGER li{}; li.QuadPart = dataStart;
    SetFilePointerEx(hf, li, nullptr, FILE_BEGIN);

    out.resize((size_t)cipherLen);
    ReadFile(hf, out.data(), (DWORD)cipherLen, &rd, nullptr);
    CloseHandle(hf);

    if (hdr.type != 0 && bf_) {
        // Blowfish ECB 解密（按 8 字节块）
        bf_->Decrypt(out.data(), (unsigned long)out.size());
    }
    mime = MimeOf(krf);
    return true;
}

StatusInfo SchemeBackend::GetStatus() {
    StatusInfo s;
    s.version = "PhotoNest WebView2 v0.1";
    // 图库 = dataDir 下一级子目录
    WIN32_FIND_DATAW fd{};
    std::wstring pat = dataDir_;
    if (!pat.empty() && pat.back() != L'\\') pat += L'\\';
    pat += L"*";
    HANDLE h = FindFirstFileW(pat.c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
                wcscmp(fd.cFileName, L".") && wcscmp(fd.cFileName, L"..")) {
                ++s.galleries;
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    auto all = EnumKrf(dataDir_);
    s.images = (int64_t)all.size();
    // 粗略存储占用
    s.storage = std::to_string((int64_t)all.size()) + " 张加密图片";
    return s;
}

std::string SchemeBackend::ListGalleries() {
    std::ostringstream os;
    os << "{\"galleries\":[";
    WIN32_FIND_DATAW fd{};
    std::wstring pat = dataDir_;
    if (!pat.empty() && pat.back() != L'\\') pat += L'\\';
    pat += L"*";
    bool first = true;
    HANDLE h = FindFirstFileW(pat.c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
            if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
            std::wstring gname = fd.cFileName;
            std::wstring gpath = dataDir_ + L"\\" + gname;
            auto imgs = EnumKrf(gpath);
            std::string gid = ToUtf8(gname);
            std::string cover = imgs.empty() ? "" : ("/api/images/" + imgs[0] + "/thumb");
            if (!first) os << ",";
            first = false;
            os << "{\"id\":" << J(gid)
               << ",\"name\":" << J(gid)
               << ",\"cover\":" << J(cover)
               << ",\"count\":" << imgs.size() << "}";
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    os << "]}";
    return os.str();
}

std::string SchemeBackend::GetGallery(const std::string& id) {
    std::wstring gpath = dataDir_ + L"\\" + ToWide(id);
    auto imgs = EnumKrf(gpath);
    std::ostringstream os;
    os << "{\"id\":" << J(id)
       << ",\"name\":" << J(id)
       << ",\"count\":" << imgs.size() << "}";
    return os.str();
}

std::string SchemeBackend::ListImages(const std::string& gallery, int page, int size) {
    std::wstring gpath = dataDir_ + L"\\" + ToWide(gallery);
    auto all = EnumKrf(gpath);
    int total = (int)all.size();
    int pg = std::max(1, page);
    int sz = std::max(1, size);
    int start = (pg - 1) * sz;
    int end = std::min((int)all.size(), start + sz);

    std::ostringstream os;
    os << "{\"gallery\":" << J(gallery)
       << ",\"page\":" << pg << ",\"size\":" << sz
       << ",\"total\":" << total << ",\"images\":[";
    bool first = true;
    for (int i = start; i < end; ++i) {
        std::string id = ToUtf8(all[i]);
        std::wstring krf = dataDir_ + L"\\" + all[i] + L".krf";
        WIN32_FILE_ATTRIBUTE_DATA fad{};
        int64_t bytes = 0;
        if (GetFileAttributesExW(krf.c_str(), GetFileExInfoStandard, &fad)) {
            LARGE_INTEGER ls; ls.LowPart = fad.nFileSizeLow; ls.HighPart = fad.nFileSizeHigh;
            bytes = ls.QuadPart;
        }
        if (!first) os << ",";
        first = false;
        os << "{\"id\":" << J(id)
           << ",\"name\":" << J(id.substr(id.find_last_of('/') + 1))
           << ",\"thumb\":\"/api/images/" << id << "/thumb\""
           << ",\"full\":\"/api/images/" << id << "/full\""
           << ",\"size\":" << bytes << "}";
    }
    os << "]}";
    return os.str();
}

std::string SchemeBackend::GetImage(const std::string& id) {
    std::wstring krf = ResolveKrf(id);
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    int64_t bytes = 0;
    if (GetFileAttributesExW(krf.c_str(), GetFileExInfoStandard, &fad)) {
        LARGE_INTEGER ls; ls.LowPart = fad.nFileSizeLow; ls.HighPart = fad.nFileSizeHigh;
        bytes = ls.QuadPart;
    }
    int w = 0, h = 0;
    std::vector<uint8_t> buf;
    std::string mime;
    if (GetImageBytes(id, "full", buf, mime)) ProbeDims(buf, w, h);

    std::ostringstream os;
    os << "{\"id\":" << J(id)
       << ",\"name\":" << J(id.substr(id.find_last_of('/') + 1))
       << ",\"width\":" << w << ",\"height\":" << h
       << ",\"size\":" << bytes
       << ",\"taken\":\"\""
       << ",\"tags\":[]"
       << ",\"thumb\":\"/api/images/" << id << "/thumb\""
       << ",\"full\":\"/api/images/" << id << "/full\""
       << ",\"mime\":" << J(mime) << "}";
    return os.str();
}

std::string SchemeBackend::Search(const std::string& q, int page, int size) {
    auto all = EnumKrf(dataDir_);
    std::string ql = q;
    std::transform(ql.begin(), ql.end(), ql.begin(), ::tolower);
    std::vector<std::wstring> hit;
    for (auto& id : all) {
        std::string s = ToUtf8(id);
        std::transform(s.begin(), s.end(), s.begin(), ::tolower);
        if (s.find(ql) != std::string::npos) hit.push_back(id);
    }
    int total = (int)hit.size();
    int pg = std::max(1, page), sz = std::max(1, size);
    int start = (pg - 1) * sz, end = std::min((int)hit.size(), start + sz);

    std::ostringstream os;
    os << "{\"q\":" << J(q) << ",\"page\":" << pg << ",\"size\":" << sz
       << ",\"total\":" << total << ",\"images\":[";
    bool first = true;
    for (int i = start; i < end; ++i) {
        std::string id = ToUtf8(hit[i]);
        if (!first) os << ",";
        first = false;
        os << "{\"id\":" << J(id)
           << ",\"name\":" << J(id.substr(id.find_last_of('/') + 1))
           << ",\"thumb\":\"/api/images/" << id << "/thumb\""
           << ",\"full\":\"/api/images/" << id << "/full\"}";
    }
    os << "]}";
    return os.str();
}

std::string SchemeBackend::Upload(const std::string& gallery,
                                  const std::string& filename,
                                  const std::vector<uint8_t>& data) {
    // v1：直接以 .krf 形式写入 dataDir/gallery/<filename>.krf（不加密，type=0）
    std::wstring dir = dataDir_ + L"\\" + ToWide(gallery);
    CreateDirectoryW(dir.c_str(), nullptr);
    std::wstring path = dir + L"\\" + ToWide(filename) + L".krf";
    HANDLE hf = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return "{\"ok\":false,\"error\":\"write failed\"}";
    DeHeader hdr{}; hdr.type = 0; hdr.offset = 0;
    DWORD wr = 0;
    WriteFile(hf, &hdr, 8, &wr, nullptr);
    WriteFile(hf, data.data(), (DWORD)data.size(), &wr, nullptr);
    CloseHandle(hf);
    std::string id = gallery + "/" + filename;
    std::ostringstream os;
    os << "{\"ok\":true,\"id\":" << J(id) << "}";
    return os.str();
}

std::string SchemeBackend::GetFlags() {
    std::ifstream f(flagsPath_, std::ios::binary);
    if (!f) {
        // 默认开关
        return "{\"hw_accel\":true,\"webp_thumb\":false,\"face_recog\":false,"
               "\"dark_default\":false,\"lazy_load\":true,\"auto_tag\":false}";
    }
    std::stringstream ss; ss << f.rdbuf();
    return ss.str();
}

std::string SchemeBackend::SetFlags(const std::string& json) {
    std::ofstream f(flagsPath_, std::ios::binary | std::ios::trunc);
    if (f) f << json;
    return json;  // 回显保存后的值
}
