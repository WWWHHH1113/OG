// ============================================================================
//  L09_render.cpp —— 深度测试 + 背面剔除 + 三种着色 + 纹理映射
//
//  管线顺序（与任务书条目一一对应）：
//    模型变换(2–5) → 观察变换(8) → 投影变换(9) → 视口 → 背面剔除(10)
//    → 三角形光栅化(1) → 深度测试(10) → 着色(11) → 纹理(12)
//
//  第 12 项的关键点：屏幕空间里【不能】直接线性插值 UV。
//  正确的是插值 u/w、v/w、1/w 这三个量，再逐像素相除还原（透视校正）。
//  RenderOptions::perspective_correct 打开/关闭这条分支，
//  就能直接产出设计文档要求的"校正 vs 未校正"对比图。
// ============================================================================

#include "L09_render.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace cg {

namespace {

// 0..1 的三分量 -> 0xRRGGBB，带钳制
unsigned to_rgb(const Vec3f& c) {
    auto ch = [](float v) {                          // 单通道处理
        if (v < 0.0f) v = 0.0f;                      // 下限钳制
        if (v > 1.0f) v = 1.0f;                      // 上限钳制
        return static_cast<unsigned>(v * 255.0f + 0.5f);  // 四舍五入到 0..255
    };
    return (ch(c.x) << 16) | (ch(c.y) << 8) | ch(c.z);    // 拼成 0xRRGGBB
}

// Blinn-Phong 光照：环境项 + 漫反射项 + 镜面项
Vec3f shade_point(const Vec3f& normal, const Vec3f& world_pos, const Vec3f& eye,
                  const Light& light, const Material& mat) {
    Vec3f n = normalize(normal);                     // 法线
    Vec3f l = normalize(light.pos - world_pos);      // 指向光源
    Vec3f v = normalize(eye - world_pos);            // 指向观察者

    float diff = std::max(0.0f, dot(n, l));          // 漫反射系数
    Vec3f h = normalize(l + v);                      // 半程向量（Blinn-Phong）
    float spec = std::pow(std::max(0.0f, dot(n, h)), mat.shininess);  // 镜面系数

    Vec3f ambient(mat.ka.x * light.color.x,          // 环境项：与方向无关
                  mat.ka.y * light.color.y,
                  mat.ka.z * light.color.z);
    Vec3f diffuse(mat.kd.x * diff * light.color.x,   // 漫反射项
                  mat.kd.y * diff * light.color.y,
                  mat.kd.z * diff * light.color.z);
    Vec3f specular(mat.ks.x * spec * light.color.x,  // 镜面项
                   mat.ks.y * spec * light.color.y,
                   mat.ks.z * spec * light.color.z);
    return ambient + diffuse + specular;             // 三项相加
}

}  // namespace

Renderer::Renderer(Image& img)
    : img_(img),
      zbuf_(static_cast<size_t>(img.width()) * img.height(),
            std::numeric_limits<float>::infinity()) {}   // 深度初值：无穷远

void Renderer::clear(unsigned bg) {
    img_.clear(bg);                                          // 清颜色
    std::fill(zbuf_.begin(), zbuf_.end(),
              std::numeric_limits<float>::infinity());       // 清深度
    drawn_ = 0;                                              // 重置统计
}

void Renderer::draw(const Model& model, const Mat4& model_mat, const Mat4& view,
                    const Mat4& proj, const Mat4& vp, const RenderOptions& opt) {
    for (const Triangle& tri : model.tris) {                 // 逐三角形
        Vec3f world[3];                                      // 世界坐标
        Vec3f normal[3];                                     // 世界法线
        Vec3f screen[3];                                     // 屏幕坐标
        Vec2f uv[3];                                         // 纹理坐标
        float invw[3];                                       // 1/w，供透视校正

        for (int i = 0; i < 3; ++i) {                        // 三个顶点各自变换
            world[i] = transform_point(model_mat, tri.v[i].pos);          // 模型 -> 世界
            normal[i] = normalize(transform_point(model_mat,              // 法线只受旋转影响
                                                  tri.v[i].normal));
            uv[i] = tri.v[i].uv;                             // UV 原样带上

            Vec3f cam = transform_point(view, world[i]);                  // 世界 -> 相机
            Vec4f clip = transform_vec4(proj, cam);                       // 相机 -> 裁剪空间（不除 w）
            float w = clip.w;                                // 透视除数：w = -z_cam
            if (std::abs(w) > 1e-8f) {                       // 正常情形
                invw[i] = 1.0f / w;                          // 保存 1/w
                screen[i] = transform_point(vp,              // 先做透视除法，再映射到屏幕
                                            Vec3f(clip.x / w, clip.y / w, clip.z / w));
            } else {                                         // w≈0：退化，避免除零
                invw[i] = 1.0f;
                screen[i] = transform_point(vp, Vec3f(clip.x, clip.y, clip.z));
            }
        }

        // 背面剔除：屏幕空间有向面积。视口已把 y 翻转，正面为负面积。
        if (opt.cull_backface) {
            float area = (screen[1].x - screen[0].x) * (screen[2].y - screen[0].y) -
                         (screen[2].x - screen[0].x) * (screen[1].y - screen[0].y);
            if (area >= 0.0f) continue;                      // 背向观察者：丢弃
        }

        raster_triangle(screen, world, normal, uv, invw, opt);   // 交给光栅化
        ++drawn_;                                            // 统计
    }
}

void Renderer::draw(const Model& model, const Mat4& model_mat, const Mat4& view,
                    const Mat4& proj, const Mat4& vp, ShadeModel shade,
                    const Light& light, const Material& material, bool cull) {
    RenderOptions opt;                                       // 旧调用点：组装默认选项
    opt.shade = shade;                                       // 指定着色模型
    opt.cull_backface = cull;                                // 指定是否剔除
    opt.light = light;                                       // 光源
    opt.material = material;                                 // 材质
    opt.eye_pos = light.pos;                                 // 旧行为：用光源位置当观察点
    draw(model, model_mat, view, proj, vp, opt);             // 转调新接口
}

void Renderer::raster_triangle(const Vec3f screen[3], const Vec3f world[3],
                               const Vec3f normal[3], const Vec2f uv[3],
                               const float invw[3], const RenderOptions& opt) {
    // 包围盒
    int min_x = static_cast<int>(std::min(std::min(screen[0].x, screen[1].x), screen[2].x));
    int max_x = static_cast<int>(std::max(std::max(screen[0].x, screen[1].x), screen[2].x));
    int min_y = static_cast<int>(std::min(std::min(screen[0].y, screen[1].y), screen[2].y));
    int max_y = static_cast<int>(std::max(std::max(screen[0].y, screen[1].y), screen[2].y));
    min_x = std::max(min_x, 0);                              // 裁到帧缓冲内
    min_y = std::max(min_y, 0);
    max_x = std::min(max_x, img_.width() - 1);
    max_y = std::min(max_y, img_.height() - 1);
    if (opt.clip_w > 0 && opt.clip_h > 0) {                  // 再裁到子图矩形内
        min_x = std::max(min_x, opt.clip_x);
        min_y = std::max(min_y, opt.clip_y);
        max_x = std::min(max_x, opt.clip_x + opt.clip_w - 1);
        max_y = std::min(max_y, opt.clip_y + opt.clip_h - 1);
    }
    if (min_x > max_x || min_y > max_y) return;              // 完全在屏幕外

    // 有向面积的两倍
    float area2 = (screen[1].x - screen[0].x) * (screen[2].y - screen[0].y) -
                  (screen[2].x - screen[0].x) * (screen[1].y - screen[0].y);
    if (std::abs(area2) < 1e-6f) return;                     // 退化三角形

    // ---- 三种着色模型的预计算 ----
    Vec3f face_normal = normalize(cross(world[1] - world[0], world[2] - world[0]));  // 面法线
    Vec3f flat_color;                                        // 均匀着色的常数颜色
    if (opt.shade == ShadeModel::Flat) {
        Vec3f centroid = (world[0] + world[1] + world[2]) * (1.0f / 3.0f);  // 重心
        flat_color = shade_point(face_normal, centroid, opt.eye_pos, opt.light, opt.material);
    }
    Vec3f vertex_color[3];                                   // Gouraud 的顶点颜色
    if (opt.shade == ShadeModel::Gouraud) {
        for (int i = 0; i < 3; ++i)
            vertex_color[i] = shade_point(normal[i], world[i], opt.eye_pos, opt.light, opt.material);
    }

    // ---- 凹凸映射需要的切空间（仅当挂了几何纹理时计算一次） ----
    // 由三角形的世界坐标与 UV 反解 T、B：e1、e2 是两条边，d1、d2 是 UV 差。
    // 解线性方程组 [e1 e2]^T * [T B]^T = [d1 d2]^T，det 是 2x2 行列式。
    Vec3f tang(1.0f, 0.0f, 0.0f), bitan(0.0f, 0.0f, 1.0f);   // 默认切空间（退化时用）
    if (opt.bump_map) {
        Vec3f e1 = world[1] - world[0];                      // 边 1
        Vec3f e2 = world[2] - world[0];                      // 边 2
        float d1u = uv[1].x - uv[0].x, d1v = uv[1].y - uv[0].y;   // UV 差 1
        float d2u = uv[2].x - uv[0].x, d2v = uv[2].y - uv[0].y;   // UV 差 2
        float det = d1u * d2v - d2u * d1v;                   // 2x2 行列式
        if (std::abs(det) > 1e-8f) {                         // 非退化才反解
            float r = 1.0f / det;
            tang = normalize((e1 * d2v - e2 * d1v) * r);     // T
            bitan = normalize((e2 * d1u - e1 * d2u) * r);    // B
        }
    }

    // ---- 逐像素光栅化 ----
    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            float px = x + 0.5f;                             // 像素中心
            float py = y + 0.5f;

            // 重心坐标（屏幕空间，未校正）
            float b0 = ((screen[1].x - px) * (screen[2].y - py) -
                        (screen[2].x - px) * (screen[1].y - py)) / area2;
            float b1 = ((screen[2].x - px) * (screen[0].y - py) -
                        (screen[0].x - px) * (screen[2].y - py)) / area2;
            float b2 = 1.0f - b0 - b1;                       // 第三个权重

            if (b0 < 0.0f || b1 < 0.0f || b2 < 0.0f) continue;  // 不在三角形内

            float z = b0 * screen[0].z + b1 * screen[1].z + b2 * screen[2].z;  // 插值深度
            size_t idx = static_cast<size_t>(y) * img_.width() + x;           // 缓冲下标
            if (z >= zbuf_[idx]) continue;                   // 深度测试：更远则丢弃
            zbuf_[idx] = z;                                  // 通过：写入新深度

            // ---- 透视校正权重 ----
            // 屏幕空间线性的是 b_i；而 b_i 与 1/w 成正比才是正确的属性权重。
            // 校正后 p_i = (b_i / w_i) / Σ(b_j / w_j)，三者之和仍为 1。
            float p0 = b0, p1 = b1, p2 = b2;                 // 默认：仿射（未校正）
            if (opt.perspective_correct) {
                float denom = b0 * invw[0] + b1 * invw[1] + b2 * invw[2];  // Σ b_i / w_i
                if (std::abs(denom) > 1e-12f) {              // 防止除零
                    p0 = b0 * invw[0] / denom;               // 校正后权重 0
                    p1 = b1 * invw[1] / denom;               // 校正后权重 1
                    p2 = b2 * invw[2] / denom;               // 校正后权重 2
                }
            }

            // ---- 着色 ----
            Vec3f color;
            if (opt.shade == ShadeModel::Flat) {
                color = flat_color;                          // 整面同色
            } else if (opt.shade == ShadeModel::Gouraud) {
                color = vertex_color[0] * p0 +                // 顶点颜色按权重插值
                        vertex_color[1] * p1 +
                        vertex_color[2] * p2;
            } else {
                Vec3f p = world[0] * p0 + world[1] * p1 + world[2] * p2;      // 插值世界位置
                Vec3f n = normalize(normal[0] * p0 + normal[1] * p1 + normal[2] * p2);  // 插值法线

                // 有纹理时先按校正后的 UV 采样
                float uu = 0.0f, vv = 0.0f;
                if (opt.color_map || opt.bump_map || opt.env_map) {
                    uu = uv[0].x * p0 + uv[1].x * p1 + uv[2].x * p2;  // 校正后的 u
                    vv = uv[0].y * p0 + uv[1].y * p1 + uv[2].y * p2;  // 校正后的 v
                }

                Material m = opt.material;                    // 拷贝一份，便于替换反照率
                if (opt.color_map) {                          // 颜色纹理：纹理色即反照率
                    m.kd = opt.color_map->sample_rgb(uu, vv);
                }

                if (opt.bump_map) {                           // 几何纹理：高度场梯度扰动法线
                    float du = 1.0f / static_cast<float>(opt.bump_map->w);  // 一个像素的 u 步长
                    float dv = 1.0f / static_cast<float>(opt.bump_map->h);  // 一个像素的 v 步长
                    float h0 = opt.bump_map->sample_height(uu, vv);         // 当前高度
                    float hu = opt.bump_map->sample_height(uu + du, vv);    // 沿 u 前进一格
                    float hv = opt.bump_map->sample_height(uu, vv + dv);    // 沿 v 前进一格
                    // 高度差 = 负的梯度；沿 T、B 方向叠加就能把平面法线掰弯
                    Vec3f pert = tang * ((h0 - hu) * opt.bump_strength) +   // T 方向扰动
                                 bitan * ((h0 - hv) * opt.bump_strength);   // B 方向扰动
                    n = normalize(n + pert);                  // 扰动后的法线
                }

                color = shade_point(n, p, opt.eye_pos, opt.light, m);  // 逐像素光照

                if (opt.env_map) {                            // 环境纹理：反射向量查图
                    Vec3f V = normalize(opt.eye_pos - p);     // 指向观察者
                    Vec3f R = normalize(n * (2.0f * dot(n, V)) - V);  // R = 2(N·V)N - V
                    color = color + sample_environment(*opt.env_map, R) * opt.env_strength;
                }
            }

            img_.set_pixel(x, y, to_rgb(color));             // 写入帧缓冲
        }
    }
}

}  // namespace cg
