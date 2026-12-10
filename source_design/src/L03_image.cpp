// ============================================================================
//  L03_image.cpp —— 帧缓冲与 BMP 写出
//
//  BMP 有三个反直觉的地方，都在这里一次性处理掉，上层不用再操心：
//    1. 通道顺序是 BGR，不是 RGB；
//    2. 行是自下而上存储的，而我们的缓冲区是自上而下的；
//    3. 每行字节数必须补齐到 4 的倍数，否则整张图会斜着撕裂。
// ============================================================================

#include "L03_image.h"

#include <fstream>

namespace cg {

namespace {

// ---- BMP 文件头/信息头的字段尺寸（BMP 规范固定值，不属于可调参数）----
constexpr int kBmpFileHeaderSize = 14;  // BITMAPFILEHEADER
constexpr int kBmpInfoHeaderSize = 40;  // BITMAPINFOHEADER
constexpr int kBmpBitsPerPixel   = 24;  // 24 位真彩色
constexpr int kBytesPerPixel     = kBmpBitsPerPixel / 8;
constexpr int kRowAlignBytes     = 4;   // 行对齐单位
constexpr int kBmpPlanes         = 1;   // 固定为 1
constexpr unsigned kBmpResolution = 2835;  // 96 DPI 换算成像素/米，仅作元数据

// 把 0xRRGGBB 拆成三个通道。用位运算而不是结构体，避免字节序问题。
inline void unpack_rgb(unsigned rgb, unsigned char& r, unsigned char& g, unsigned char& b) {
    r = static_cast<unsigned char>((rgb >> 16) & 0xFF);
    g = static_cast<unsigned char>((rgb >> 8) & 0xFF);
    b = static_cast<unsigned char>(rgb & 0xFF);
}

// 小端写入辅助：BMP 的所有多字节字段都是小端序
inline void put_u16(std::vector<uint8_t>& buf, uint16_t v) {
    buf.push_back(static_cast<uint8_t>(v & 0xFF));
    buf.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
}

inline void put_u32(std::vector<uint8_t>& buf, uint32_t v) {
    buf.push_back(static_cast<uint8_t>(v & 0xFF));
    buf.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    buf.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    buf.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
}

}  // namespace

Image::Image(int width, int height)
    : w_(width), h_(height), px_(static_cast<size_t>(width) * height * 3, 0) {}

void Image::clear(unsigned rgb) {
    unsigned char r, g, b;
    unpack_rgb(rgb, r, g, b);

    // 逐像素写入。这里不用 memset，是因为 clear 要支持任意颜色。
    for (size_t i = 0; i < px_.size(); i += 3) {
        px_[i]     = r;
        px_[i + 1] = g;
        px_[i + 2] = b;
    }
}

void Image::set_pixel(int x, int y, unsigned rgb) {
    if (x < 0 || y < 0 || x >= w_ || y >= h_) return;  // 越界丢弃

    unsigned char r, g, b;
    unpack_rgb(rgb, r, g, b);

    size_t idx = (static_cast<size_t>(y) * w_ + x) * 3;
    px_[idx]     = r;
    px_[idx + 1] = g;
    px_[idx + 2] = b;
}

void Image::fill_rect(int x, int y, int w, int h, unsigned rgb) {
    // 先把矩形裁剪到画布内，再由 set_pixel 处理残余越界
    int x0 = (x < 0) ? 0 : x;
    int y0 = (y < 0) ? 0 : y;
    int x1 = x + w;
    int y1 = y + h;
    if (x1 > w_) x1 = w_;
    if (y1 > h_) y1 = h_;

    for (int yy = y0; yy < y1; ++yy)
        for (int xx = x0; xx < x1; ++xx)
            set_pixel(xx, yy, rgb);
}

bool Image::save_bmp(const std::filesystem::path& path) const {
    // 每行补齐到 4 字节：24 位时 w*3 常常不是 4 的倍数
    int row_bytes   = w_ * kBytesPerPixel;
    int padding     = (kRowAlignBytes - (row_bytes % kRowAlignBytes)) % kRowAlignBytes;
    int stride      = row_bytes + padding;
    uint32_t pixel_bytes = static_cast<uint32_t>(stride) * static_cast<uint32_t>(h_);
    uint32_t file_size   = kBmpFileHeaderSize + kBmpInfoHeaderSize + pixel_bytes;

    std::vector<uint8_t> buf;
    buf.reserve(file_size);

    // ---- BITMAPFILEHEADER (14 字节) ----
    buf.push_back('B');
    buf.push_back('M');
    put_u32(buf, file_size);                                        // 文件总大小
    put_u16(buf, 0);                                                // 保留
    put_u16(buf, 0);                                                // 保留
    put_u32(buf, kBmpFileHeaderSize + kBmpInfoHeaderSize);          // 像素数据偏移

    // ---- BITMAPINFOHEADER (40 字节) ----
    put_u32(buf, kBmpInfoHeaderSize);
    put_u32(buf, static_cast<uint32_t>(w_));   // 宽
    put_u32(buf, static_cast<uint32_t>(h_));   // 高：正数表示自下而上存储
    put_u16(buf, kBmpPlanes);
    put_u16(buf, kBmpBitsPerPixel);
    put_u32(buf, 0);                           // 压缩方式：0 = 不压缩
    put_u32(buf, pixel_bytes);
    put_u32(buf, kBmpResolution);              // 水平分辨率
    put_u32(buf, kBmpResolution);              // 垂直分辨率
    put_u32(buf, 0);                           // 调色板颜色数（24 位不需要）
    put_u32(buf, 0);                           // 重要颜色数

    // ---- 像素数据：自下而上、BGR、逐行补零 ----
    std::vector<uint8_t> row(static_cast<size_t>(stride), 0);
    for (int y = h_ - 1; y >= 0; --y) {        // 从最后一行开始写
        for (int x = 0; x < w_; ++x) {
            size_t src = (static_cast<size_t>(y) * w_ + x) * 3;
            size_t dst = static_cast<size_t>(x) * 3;
            row[dst]     = px_[src + 2];       // B
            row[dst + 1] = px_[src + 1];       // G
            row[dst + 2] = px_[src];           // R
        }
        // 行尾填充字节保持为 0（vector 已初始化）
        buf.insert(buf.end(), row.begin(), row.end());
    }

    // 用 std::ofstream 打开 filesystem::path：libstdc++ 在 Windows 上会转成
    // 宽字符 API，中文路径才不会因为 GBK/UTF-8 混用而打不开。
    std::ofstream ofs(path, std::ios::binary);
    if (!ofs.is_open()) return false;
    ofs.write(reinterpret_cast<const char*>(buf.data()),
              static_cast<std::streamsize>(buf.size()));
    return ofs.good();
}

}  // namespace cg
