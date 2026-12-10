#pragma once

// ============================================================================
//  L05_raster.h —— 图元光栅化（任务书第 1 项）
//
//  这一层只回答一个问题：给几个整数坐标，怎么在帧缓冲上落下正确的像素。
//  不涉及变换、不做裁剪——那些在 L06_clip 与上层相机模块里。
//
//  直线内核沿用 tinyrenderer 的做法（整数增量 + 交换 x/y 处理陡斜率），
//  另外补两种算法用于对比；圆采用中点画圆 + 八分对称，这是任务书第 1 项
//  点名要求、而 tinyrenderer 并不提供的内容。
// ============================================================================

#include "L02_math.h"
#include "L03_image.h"

namespace cg {
namespace raster {

// ---------------------------------------------------------------- 直线
// 三个函数接口完全一致，只是内核不同，专门用于画在同一张图里做对比。
// 参数都是整数像素坐标；终点坐标自动包含，闭区间。

// DDA（数值微分法）：浮点步进，最容易理解，也最容易积累误差。
void line_dda(Image& img, int x0, int y0, int x1, int y1, unsigned rgb);

// 中点画线：全程整数运算，用判别式决定下一个像素取正右方还是右上方。
void line_midpoint(Image& img, int x0, int y0, int x1, int y1, unsigned rgb);

// Bresenham 画线：整数误差累积，与中点法数学等价、实现形式不同。
void line_bresenham(Image& img, int x0, int y0, int x1, int y1, unsigned rgb);

// ---------------------------------------------------------------- 圆
// 中点画圆：只算一个八分圆，其余七段靠对称得到。
// 半径用整数，圆心用整数像素坐标。
void circle_midpoint(Image& img, int cx, int cy, int r, unsigned rgb);

// ---------------------------------------------------------------- 三角形
// 三角形填充两种算法，同样是为了对比。

// 重心坐标法：遍历包围盒，用三个叉积判断点是否在三角形内。
// 优点：天然给出三个权重，后续插值颜色/UV/深度可以直接复用。
void triangle_barycentric(Image& img, const Vec2i v[3], unsigned rgb);

// 扫描线法：按 y 从小到大逐行求左右边界，再水平填充。
// 优点：不需要遍历包围盒里的无效像素，效率高。
void triangle_scanline(Image& img, const Vec2i v[3], unsigned rgb);

// ---------------------------------------------------------------- 多边形
// 用 Bresenham 把多边形的每条边画出来（线框）。n 为顶点个数。
void polygon_wireframe(Image& img, const Vec2i* pts, int n, unsigned rgb);

}  // namespace raster
}  // namespace cg
