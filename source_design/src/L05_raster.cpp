// ============================================================================
//  L05_raster.cpp —— 图元光栅化实现
//
//  文件内的坐标一律是【帧缓冲坐标】：原点左上、y 向下、整数像素。
//  世界坐标到屏幕坐标的翻转在相机模块里做，这里不掺和。
// ============================================================================

#include "L05_raster.h"

#include <algorithm>  // std::swap / std::min / std::max
#include <cmath>      // std::abs / std::round

namespace cg {
namespace raster {

// ============================================================================
//                        Bresenham 画线
//
//  思路：把斜率 > 1 的线段先交换 x/y，化成 |k| <= 1 的情况统一处理。
//  之后 x 每步必进 1，y 是否进 1 由误差项 err 决定。
//  全程整数：err 累积的是 2*dy 与 2*dx，放大 2 倍即可避免小数。
// ============================================================================

void line_bresenham(Image& img, int x0, int y0, int x1, int y1, unsigned rgb) {
    bool steep = false;                                   // 标记是否做过 x/y 交换
    if (std::abs(x0 - x1) < std::abs(y0 - y1)) {          // 斜率绝对值 > 1
        std::swap(x0, y0);                                // 交换起点 x/y
        std::swap(x1, y1);                                // 交换终点 x/y
        steep = true;                                     // 记住要还原
    }

    if (x0 > x1) {                                        // 统一成从左往右画
        std::swap(x0, x1);                                // 交换起点终点 x
        std::swap(y0, y1);                                // 交换起点终点 y
    }

    int dx = x1 - x0;                                     // x 方向总增量（非负）
    int dy = std::abs(y1 - y0);                           // y 方向总增量（非负）
    int y = y0;                                           // 当前 y，逐步更新
    int err = -dx;                                        // 误差项，初值为 -dx

    for (int x = x0; x <= x1; ++x) {                      // 逐列推进
        if (steep)                                        // 若交换过
            img.set_pixel(y, x, rgb);                     // 落笔时把坐标换回去
        else
            img.set_pixel(x, y, rgb);                     // 正常落笔

        err += 2 * dy;                                    // 误差累积一个 2*dy
        if (err > 0) {                                    // 误差越过阈值
            y += (y1 > y0) ? 1 : -1;                      // y 沿终点方向走一格
            err -= 2 * dx;                                // 扣回 2*dx
        }
    }
}

// ============================================================================
//                        DDA 画线（数值微分法）
//
//  思路：取 x/y 增量中较大的那个作为步数，把两个方向的增量都除以步数，
//  得到每步的浮点增量，逐步累加。最容易理解，也最容易看出浮点误差。
// ============================================================================

void line_dda(Image& img, int x0, int y0, int x1, int y1, unsigned rgb) {
    int dx = x1 - x0;                                     // x 总增量（可正可负）
    int dy = y1 - y0;                                     // y 总增量（可正可负）
    int steps = std::max(std::abs(dx), std::abs(dy));     // 步数 = 较大的那个增量

    if (steps == 0) {                                     // 起点终点重合
        img.set_pixel(x0, y0, rgb);                       // 只画一个点
        return;                                           // 直接返回
    }

    float x_inc = static_cast<float>(dx) / steps;         // 每步 x 的增量
    float y_inc = static_cast<float>(dy) / steps;         // 每步 y 的增量
    float x = static_cast<float>(x0);                     // 当前浮点 x
    float y = static_cast<float>(y0);                     // 当前浮点 y

    for (int i = 0; i <= steps; ++i) {                    // 走 steps+1 个点
        img.set_pixel(static_cast<int>(std::round(x)),    // 四舍五入取整
                      static_cast<int>(std::round(y)),    // 四舍五入取整
                      rgb);                               // 落笔
        x += x_inc;                                       // 累加 x 增量
        y += y_inc;                                       // 累加 y 增量
    }
}

// ============================================================================
//                        中点画线
//
//  只考虑 |k| <= 1：x 每步必进 1，判断下一个像素是正右方 (x+1, y)
//  还是右上方 (x+1, y+1)。判别式取中点误差，全程整数。
//  |k| > 1 时把 x/y 互换，用同一套逻辑（见 dy > dx 分支）。
// ============================================================================

void line_midpoint(Image& img, int x0, int y0, int x1, int y1, unsigned rgb) {
    int dx = std::abs(x1 - x0);                           // x 方向跨度（非负）
    int dy = std::abs(y1 - y0);                           // y 方向跨度（非负）
    int sx = (x0 < x1) ? 1 : -1;                          // x 的步进方向
    int sy = (y0 < y1) ? 1 : -1;                          // y 的步进方向
    int x = x0;                                           // 当前 x
    int y = y0;                                           // 当前 y

    if (dx >= dy) {                                       // 情况一：|k| <= 1，以 x 为步进方向
        int d = 2 * dy - dx;                              // 判别式初值
        while (true) {                                    // 一直画到终点
            img.set_pixel(x, y, rgb);                     // 落笔当前像素
            if (x == x1) break;                           // 到达终点就停
            if (d < 0) {                                  // 中点在直线下方
                d += 2 * dy;                              // 取正右方，判别式增量
            } else {                                      // 中点在直线上方
                y += sy;                                  // 取右上方：y 前进一格
                d += 2 * (dy - dx);                       // 判别式增量
            }
            x += sx;                                      // x 每步必进一格
        }
    } else {                                              // 情况二：|k| > 1，以 y 为步进方向
        int d = 2 * dx - dy;                              // 判别式初值（dx/dy 互换）
        while (true) {                                    // 一直画到终点
            img.set_pixel(x, y, rgb);                     // 落笔当前像素
            if (y == y1) break;                           // 到达终点就停
            if (d < 0) {                                  // 中点在直线左侧
                d += 2 * dx;                              // 取正下方，判别式增量
            } else {                                      // 中点在直线右侧
                x += sx;                                  // 取右下方：x 前进一格
                d += 2 * (dx - dy);                       // 判别式增量
            }
            y += sy;                                      // y 每步必进一格
        }
    }
}

// ============================================================================
//                        中点画圆（八分对称）
//
//  只计算 45° 到 90° 这一段（x 从 0 增到 x == y），其余七段由 8 个对称点
//  一次性画完。这是任务书第 1 项点名要求、而 tinyrenderer 不提供的算法。
// ============================================================================

void circle_midpoint(Image& img, int cx, int cy, int r, unsigned rgb) {
    int x = 0;                                            // 从圆的最上方开始
    int y = r;                                            // y 初始等于半径
    int d = 1 - r;                                        // 判别式初值（经典形式）

    while (x <= y) {                                      // 只画到八分圆的中点
        // 八个对称点：把 (x,y) 关于四条轴/对角线翻折
        img.set_pixel(cx + x, cy + y, rgb);               // 第一象限，右上
        img.set_pixel(cx + y, cy + x, rgb);               // 第一象限，交换 x/y
        img.set_pixel(cx - x, cy + y, rgb);               // 第二象限
        img.set_pixel(cx - y, cy + x, rgb);               // 第二象限，交换
        img.set_pixel(cx + x, cy - y, rgb);               // 第四象限
        img.set_pixel(cx + y, cy - x, rgb);               // 第四象限，交换
        img.set_pixel(cx - x, cy - y, rgb);               // 第三象限
        img.set_pixel(cx - y, cy - x, rgb);               // 第三象限，交换

        if (d < 0) {                                      // 中点在圆内
            d += 2 * x + 3;                               // 保持 y 不变，更新判别式
        } else {                                          // 中点在圆外或圆上
            d += 2 * (x - y) + 5;                         // 判别式增量（含 y 变化）
            --y;                                          // y 向内收一格
        }
        ++x;                                              // x 每步必进一格
    }
}

// ============================================================================
//                        三角形填充：重心坐标法
//
//  对包围盒内每个像素，计算它相对三条边的有向面积（叉积）。
//  三个面积同号即在三角形内（含边界）。叉积是整数运算，边界像素不会被漏掉。
// ============================================================================

void triangle_barycentric(Image& img, const Vec2i v[3], unsigned rgb) {
    // 先求包围盒，避免遍历整张图
    int min_x = std::min(std::min(v[0].x, v[1].x), v[2].x);  // 三个顶点的最小 x
    int max_x = std::max(std::max(v[0].x, v[1].x), v[2].x);  // 三个顶点的最大 x
    int min_y = std::min(std::min(v[0].y, v[1].y), v[2].y);  // 三个顶点的最小 y
    int max_y = std::max(std::max(v[0].y, v[1].y), v[2].y);  // 三个顶点的最大 y

    // 边函数：返回点 (px,py) 相对有向边 a->b 的位置（叉积的 z 分量）
    auto edge = [](const Vec2i& a, const Vec2i& b, int px, int py) {
        return (b.x - a.x) * (py - a.y) - (b.y - a.y) * (px - a.x);  // 二维叉积
    };

    for (int y = min_y; y <= max_y; ++y) {                // 逐行扫描包围盒
        for (int x = min_x; x <= max_x; ++x) {            // 逐列扫描包围盒
            int w0 = edge(v[1], v[2], x, y);              // 相对边 v1-v2 的有向面积
            int w1 = edge(v[2], v[0], x, y);              // 相对边 v2-v0 的有向面积
            int w2 = edge(v[0], v[1], x, y);              // 相对边 v0-v1 的有向面积

            bool all_nonneg = (w0 >= 0 && w1 >= 0 && w2 >= 0);  // 同为正：逆时针绕向
            bool all_nonpos = (w0 <= 0 && w1 <= 0 && w2 <= 0);  // 同为负：顺时针绕向
            if (all_nonneg || all_nonpos) {               // 两种绕向都算"在内部"
                img.set_pixel(x, y, rgb);                 // 填充该像素
            }
        }
    }
}

// ============================================================================
//                        三角形填充：扫描线法
//
//  逐行求扫描线与三角形三条边的交点，取最左与最右之间填充。
//  相比包围盒法，不会遍历三角形外的空白像素。
// ============================================================================

void triangle_scanline(Image& img, const Vec2i v[3], unsigned rgb) {
    int min_y = std::min(std::min(v[0].y, v[1].y), v[2].y);  // 三角形的最高点（y 最小）
    int max_y = std::max(std::max(v[0].y, v[1].y), v[2].y);  // 三角形的最低点（y 最大）

    for (int y = min_y; y <= max_y; ++y) {                // 逐条水平扫描线
        int xs[3];                                        // 该扫描线与三条边的交点 x
        int cnt = 0;                                      // 有效交点个数

        for (int i = 0; i < 3; ++i) {                     // 遍历三条边
            const Vec2i& a = v[i];                        // 边的起点
            const Vec2i& b = v[(i + 1) % 3];              // 边的终点（首尾相接）

            if (a.y == b.y) continue;                     // 水平边不与扫描线相交，跳过
            if (y < std::min(a.y, b.y) || y > std::max(a.y, b.y)) continue;  // 扫描线超出这条边的 y 范围

            // 线性插值求交点 x：x = a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y)
            float t = static_cast<float>(y - a.y) / static_cast<float>(b.y - a.y);
            xs[cnt++] = static_cast<int>(a.x + t * (b.x - a.x));  // 截断取整
        }

        if (cnt < 2) continue;                            // 交点不足两个，构不成填充段

        int left  = std::min(xs[0], xs[1]);               // 左边界初值
        int right = std::max(xs[0], xs[1]);               // 右边界初值
        if (cnt == 3) {                                   // 三条边都相交时（恰好过顶点）
            left  = std::min(std::min(xs[0], xs[1]), xs[2]);  // 三个交点中的最小值
            right = std::max(std::max(xs[0], xs[1]), xs[2]);  // 三个交点中的最大值
        }

        for (int x = left; x <= right; ++x) {             // 水平填充这一段
            img.set_pixel(x, y, rgb);                     // 逐像素落笔
        }
    }
}

// ============================================================================
//                        多边形线框
//
//  把相邻顶点用 Bresenham 连起来，最后一个顶点回到第一个，形成闭合轮廓。
// ============================================================================

void polygon_wireframe(Image& img, const Vec2i* pts, int n, unsigned rgb) {
    if (n < 2) return;                                    // 少于两个点没有边可画
    for (int i = 0; i < n; ++i) {                         // 遍历每个顶点
        const Vec2i& a = pts[i];                          // 当前顶点
        const Vec2i& b = pts[(i + 1) % n];                // 下一个顶点（取模实现闭合）
        line_bresenham(img, a.x, a.y, b.x, b.y, rgb);     // 画这一条边
    }
}

}  // namespace raster
}  // namespace cg
