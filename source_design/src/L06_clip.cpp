// ============================================================================
//  L06_clip.cpp —— 二维直线裁剪的两种实现
//
//  与 L05_raster 同属"屏幕空间"层：输入输出都是像素坐标。
//  两种算法都带边界容差（<= / >=），保证恰好落在窗口边上的点不会被删掉。
// ============================================================================

#include "L06_clip.h"

#include <cmath>  // std::round

namespace cg {

namespace {

// Cohen-Sutherland 的 4 位区域码。位运算组合：一个点的码可能同时表示"左且上"。
constexpr int kCodeLeft   = 1 << 0;  // 0001：点在窗口左侧
constexpr int kCodeRight  = 1 << 1;  // 0010：点在窗口右侧
constexpr int kCodeBottom = 1 << 2;  // 0100：点在窗口下方（y 更大）
constexpr int kCodeTop    = 1 << 3;  // 1000：点在窗口上方（y 更小）

}  // namespace

// ============================================================================
//                        Cohen-Sutherland 编码裁剪
// ============================================================================

bool clip_cohen_sutherland(const ClipRect& r, int& x0, int& y0, int& x1, int& y1) {
    // 窗口的四条边界，先算好避免循环里重复加法
    const int left   = r.x;          // 左边界 x
    const int right  = r.x + r.w;    // 右边界 x
    const int top    = r.y;          // 上边界 y（屏幕坐标 y 向下，值更小）
    const int bottom = r.y + r.h;    // 下边界 y（值更大）

    // 给一个点编码：把落在哪一侧的信息压进 4 个二进制位
    auto encode = [&](int x, int y) {
        int code = 0;                                 // 初始：在窗口内
        if (x < left)        code |= kCodeLeft;       // 偏左
        else if (x > right)  code |= kCodeRight;      // 偏右
        if (y < top)         code |= kCodeTop;        // 偏上（y 更小）
        else if (y > bottom) code |= kCodeBottom;     // 偏下（y 更大）
        return code;
    };

    while (true) {                                     // 反复裁剪，直到两端都可判定
        int c0 = encode(x0, y0);                       // 端点 0 的区域码
        int c1 = encode(x1, y1);                       // 端点 1 的区域码

        if ((c0 | c1) == 0) return true;               // 两端码全 0：整段在窗口内
        if ((c0 & c1) != 0) return false;              // 两端在某一位同时为 1：整段在同侧外部

        // 取窗口外的那一个端点来裁剪（若两个都在外，先处理端点 0）
        int code = (c0 != 0) ? c0 : c1;
        float nx = 0.0f;                               // 新端点 x（用浮点算，最后取整）
        float ny = 0.0f;                               // 新端点 y

        if (code & kCodeTop) {                         // 与上边界求交
            ny = static_cast<float>(top);              // 交点 y 固定为上边界
            nx = x0 + static_cast<float>(x1 - x0) * (top - y0) / (y1 - y0);  // 按比例插值 x
        } else if (code & kCodeBottom) {               // 与下边界求交
            ny = static_cast<float>(bottom);           // 交点 y 固定为下边界
            nx = x0 + static_cast<float>(x1 - x0) * (bottom - y0) / (y1 - y0);  // 按比例插值 x
        } else if (code & kCodeLeft) {                 // 与左边界求交
            nx = static_cast<float>(left);             // 交点 x 固定为左边界
            ny = y0 + static_cast<float>(y1 - y0) * (left - x0) / (x1 - x0);  // 按比例插值 y
        } else {                                       // 与右边界求交
            nx = static_cast<float>(right);            // 交点 x 固定为右边界
            ny = y0 + static_cast<float>(y1 - y0) * (right - x0) / (x1 - x0); // 按比例插值 y
        }

        // 把新交点写回被裁剪的那一端
        if (code == c0) {                              // 裁的是端点 0
            x0 = static_cast<int>(std::round(nx));     // 取整写回
            y0 = static_cast<int>(std::round(ny));     // 取整写回
        } else {                                       // 裁的是端点 1
            x1 = static_cast<int>(std::round(nx));     // 取整写回
            y1 = static_cast<int>(std::round(ny));     // 取整写回
        }
    }
}

// ============================================================================
//                        Liang-Barsky 参数化裁剪
//
//  线段参数式：P(t) = P0 + t·D，t ∈ [0,1]，D = P1 - P0。
//  对每条边界构造"进入/离开"约束，用 p、q 表示：p·t <= q。
//  逐条收缩可行区间 [t0, t1]，最后若 t0 <= t1 则可见。
// ============================================================================

bool clip_liang_barsky(const ClipRect& r, int& x0, int& y0, int& x1, int& y1) {
    const int dx = x1 - x0;          // 线段在 x 方向的总位移
    const int dy = y1 - y0;          // 线段在 y 方向的总位移

    float t0 = 0.0f;                 // 可见区间下界
    float t1 = 1.0f;                 // 可见区间上界

    // 处理一条边界：p 为方向分量，q 为端点到边界的距离
    // 返回 false 表示这条边界已经把整条线段判死
    auto test = [&](float p, float q) {
        if (p == 0.0f) {             // 线段与该边界平行
            return q >= 0.0f;        // q < 0 说明整段都在边界外侧，直接淘汰
        }
        float t = q / p;             // 交点对应的参数值
        if (p < 0.0f) {              // p < 0：从外侧进入，收缩下界
            if (t > t1) return false;// 进入点已经越过上界：不相交
            if (t > t0) t0 = t;      // 抬高下界
        } else {                     // p > 0：从内侧离开，收缩上界
            if (t < t0) return false;// 离开点早于下界：不相交
            if (t < t1) t1 = t;      // 压低上界
        }
        return true;
    };

    if (!test(static_cast<float>(-dx), static_cast<float>(x0 - r.x))) return false;          // 左边界
    if (!test(static_cast<float>(dx),  static_cast<float>(r.x + r.w - x0))) return false;    // 右边界
    if (!test(static_cast<float>(-dy), static_cast<float>(y0 - r.y))) return false;          // 上边界
    if (!test(static_cast<float>(dy),  static_cast<float>(r.y + r.h - y0))) return false;    // 下边界

    // 用最终的参数区间换算出新的两个端点
    int nx0 = static_cast<int>(std::round(x0 + t0 * dx));  // 裁剪后起点 x
    int ny0 = static_cast<int>(std::round(y0 + t0 * dy));  // 裁剪后起点 y
    int nx1 = static_cast<int>(std::round(x0 + t1 * dx));  // 裁剪后终点 x（以 x0 为基准）
    int ny1 = static_cast<int>(std::round(y0 + t1 * dy));  // 裁剪后终点 y

    x0 = nx0;                        // 写回起点 x
    y0 = ny0;                        // 写回起点 y
    x1 = nx1;                        // 写回终点 x
    y1 = ny1;                        // 写回终点 y
    return true;                     // 区间非空：线段可见
}

}  // namespace cg
