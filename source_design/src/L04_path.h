#pragma once

// ============================================================================
//  L04_path.h —— 产物路径统一生成
//
//  工程规则：产物目录名与文件名【只允许】由本模块生成。
//  业务代码里禁止出现 "output/xxx.bmp" 这样的字面量——改命名规则时只改这里。
//
//  命名规则（见 CLAUDE.md 第六节）：
//    实验目录：  output/第{NN}次实验_{YYYYMMDD}/
//    图片文件：  第{NN}次实验_{YYYYMMDD}_{内容}.bmp
//    日志文件：  第{NN}次实验_{YYYYMMDD}_{内容}.log
//
//  {NN} 来自 cfg::kExpNo（两位补零），{YYYYMMDD} 取运行时的本地日期，
//  所以同一天多次运行会写进同一个目录，便于对比不同参数下的结果。
//
//  ⚠ 为什么返回 std::filesystem::path 而不是 std::string：
//    Windows 下 std::string 路径会被按 ANSI(GBK) 解释，而源码里的中文是
//    UTF-8，直接传给 fopen 会找不到路径。std::filesystem::path 在 Windows
//    内部是 UTF-16，能正确处理中文目录名。
// ============================================================================

#include <filesystem>
#include <string>

namespace cg {
namespace path {

// 实验标签，形如 "第01次实验_20261203"（UTF-8 字符串）。日期取运行时本地时间。
std::string experiment_tag();

// 实验输出目录，形如 "output/第01次实验_20261203"。
// 调用时会自动创建该目录（已存在则跳过）。
std::filesystem::path experiment_dir();

// 实验产物的完整路径。
//   content —— 内容描述，如 "帧缓冲自检"（UTF-8）；
//   suffix  —— 扩展名，带点，如 ".bmp"。
std::filesystem::path experiment_file(const std::string& content, const char* suffix);

}  // namespace path
}  // namespace cg
