// ============================================================================
//  L04_path.cpp —— 产物路径统一生成
//
//  用 std::filesystem 建目录、拼路径。所有来自 UTF-8 字面量的字符串都要
//  经过 std::filesystem::u8path() 转成原生路径，否则 Windows 下中文目录名
//  会被按 GBK 解释而解析失败。
// ============================================================================

#include "L04_path.h"

#include "L01_config.h"

#include <cstdio>
#include <ctime>

namespace cg {
namespace path {

namespace {

// 返回 YYYYMMDD。用 C 风格 strftime，避免 <chrono> 在不同实现上的格式化差异。
std::string format_date_yyyymmdd() {
    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);  // 单线程程序，无需线程安全版本

    char buf[16] = {0};  // "YYYYMMDD" 最长 8 字符 + 结束符
    std::strftime(buf, sizeof(buf), "%Y%m%d", local);
    return std::string(buf);
}

}  // namespace

std::string experiment_tag() {
    // 形如 "第01次实验_20261203"
    char buf[64] = {0};
    std::snprintf(buf, sizeof(buf), "第%02d次实验_%s",
                  cfg::kExpNo, format_date_yyyymmdd().c_str());
    return std::string(buf);
}

std::filesystem::path experiment_dir() {
    // u8path：把 UTF-8 字节串按 UTF-8 解码成原生宽字符路径
    std::filesystem::path dir =
        std::filesystem::u8path(cfg::kOutputRoot) / std::filesystem::u8path(experiment_tag());

    // 存在即跳过；建立失败会在写文件时以打开失败的形式暴露出来
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);

    return dir;
}

std::filesystem::path experiment_file(const std::string& content, const char* suffix) {
    // 形如 "output/第01次实验_20261203/第01次实验_20261203_帧缓冲自检.bmp"
    std::string name = experiment_tag() + "_" + content + suffix;
    return experiment_dir() / std::filesystem::u8path(name);
}

}  // namespace path
}  // namespace cg
