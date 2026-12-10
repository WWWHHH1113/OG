#pragma once

// ============================================================================
//  L10_texture.h —— 纹理映射（任务书第 12 项）
//
//  任务书把纹理分成三类，本文件对应提供三种：
//    1) 颜色纹理  —— make_checker：棋盘格，用面片自带的 UV 查图。
//    2) 几何纹理  —— make_bump_stripes：灰度高度场，用它的梯度扰动法线
//                    （凹凸映射 Bump Mapping），不改变几何形状。
//    3) 环境纹理  —— make_environment：经纬展开的"天空/地面"，按反射向量查图。
//
//  全部程序化生成，不读外部图片：工程只依赖 g++，没有图像解码库；
//  程序化纹理既免依赖，又能保证每次运行结果完全一致，便于报告截图复现。
//
//  存储约定：
//    · 像素按 0xRRGGBB 存（与 cfg 的颜色写法一致），行优先、v = 0 在顶部。
//    · UV 超出 [0,1] 时自动重复（wrap），所以一张小图可以平铺出很多格。
// ============================================================================

#include <vector>

#include "L02_math.h"

namespace cg {

struct Texture {
    int w = 0;                    // 宽（像素）
    int h = 0;                    // 高（像素）
    std::vector<unsigned> px;     // 长度 w*h，0xRRGGBB

    // 最近邻采样。u、v 先做 wrap（取小数部分），再映射到整数像素。
    unsigned sample(float u, float v) const;

    // 采样并拆成 0..1 的 RGB 三分量，供光照直接使用。
    Vec3f sample_rgb(float u, float v) const;

    // 采样并取亮度（0..1），供凹凸映射当作高度场使用。
    float sample_height(float u, float v) const;
};

// 棋盘格：cells × cells 个方格，两种颜色交替。
Texture make_checker(int size, int cells, unsigned c1, unsigned c2);

// 凹凸高度场：沿 u 方向的正弦条纹，灰度图（越亮越高）。
Texture make_bump_stripes(int size, int stripes);

// 环境图：上半天空渐变、下半棋盘地面，外加一个太阳圆盘。
// 按经纬展开存储，配合 sample_environment 使用。
Texture make_environment(int size);

// 按单位方向 dir 查环境图：
//   u = atan2(z, x) / 2π + 0.5
//   v = acos(y) / π        （y = +1 在头顶 → v = 0；y = -1 在脚底 → v = 1）
Vec3f sample_environment(const Texture& tex, const Vec3f& dir);

}  // namespace cg
