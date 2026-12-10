#pragma once

// ============================================================================
//  L09_render.h —— 光栅化渲染器：深度测试 + 背面剔除 + 三种着色 + 纹理
//  （任务书第 10、11、12 项）
//
//  这是整条管线的汇合点：接收已经算好的 Model / View / Projection / Viewport
//  四个矩阵，把三角形变换到屏幕空间、做消隐、再调用着色模型。
//
//  着色部分按 RenderHelp 的组织方式拆成独立的 ShadeModel 枚举：
//  同一套光栅化代码，只切换着色函数，就能得到原书要求的三张对比图。
//
//  一次绘制的大量开关收进 RenderOptions，避免 draw() 的参数列表无限膨胀：
//  着色模型、背面剔除、透视校正、三种纹理都在这里。
// ============================================================================

#include <vector>

#include "L02_math.h"
#include "L03_image.h"
#include "L07_model.h"
#include "L10_texture.h"

namespace cg {

// 三种着色模型 —— 任务书第 11 项点名要求
enum class ShadeModel {
    Flat,      // 均匀着色：整面一个颜色
    Gouraud,   // 平滑着色：顶点计算、颜色插值
    Phong      // Phong 着色：插值法线、逐像素计算
};

// 点光源
struct Light {
    Vec3f pos;     // 位置
    Vec3f color;   // 颜色（0..1）
};

// 材质：环境 / 漫反射 / 镜面三个系数 + 高光指数
struct Material {
    Vec3f ka;          // 环境光系数
    Vec3f kd;          // 漫反射系数
    Vec3f ks;          // 镜面反射系数
    float shininess;   // 高光指数，越大高光越锐利
};

// 一次绘制的全部可选项。默认值 = 原来的行为（Phong、剔除、透视校正），
// 这样旧调用点不必改动。
struct RenderOptions {
    ShadeModel shade = ShadeModel::Phong;   // 着色模型
    bool cull_backface = true;              // 背面剔除
    bool perspective_correct = true;        // 透视校正插值（第 12 项关键点）

    const Texture* color_map = nullptr;     // 颜色纹理：UV 查图当反照率
    const Texture* bump_map = nullptr;      // 几何纹理：灰度高度场扰动法线
    float bump_strength = 1.0f;             // 凹凸扰动强度
    const Texture* env_map = nullptr;       // 环境纹理：反射向量查图
    float env_strength = 1.0f;              // 环境反射权重

    Vec3f eye_pos;                          // 观察者位置（Blinn-Phong 半程向量、环境反射）
    Light light;                            // 光源
    Material material;                      // 材质

    // 栅格裁剪矩形（像素，相对整张帧缓冲）。w 或 h <= 0 表示不裁剪。
    // 一张图里并排多个子图时，用它把三角形限制在自己的格子里：
    // 否则大三角形会越过格子边界，甚至用更近的深度抢占邻格的像素。
    int clip_x = 0, clip_y = 0, clip_w = 0, clip_h = 0;
};

class Renderer {
public:
    explicit Renderer(Image& img);          // 绑定帧缓冲，同时建立同尺寸深度缓冲

    // 清屏（颜色 + 深度）
    void clear(unsigned bg);

    // 画一个模型（新接口，带全部选项）。
    void draw(const Model& model, const Mat4& model_mat, const Mat4& view,
              const Mat4& proj, const Mat4& vp, const RenderOptions& opt);

    // 旧接口：行为与之前完全一致（eye 取光源位置），内部转调新接口。
    void draw(const Model& model, const Mat4& model_mat, const Mat4& view,
              const Mat4& proj, const Mat4& vp, ShadeModel shade,
              const Light& light, const Material& material, bool cull);

    int drawn_triangles() const { return drawn_; }   // 实际通过剔除的三角形数

private:
    Image& img_;                    // 目标帧缓冲
    std::vector<float> zbuf_;       // 深度缓冲，长度 = w*h
    int drawn_ = 0;                 // 统计用

    // 单个三角形：屏幕坐标 + 世界坐标 + 世界法线 + UV + 1/w。
    // invw 供透视校正插值使用；不需要校正时它被忽略。
    void raster_triangle(const Vec3f screen[3], const Vec3f world[3],
                         const Vec3f normal[3], const Vec2f uv[3],
                         const float invw[3], const RenderOptions& opt);
};

}  // namespace cg
