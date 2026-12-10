// ============================================================================
//  L08_camera.cpp —— 观察 / 投影 / 视口矩阵
// ============================================================================

#include "L08_camera.h"

#include <cmath>

namespace cg {

Mat4 mat_lookat(const Camera& cam) {
    // 相机坐标系的三个基向量（都用世界坐标表示）
    Vec3f z = normalize(cam.eye - cam.center);     // 相机朝后的方向
    Vec3f x = normalize(cross(cam.up, z));         // 屏幕向右
    Vec3f y = cross(z, x);                         // 屏幕向上（z、x 已单位正交，故 y 也是）

    // 逐分量取出，避免依赖结构体内存布局
    const float xv[3] = {x.x, x.y, x.z};           // x 基向量
    const float yv[3] = {y.x, y.y, y.z};           // y 基向量
    const float zv[3] = {z.x, z.y, z.z};           // z 基向量

    Mat4 m = Mat4::identity();
    for (int i = 0; i < 3; ++i) {                  // 旋转部分按行填
        m[0][i] = xv[i];                           // 第 0 行 = x
        m[1][i] = yv[i];                           // 第 1 行 = y
        m[2][i] = zv[i];                           // 第 2 行 = z
    }
    // 平移部分：要让【观察点 eye】落到相机原点，所以是 -dot(eye, basis)。
    // 注意不能写成 -center：那样相机没有被挪到原点，z 仍为 0，
    // 透视投影的 w = -z 就变成 0，除法会把三角形炸到屏幕外。
    m[0][3] = -dot(cam.eye, x);                    // x 方向偏移
    m[1][3] = -dot(cam.eye, y);                    // y 方向偏移
    m[2][3] = -dot(cam.eye, z);                    // z 方向偏移
    return m;
}

Mat4 mat_perspective(float fov_deg, float aspect, float near_z, float far_z) {
    float f = 1.0f / std::tan(deg2rad(fov_deg) * 0.5f);  // 视场角一半的余切

    Mat4 m;                                              // 先全部清零
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            m.m[i][j] = 0.0f;

    m[0][0] = f / aspect;                                // x 方向按宽高比压缩
    m[1][1] = f;                                         // y 方向按视场角缩放
    m[2][2] = (far_z + near_z) / (near_z - far_z);       // z 映射到 NDC
    m[2][3] = (2.0f * far_z * near_z) / (near_z - far_z);// z 的平移项
    m[3][2] = -1.0f;                                     // 关键：w = -z，实现透视除法
    return m;
}

Mat4 mat_ortho(float left, float right, float bottom, float top, float near_z, float far_z) {
    Mat4 m = Mat4::identity();                           // 只改对角与平移
    m[0][0] = 2.0f / (right - left);                     // x 缩放到 [-1,1]
    m[1][1] = 2.0f / (top - bottom);                     // y 缩放到 [-1,1]
    m[2][2] = -2.0f / (far_z - near_z);                  // z 缩放到 [-1,1]（方向相反）
    m[0][3] = -(right + left) / (right - left);          // x 平移
    m[1][3] = -(top + bottom) / (top - bottom);          // y 平移
    m[2][3] = -(far_z + near_z) / (far_z - near_z);      // z 平移
    return m;                                            // 第 4 行保持 (0,0,0,1)：无透视除法
}

Mat4 mat_viewport(int width, int height, int depth) {
    Mat4 m = Mat4::identity();
    m[0][0] = width / 2.0f;                              // x 缩放：[-1,1] -> 宽
    m[1][1] = -height / 2.0f;                            // y 缩放取负：翻转成"向下"
    m[2][2] = depth / 2.0f;                              // z 缩放：[-1,1] -> 深度
    m[0][3] = width / 2.0f;                              // x 平移到画面中央
    m[1][3] = height / 2.0f;                             // y 平移到画面中央
    m[2][3] = depth / 2.0f;                              // z 平移到 [0,depth]
    return m;
}

}  // namespace cg
