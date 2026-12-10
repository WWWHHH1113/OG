// ============================================================================
//  L02_math.cpp —— L02_math.h 的实现
//
//  这里出现的数字全部是数学定义的一部分（0、1、4 这类维度数），
//  不属于需要外置的可调参数，因此不放进 config。
// ============================================================================

#include "L02_math.h"

namespace cg {

Mat4 Mat4::identity() {
    Mat4 r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            r.m[i][j] = (i == j) ? 1.f : 0.f;
    return r;
}

Mat4 operator*(const Mat4& a, const Mat4& b) {
    Mat4 r;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            // 第 i 行点乘第 j 列：结果 r[i][j] = Σ_k a[i][k] * b[k][j]
            float sum = 0.f;
            for (int k = 0; k < 4; ++k)
                sum += a.m[i][k] * b.m[k][j];
            r.m[i][j] = sum;
        }
    }
    return r;
}

Vec3f transform_point(const Mat4& mat, const Vec3f& p) {
    // 齐次坐标 (x, y, z, 1) 乘以矩阵，得到 (x', y', z', w')
    float x = mat.m[0][0] * p.x + mat.m[0][1] * p.y + mat.m[0][2] * p.z + mat.m[0][3];
    float y = mat.m[1][0] * p.x + mat.m[1][1] * p.y + mat.m[1][2] * p.z + mat.m[1][3];
    float z = mat.m[2][0] * p.x + mat.m[2][1] * p.y + mat.m[2][2] * p.z + mat.m[2][3];
    float w = mat.m[3][0] * p.x + mat.m[3][1] * p.y + mat.m[3][2] * p.z + mat.m[3][3];

    // 透视除法。正交投影时第 4 行为 (0,0,0,1)，w 恒为 1，这里等于没做。
    if (w != 0.f)
        return {x / w, y / w, z / w};
    return {x, y, z};
}

Vec4f transform_vec4(const Mat4& mat, const Vec3f& p) {
    // 与 transform_point 完全相同的四次点乘，唯一区别是【不除以 w】：
    // 把 w 原样交回调用方。透视校正插值需要每个顶点的 w 作为 1/w 权重，
    // 一旦在这里除掉就再也拿不回来了。
    return {mat.m[0][0] * p.x + mat.m[0][1] * p.y + mat.m[0][2] * p.z + mat.m[0][3],  // x'
            mat.m[1][0] * p.x + mat.m[1][1] * p.y + mat.m[1][2] * p.z + mat.m[1][3],  // y'
            mat.m[2][0] * p.x + mat.m[2][1] * p.y + mat.m[2][2] * p.z + mat.m[2][3],  // z'
            mat.m[3][0] * p.x + mat.m[3][1] * p.y + mat.m[3][2] * p.z + mat.m[3][3]}; // w'
}

// ============================================================================
//                        基本变换
//
// 所有构造函数都从单位矩阵出发，只改需要的那几个元素。
// 这样做的好处：没被写到的位置天然是 0 或 1，不会因为漏初始化出现脏数据。
// ============================================================================

Mat4 mat_translation(float tx, float ty, float tz) {
    Mat4 m = Mat4::identity();  // 单位矩阵：对角线 1，其余 0
    m[0][3] = tx;               // 第 0 行第 3 列 = x 方向的位移
    m[1][3] = ty;               // 第 1 行第 3 列 = y 方向的位移
    m[2][3] = tz;               // 第 2 行第 3 列 = z 方向的位移
    return m;
}

Mat4 mat_scale(float sx, float sy, float sz) {
    Mat4 m = Mat4::identity();  // 单位矩阵
    m[0][0] = sx;               // x 方向缩放系数
    m[1][1] = sy;               // y 方向缩放系数
    m[2][2] = sz;               // z 方向缩放系数
    return m;
}

Mat4 mat_rotation_x(float deg) {
    float r = deg2rad(deg);     // 度数转弧度，三角函数只认弧度
    float c = std::cos(r);      // 余弦
    float s = std::sin(r);      // 正弦
    Mat4 m = Mat4::identity();  // 单位矩阵
    m[1][1] = c;                // y 与 y 的投影
    m[1][2] = -s;               // y 受 z 影响
    m[2][1] = s;                // z 受 y 影响
    m[2][2] = c;                // z 与 z 的投影
    return m;
}

Mat4 mat_rotation_y(float deg) {
    float r = deg2rad(deg);
    float c = std::cos(r);
    float s = std::sin(r);
    Mat4 m = Mat4::identity();
    m[0][0] = c;                // x 与 x
    m[0][2] = s;                // x 受 z 影响（注意符号与 x 轴旋转相反）
    m[2][0] = -s;               // z 受 x 影响
    m[2][2] = c;                // z 与 z
    return m;
}

Mat4 mat_rotation_z(float deg) {
    float r = deg2rad(deg);
    float c = std::cos(r);
    float s = std::sin(r);
    Mat4 m = Mat4::identity();
    m[0][0] = c;                // x 与 x
    m[0][1] = -s;               // x 受 y 影响
    m[1][0] = s;                // y 受 x 影响
    m[1][1] = c;                // y 与 y
    return m;
}

// ---- 五种对称：本质上就是缩放系数取 -1 的对角矩阵 ----

Mat4 mat_symmetry_x() {
    Mat4 m = Mat4::identity();
    m[1][1] = -1.0f;            // 只把 y 取反：关于 x 轴上下翻转
    return m;
}

Mat4 mat_symmetry_y() {
    Mat4 m = Mat4::identity();
    m[0][0] = -1.0f;            // 只把 x 取反：关于 y 轴左右翻转
    return m;
}

Mat4 mat_symmetry_origin() {
    Mat4 m = Mat4::identity();
    m[0][0] = -1.0f;            // x 取反
    m[1][1] = -1.0f;            // y 取反：等价于旋转 180°
    return m;
}

Mat4 mat_symmetry_y_eq_x() {
    Mat4 m = Mat4::identity();
    m[0][0] = 0.0f;             // x' 不再由 x 决定
    m[1][1] = 0.0f;             // y' 不再由 y 决定
    m[0][1] = 1.0f;             // x' = y
    m[1][0] = 1.0f;             // y' = x：交换两个分量
    return m;
}

Mat4 mat_shear(float shx, float shy) {
    Mat4 m = Mat4::identity();
    m[0][1] = shx;              // x' = x + shx * y
    m[1][0] = shy;              // y' = y + shy * x
    return m;
}

// ============================================================================
//                        复合变换（第 3 项）
//
// M = T(p) · R · T(-p)
// 读法是从右往左作用在点上：
//   1) T(-p) 把基准点搬到原点；
//   2) R     在原点做旋转/缩放（基本变换都只认原点）；
//   3) T(p)  再把基准点搬回原处。
// ============================================================================

Mat4 mat_rotation_about(float deg, float px, float py) {
    Mat4 to_origin = mat_translation(-px, -py, 0.0f);  // 把中心挪到原点
    Mat4 rotate    = mat_rotation_z(deg);              // 在原点旋转
    Mat4 back      = mat_translation(px, py, 0.0f);    // 挪回原处
    return back * rotate * to_origin;                  // 注意：先乘的在右边
}

Mat4 mat_scale_about(float sx, float sy, float px, float py) {
    Mat4 to_origin = mat_translation(-px, -py, 0.0f);  // 把中心挪到原点
    Mat4 scale     = mat_scale(sx, sy, 1.0f);          // 在原点缩放
    Mat4 back      = mat_translation(px, py, 0.0f);    // 挪回原处
    return back * scale * to_origin;                   // 组合成复合矩阵
}

}  // namespace cg
