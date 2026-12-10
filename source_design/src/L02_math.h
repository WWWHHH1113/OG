#pragma once

// ============================================================================
//  L02_math.h —— 向量与矩阵基础
//
//  只放纯数学：不涉及任何绘图状态、不引用 config。
//  上层模块（光栅化 / 相机 / 模型）都依赖本文件，所以这里必须保持零依赖。
//
//  约定：
//    · 向量按列向量处理，变换写成  M * v。
//    · 矩阵行主序存储：m[行][列]，m[3] 是第 4 行（平移量所在行）。
//    · 点用齐次坐标 (x, y, z, 1)，方向向量用 (x, y, z, 0)。
// ============================================================================

#include <cmath>

namespace cg {

// ---------------------------------------------------------------- 整数向量
// 屏幕像素坐标用它，避免浮点误差导致像素中心判断漂移。
struct Vec2i {
    int x = 0, y = 0;
    Vec2i() = default;
    Vec2i(int X, int Y) : x(X), y(Y) {}
};

// ---------------------------------------------------------------- 浮点向量
struct Vec2f {
    float x = 0.f, y = 0.f;
    Vec2f() = default;
    Vec2f(float X, float Y) : x(X), y(Y) {}
};

struct Vec3f {
    float x = 0.f, y = 0.f, z = 0.f;
    Vec3f() = default;
    Vec3f(float X, float Y, float Z) : x(X), y(Y), z(Z) {}
};

struct Vec4f {
    float x = 0.f, y = 0.f, z = 0.f, w = 0.f;
    Vec4f() = default;
    Vec4f(float X, float Y, float Z, float W) : x(X), y(Y), z(Z), w(W) {}
};

// ---------------------------------------------------------------- 向量运算
inline Vec3f operator+(const Vec3f& a, const Vec3f& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3f operator-(const Vec3f& a, const Vec3f& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3f operator*(const Vec3f& a, float k)       { return {a.x * k, a.y * k, a.z * k}; }

// 点积：a·b = |a||b|cosθ。光照里的 N·L、R·V 全靠它。
inline float dot(const Vec3f& a, const Vec3f& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// 叉积：结果同时垂直于 a、b，方向按右手定则。
// 用途：求法线、求相机基向量（up × z）、判断三角形绕向。
inline Vec3f cross(const Vec3f& a, const Vec3f& b) {
    return {a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
}

inline float length(const Vec3f& v) { return std::sqrt(dot(v, v)); }

// 单位化。调用方应保证向量非零；这里不做保护，
// 是为了让"忘了判零"在调试时暴露出来，而不是被悄悄吞成零向量。
inline Vec3f normalize(const Vec3f& v) {
    float len = length(v);
    return {v.x / len, v.y / len, v.z / len};
}

// ---------------------------------------------------------------- 4x4 矩阵
struct Mat4 {
    float m[4][4];  // m[行][列]

    // 单位矩阵：对角线为 1，其余为 0
    static Mat4 identity();

    float*       operator[](int row)       { return m[row]; }
    const float* operator[](int row) const { return m[row]; }
};

// 矩阵乘法。注意不满足交换律：A*B 表示"先做 B，再做 A"。
Mat4 operator*(const Mat4& a, const Mat4& b);

// 用矩阵变换一个点 (x,y,z,1)，并做透视除法（w != 1 时除以 w）。
// 透视投影矩阵的最后一行为 (0,0,-1,0)，变换后 w = -z，
// 这个除法正是"近大远小"的来源。
Vec3f transform_point(const Mat4& mat, const Vec3f& p);

// 与 transform_point 相同，但【不做】透视除法，直接返回 (x,y,z,w)。
// 透视校正插值需要保留每个顶点的 w（用它做 1/w 权重），
// 所以光栅化阶段要先拿到未除过的坐标。
Vec4f transform_vec4(const Mat4& mat, const Vec3f& p);

// ---------------------------------------------------------------- 常量
// 圆周率。放在数学层而不是 config：它是数学定义，不是可调参数。
inline constexpr float kPi = 3.14159265358979323846f;

// 角度转弧度：三角函数的入参一律用弧度，用户输入一律用角度。
inline float deg2rad(float deg) { return deg * kPi / 180.0f; }

// ---------------------------------------------------------------- 基本变换
// 4x4 齐次矩阵的写法统一在这里，上层只调用构造函数，不手拼矩阵元素。

// 平移：把 x、y、z 三个位移量放在第 4 列（行主序下是 m[0..2][3]）
Mat4 mat_translation(float tx, float ty, float tz);

// 缩放：对角线放 sx、sy、sz。sx = -1 就是关于 y 轴对称，
// 所以"对称"与"缩放"在数学上是同一类矩阵，只是系数取了 -1。
Mat4 mat_scale(float sx, float sy, float sz);

// 绕坐标轴旋转，参数单位是【度】，内部转成弧度。
Mat4 mat_rotation_x(float deg);
Mat4 mat_rotation_y(float deg);
Mat4 mat_rotation_z(float deg);

// ---- 任务书第 2 项点名的"对称"：五种常见对称 ----
Mat4 mat_symmetry_x();       // 关于 x 轴：y -> -y
Mat4 mat_symmetry_y();       // 关于 y 轴：x -> -x
Mat4 mat_symmetry_origin();  // 关于原点：x -> -x, y -> -y
Mat4 mat_symmetry_y_eq_x();  // 关于直线 y = x：交换 x 与 y

// ---- 任务书第 2 项点名的"错切" ----
// x' = x + shx * y；y' = y + shy * x
Mat4 mat_shear(float shx, float shy);

// ---------------------------------------------------------------- 复合变换
// 任务书第 3 项：相对任意点的变换。
// 数学上只有一句话——先平移到原点，做完变换，再平移回去。
//   M = T(p) · R(θ) · T(-p)
// 注意矩阵乘法不满足交换律，顺序写反了结果就完全不对。
Mat4 mat_rotation_about(float deg, float px, float py);

// 以任意点为中心缩放：M = T(p) · S(sx,sy) · T(-p)
Mat4 mat_scale_about(float sx, float sy, float px, float py);

}  // namespace cg
