#pragma once

// ============================================================================
//  L07_model.h —— 三维模型的表示与读取（任务书第 7 项）
//
//  OBJ 解析器自行实现（tinyrenderer 的 model.h 只读 v/f，且我们的桩实现是假的），
//  这里补上法线与 UV，并把多边形面统一三角化，便于后面的光栅化与着色直接使用。
// ============================================================================

#include <filesystem>
#include <string>
#include <vector>

#include "L02_math.h"

namespace cg {

// 一个顶点携带的全部属性。按"面-顶点"组织（而不是共享顶点表），
// 原因是同一个位置在不同面上可能有不同法线（硬边），共享会丢失这种信息。
struct Vertex {
    Vec3f pos;      // 位置（物体坐标）
    Vec3f normal;   // 法线（单位向量）
    Vec2f uv;       // 纹理坐标
};

// 三角形：三项固定，便于光栅化时直接遍历。
struct Triangle {
    Vertex v[3];    // 三个顶点
};

// 模型：一串三角形。
struct Model {
    std::vector<Triangle> tris;   // 全部三角形

    // 从 .obj 文件读取。支持 v / vn / vt / f，f 支持 "a/b/c"、"a//c"、"a" 三种写法，
    // 也支持负数索引（相对当前列表末尾）。多边形面按扇形三角化。
    static Model load_obj(const std::filesystem::path& path);

    // 从内存中的 OBJ 文本解析（与 load_obj 共用同一套解析逻辑，便于测试）。
    static Model from_obj_text(const std::string& text);

    // 程序化生成立方体：边长 2*half，中心在原点。用于不依赖外部文件的自检。
    static Model make_cube(float half);

    // 程序化生成球体：半径 radius，经线 slices 条、纬线 stacks 条。
    // 球体是检验三种着色差异的标准模型（高光位置最能说明问题）。
    static Model make_sphere(float radius, int slices, int stacks);

    // 程序化生成水平地面：位于 y = 0 平面，x、z 范围均为 [-half, half]，
    // UV 铺满 [0,1]²，法线恒为 +y。刻意只拆成两个大三角形——
    // 透视校正演示需要单个三角形跨越很长的深度范围，细分越多误差越小、越看不出来。
    static Model make_plane(float half);
};

}  // namespace cg
