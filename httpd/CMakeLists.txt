#######################################################################
# httpd —— 本地 HTTP 服务 + 后端适配（静态库）
# 编译到现有 clang 工具链；webview2_host 在 VS 中直接引用其源文件。
#######################################################################

add_library(photonest_httpd STATIC
    HttpServer.cpp
    SchemeBackend.cpp
    ${CMAKE_SOURCE_DIR}/photol/photol/Blowfish.cpp
)

target_include_directories(photonest_httpd PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}            # HttpServer.h / SchemeBackend.h / BackendApi.h
    ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty # cpp-httplib (httplib.h)
    ${CMAKE_SOURCE_DIR}/photol/photol      # Blowfish.h
)

# 仅 HTTP（localhost，无需 OpenSSL / HTTPS）
target_compile_definitions(photonest_httpd PUBLIC
    CPPHTTPLIB_HTTP_ONLY
    NOMINMAX
)

target_link_libraries(photonest_httpd
    ws2_32
    crypt32
    wsock32
)
