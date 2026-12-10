// ============================================================================
//  L10_texture.cpp —— 纹理生成与采样
// ============================================================================

#include "L10_texture.h"

#include <algorithm>
#include <cmath>

namespace cg {

namespace {

// 0xRRGGBB 拆成三个 0..1 的分量
Vec3f unpack(unsigned c) {
    return Vec3f(static_cast<float>((c >> 16) & 0xFF) / 255.0f,   // 红
                 static_cast<float>((c >> 8) & 0xFF) / 255.0f,    // 绿
                 static_cast<float>(c & 0xFF) / 255.0f);          // 蓝
}

// 三个 0..1 的分量打包回 0xRRGGBB（带钳制与四舍五入）
unsigned pack(const Vec3f& c) {
    auto ch = [](float v) {
        if (v < 0.0f) v = 0.0f;
        if (v > 1.0f) v = 1.0f;
        return static_cast<unsigned>(v * 255.0f + 0.5f);
    };
    return (ch(c.x) << 16) | (ch(c.y) << 8) | ch(c.z);
}

// 线性插值：t = 0 取 a，t = 1 取 b
Vec3f lerp(const Vec3f& a, const Vec3f& b, float t) {
    return a * (1.0f - t) + b * t;
}

}  // namespace

unsigned Texture::sample(float u, float v) const {
    if (w <= 0 || h <= 0 || px.empty()) return 0;          // 空纹理：返回黑

    // wrap：取小数部分，使 u、v 落入 [0,1)。负坐标也一并处理
    // （fmod 对负数会返回负数，用 floor 才是正确的周期折叠）。
    u -= std::floor(u);
    v -= std::floor(v);

    int x = static_cast<int>(u * static_cast<float>(w));   // 列下标
    int y = static_cast<int>(v * static_cast<float>(h));   // 行下标
    if (x < 0) x = 0;                                      // 浮点误差兜底
    if (x >= w) x = w - 1;
    if (y < 0) y = 0;
    if (y >= h) y = h - 1;
    return px[static_cast<size_t>(y) * w + x];             // 行优先取像素
}

Vec3f Texture::sample_rgb(float u, float v) const {
    if (w <= 0 || h <= 0 || px.empty()) return Vec3f(0.0f, 0.0f, 0.0f);  // 空纹理

    // 双线性插值：最近邻在远处（一个像素跨很多纹素）会产生严重锯齿，
    // 双线性把四个相邻纹素按距离加权，肉眼观感平滑很多。
    u -= std::floor(u);                                    // wrap 到 [0,1)
    v -= std::floor(v);
    float fx = u * static_cast<float>(w) - 0.5f;           // 对齐到纹素中心
    float fy = v * static_cast<float>(h) - 0.5f;
    int x0 = static_cast<int>(std::floor(fx));             // 左侧纹素
    int y0 = static_cast<int>(std::floor(fy));             // 上侧纹素
    float tx = fx - static_cast<float>(x0);                // x 方向权重
    float ty = fy - static_cast<float>(y0);                // y 方向权重

    // 取四个角，越界坐标回卷（wrap）
    auto at = [&](int x, int y) -> Vec3f {
        x %= w; if (x < 0) x += w;                         // 负坐标也折回
        y %= h; if (y < 0) y += h;
        return unpack(px[static_cast<size_t>(y) * w + x]);
    };
    Vec3f c00 = at(x0, y0), c10 = at(x0 + 1, y0);          // 上边两点
    Vec3f c01 = at(x0, y0 + 1), c11 = at(x0 + 1, y0 + 1);  // 下边两点
    return lerp(lerp(c00, c10, tx), lerp(c01, c11, tx), ty);// 先横向再纵向插值
}

float Texture::sample_height(float u, float v) const {
    Vec3f c = sample_rgb(u, v);                            // 取颜色
    // 亮度公式（Rec.601）：人眼对绿最敏感、对蓝最不敏感
    return 0.299f * c.x + 0.587f * c.y + 0.114f * c.z;
}

Texture make_checker(int size, int cells, unsigned c1, unsigned c2) {
    Texture t;
    t.w = t.h = size;                                      // 正方形
    t.px.resize(static_cast<size_t>(size) * size);         // 分配
    if (cells < 1) cells = 1;                              // 至少一格

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            // 把像素坐标映射到"第几格"，奇偶决定颜色。
            // 用乘法再整除而不是除法，避免浮点误差。
            int cx = x * cells / size;
            int cy = y * cells / size;
            t.px[static_cast<size_t>(y) * size + x] =
                ((cx + cy) & 1) ? c2 : c1;                 // 棋盘交错
        }
    }
    return t;
}

Texture make_bump_stripes(int size, int stripes) {
    Texture t;
    t.w = t.h = size;
    t.px.resize(static_cast<size_t>(size) * size);
    if (stripes < 1) stripes = 1;

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(size);
            // 正弦高度场：0.5 + 0.5*cos(...) 落在 [0,1]，沿 u 方向来回起伏。
            float s = 0.5f + 0.5f * std::cos(2.0f * kPi * stripes * u);
            Vec3f g(s, s, s);                              // 灰度：三个分量相等
            t.px[static_cast<size_t>(y) * size + x] = pack(g);
        }
    }
    return t;
}

Texture make_environment(int size) {
    Texture t;
    t.w = t.h = size;
    t.px.resize(static_cast<size_t>(size) * size);

    // 调色板（全部 0..1）
    const Vec3f sky_top(0.10f, 0.30f, 0.75f);    // 天顶：深蓝
    const Vec3f sky_horizon(0.72f, 0.86f, 1.00f);// 地平线：浅蓝
    const Vec3f ground_a(0.24f, 0.42f, 0.18f);   // 地面方格 A：草绿
    const Vec3f ground_b(0.38f, 0.30f, 0.16f);   // 地面方格 B：土褐
    const Vec3f sun_color(1.00f, 0.95f, 0.60f);  // 太阳：暖黄

    for (int y = 0; y < size; ++y) {
        float v = (static_cast<float>(y) + 0.5f) / static_cast<float>(size);  // 0 顶 .. 1 底
        for (int x = 0; x < size; ++x) {
            float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(size);
            Vec3f c;

            if (v < 0.5f) {                                   // 上半：天空渐变
                float k = v / 0.5f;                           // 0 天顶 .. 1 地平线
                c = lerp(sky_top, sky_horizon, k);
            } else {                                          // 下半：棋盘地面
                int cx = static_cast<int>(u * 8.0f);          // 8 列
                int cy = static_cast<int>((v - 0.5f) * 16.0f); // 16 行
                c = ((cx + cy) & 1) ? ground_b : ground_a;
                // 越靠地平线越亮，模拟远处大气散射
                float k = (v - 0.5f) / 0.5f;                  // 0 地平线 .. 1 脚底
                c = lerp(c, sky_horizon, 0.45f * (1.0f - k));
            }

            // 太阳圆盘：位于天空偏左上
            float du = u - 0.22f;
            float dv = v - 0.24f;
            if (du * du + dv * dv < 0.0025f) c = sun_color;

            t.px[static_cast<size_t>(y) * size + x] = pack(c);
        }
    }
    return t;
}

Vec3f sample_environment(const Texture& tex, const Vec3f& dir) {
    // 把单位方向映射到经纬坐标。atan2 返回值域 [-π, π]，除以 2π 后
    // 加 0.5 归一到 [0,1]；acos 把 y ∈ [-1,1] 映射到 [0,π]，再除以 π。
    float u = std::atan2(dir.z, dir.x) / (2.0f * kPi) + 0.5f;
    float y = dir.y;
    if (y < -1.0f) y = -1.0f;                                  // acos 定义域保护
    if (y > 1.0f) y = 1.0f;
    float v = std::acos(y) / kPi;
    return tex.sample_rgb(u, v);
}

}  // namespace cg
