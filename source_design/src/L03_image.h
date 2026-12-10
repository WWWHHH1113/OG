#pragma once

// ============================================================================
//  L03_image.h —— 帧缓冲与位图输出
//
//  职责只有两件：在内存里画点，把内存写成 BMP 文件。
//  不关心任何图形算法（直线、三角形、着色都在上层）。
//
//  坐标系：
//    · 帧缓冲内部 y 轴【向下】，原点在左上角，与 BMP 的存储习惯一致。
//    · 世界坐标（y 向上）到屏幕坐标（y 向下）的翻转由视口变换负责，
//      不在这一层做——这样每个算法模块都只需要面对一种坐标约定。
//
//  颜色格式：
//    对外统一用 0xRRGGBB 一个整数（见 L01_config.h），内部拆成 RGB 三字节。
//    写 BMP 时再转成 BGR —— BMP 的通道顺序与直觉相反，这是最常见的踩坑点。
// ============================================================================

#include <cstdint>
#include <filesystem>
#include <vector>

namespace cg {

class Image {
public:
    // 构造即分配并清零（黑色），尺寸来自 cfg::kCanvasWidth/Height。
    Image(int width, int height);

    int width() const { return w_; }
    int height() const { return h_; }

    // 用单一颜色填满整张图。参数是 0xRRGGBB。
    void clear(unsigned rgb);

    // 画一个像素。坐标越界时静默丢弃——光栅化产生越界点是常态，
    // 让每个调用点自己判边界会把算法逻辑淹没掉。
    void set_pixel(int x, int y, unsigned rgb);

    // 填充实心矩形，左上角 (x, y)，宽 w 高 h。边界自动裁剪。
    void fill_rect(int x, int y, int w, int h, unsigned rgb);

    // 写出 24 位 BMP。成功返回 true。
    // 参数用 std::filesystem::path 而非 std::string：中文路径下前者才能
    // 正确按 UTF-16 打开文件（见 L04_path.h 的说明）。
    // 文件名请用 path::experiment_file() 生成，不要手写。
    bool save_bmp(const std::filesystem::path& path) const;

private:
    int w_;
    int h_;
    std::vector<uint8_t> px_;  // 长度 w*h*3，顺序 R,G,B，行优先，自上而下
};

}  // namespace cg
