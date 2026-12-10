#pragma once

// ============================================================================
//  L08_camera.h —— 观察、投影与视口（任务书第 8、9 项）
//
//  签名与 tinyrenderer 保持一致（lookat / viewport 的参数顺序），
//  这样从课内实验迁移过来的代码不用改调用方式；另外补上正投影，
//  以及可以直接演示"一点 / 两点 / 三点透视"的相机朝向参数。
//
//  坐标约定：NDC 为 [-1,1]^3，视口把 NDC 映射到帧缓冲的
//  [0,w] × [0,h]，且 **y 轴向下**（与 L03_image 的存储方向一致，省掉翻转）。
// ============================================================================

#include "L02_math.h"

namespace cg {

// 相机：观察点、注视点、上方向。第 8 项要求的就是由它算出观察矩阵。
struct Camera {
    Vec3f eye;      // 观察点（相机位置）
    Vec3f center;   // 注视点
    Vec3f up;       // 上方向（不要与视线平行）
};

// 观察变换（lookat）：把世界坐标转到相机坐标。
//   z 轴 = normalize(eye - center)（相机朝后）
//   x 轴 = normalize(up × z)
//   y 轴 = z × x
// 旋转部分按行填，平移部分是 -center。
Mat4 mat_lookat(const Camera& cam);

// 透视投影：fov 为垂直视场角（度），aspect 为宽高比。
// 返回的矩阵把视锥压成 NDC 立方体，最后一行为 (0,0,-1,0)，
// 于是变换后的 w = -z，透视除法自然产生"近大远小"。
Mat4 mat_perspective(float fov_deg, float aspect, float near_z, float far_z);

// 正交投影：视景体为 [left,right] × [bottom,top] × [near,far]，没有近大远小。
// 这是任务书第 9 项点名要求、而 tinyrenderer 不提供的投影方式。
Mat4 mat_ortho(float left, float right, float bottom, float top, float near_z, float far_z);

// 视口变换：把 NDC 的 [-1,1] 映射到 [0,w] × [0,h]。
// 注意 y 方向取负号——NDC 的 +1 在上方，而帧缓冲的 y 向下。
Mat4 mat_viewport(int width, int height, int depth);

}  // namespace cg
