// ============================================================================
//  01_render.cpp —— 程序入口（0x_ 命名约定：入口脚本）
//
//  当前覆盖任务书第 1、2、3、6、9、11、12 项，一次运行输出 9 张图：
//    第1项_直线三种算法    DDA / 中点 / Bresenham 并排
//    第1项_中点画圆        八分对称，三个半径
//    第1项_三角形填充      重心坐标法 / 扫描线法 并排
//    第2项_二维基本变换    平移 / 缩放 / 旋转 / 对称 / 错切
//    第3项_绕任意点旋转    绕原点 vs 绕任意点
//    第6项_直线裁剪        编码裁剪 / 梁友栋裁剪 并排
//    第9项_正投影与透视    正交 vs 透视 并排
//    第11项_三种着色       均匀 / 平滑 / Phong 并排
//    第12项_纹理映射       颜色(校正/未校正) / 凹凸 / 环境 四格
//
//  所有可调参数都在 config/L01_config.h；本文件不出现任何字面量尺寸。
//  编译：build.bat        运行：build.bat run（必须在本目录下运行）
// ============================================================================

#include <cmath>
#include <cstdio>
#include <vector>

#ifdef _WIN32
#include <windows.h>  // SetConsoleOutputCP：让控制台按 UTF-8 解码中文
#endif

#include "L01_config.h"
#include "L02_math.h"
#include "L03_image.h"
#include "L04_path.h"
#include "L05_raster.h"
#include "L06_clip.h"
#include "L07_model.h"
#include "L08_camera.h"
#include "L09_render.h"
#include "L10_texture.h"

namespace {

using namespace cg;

// ---------------------------------------------------------------- 布局辅助
// 演示图按网格排布：cols 列 × rows 行，格子之间留 kCellGap 像素的白缝。
int grid_width(int cols) {
    return cols * cfg::kCellWidth + (cols - 1) * cfg::kCellGap;   // 列数 * 格宽 + 缝宽
}

int grid_height(int rows) {
    return rows * cfg::kCellHeight + (rows - 1) * cfg::kCellGap;  // 行数 * 格高 + 缝宽
}

// 格子的左上角坐标
int cell_x(int col) { return col * (cfg::kCellWidth + cfg::kCellGap); }
int cell_y(int row) { return row * (cfg::kCellHeight + cfg::kCellGap); }

// 画格子之间的白色分隔条
void draw_separators(Image& img, int cols, int rows) {
    for (int c = 1; c < cols; ++c) {                              // 竖直缝
        img.fill_rect(cell_x(c) - cfg::kCellGap, 0,               // 缝的左下角 x
                      cfg::kCellGap, grid_height(rows),           // 缝宽、缝高
                      cfg::kColorForeground);                     // 白色
    }
    for (int r = 1; r < rows; ++r) {                              // 水平缝
        img.fill_rect(0, cell_y(r) - cfg::kCellGap,               // 缝的左上角
                      grid_width(cols), cfg::kCellGap,            // 缝宽、缝高
                      cfg::kColorForeground);                     // 白色
    }
}

// 统一落盘并打印结果
void save_image(const Image& img, const char* content) {
    std::filesystem::path p = path::experiment_file(content, cfg::kImageSuffix);  // 统一命名
    bool ok = img.save_bmp(p);                                                    // 写 BMP
    std::printf("[%s] %s\n", ok ? "OK  " : "FAIL", p.u8string().c_str());         // 打印路径
}

// 把局部坐标的多边形经矩阵变换后画到指定格子（线框）
void draw_shape(Image& img, const Vec2i* src, int n, const Mat4& mat,
                int ox, int oy, unsigned color) {
    std::vector<Vec2i> dst(n);                                    // 变换后的顶点
    for (int i = 0; i < n; ++i) {                                 // 逐顶点处理
        Vec3f p = transform_point(mat,                            // 用 4x4 矩阵变换
                                  Vec3f(static_cast<float>(src[i].x),
                                        static_cast<float>(src[i].y),
                                        0.0f));               // z 取 0：二维点
        dst[i] = Vec2i(static_cast<int>(std::lround(p.x)) + ox,   // 取整后加格子偏移 x
                       static_cast<int>(std::lround(p.y)) + oy);  // 取整后加格子偏移 y
    }
    raster::polygon_wireframe(img, dst.data(), n, color);         // 连线成闭合多边形
}

// ---------------------------------------------------------------- 第 1 项：直线
void demo_lines() {
    Image img(grid_width(3), grid_height(1));                     // 三个格子并排
    img.clear(cfg::kColorBackground);                             // 黑底

    for (int c = 0; c < 3; ++c) {                                 // 每个格子一种算法
        int ox = cell_x(c);                                       // 格子左上角 x
        int oy = cell_y(0);                                       // 格子左上角 y
        int x0 = ox + cfg::kDemoLineX0;                           // 起点 x
        int y0 = oy + cfg::kDemoLineY0;                           // 起点 y
        int x1 = ox + cfg::kDemoLineX1;                           // 终点 x
        int y1 = oy + cfg::kDemoLineY1;                           // 终点 y

        if (c == 0)      raster::line_dda(img, x0, y0, x1, y1, cfg::kColorRed);        // DDA
        else if (c == 1) raster::line_midpoint(img, x0, y0, x1, y1, cfg::kColorGreen); // 中点
        else             raster::line_bresenham(img, x0, y0, x1, y1, cfg::kColorBlue); // Bresenham
    }

    draw_separators(img, 3, 1);                                   // 画白色分隔条
    save_image(img, "第1项_直线三种算法");                         // 落盘
}

// ---------------------------------------------------------------- 第 1 项：圆
void demo_circle() {
    Image img(cfg::kCellWidth, cfg::kCellHeight);                 // 单个格子
    img.clear(cfg::kColorBackground);                             // 黑底

    raster::circle_midpoint(img, cfg::kDemoCircleCx, cfg::kDemoCircleCy,
                            cfg::kDemoCircleRadius1, cfg::kColorRed);      // 小圆：红
    raster::circle_midpoint(img, cfg::kDemoCircleCx, cfg::kDemoCircleCy,
                            cfg::kDemoCircleRadius2, cfg::kColorGreen);    // 中圆：绿
    raster::circle_midpoint(img, cfg::kDemoCircleCx, cfg::kDemoCircleCy,
                            cfg::kDemoCircleRadius3, cfg::kColorBlue);     // 大圆：蓝

    save_image(img, "第1项_中点画圆");                             // 落盘
}

// ---------------------------------------------------------------- 第 1 项：三角形
void demo_triangle() {
    Image img(grid_width(2), grid_height(1));                     // 两个格子并排
    img.clear(cfg::kColorBackground);                             // 黑底

    for (int c = 0; c < 2; ++c) {                                 // 每格一种填充算法
        int ox = cell_x(c);                                       // 格子偏移 x
        int oy = cell_y(0);                                       // 格子偏移 y

        Vec2i tri[3];                                             // 三个顶点
        for (int i = 0; i < 3; ++i) {                             // 逐顶点加偏移
            tri[i] = Vec2i(ox + cfg::kDemoTriX[i], oy + cfg::kDemoTriY[i]);
        }

        if (c == 0) raster::triangle_barycentric(img, tri, cfg::kColorCyan);  // 重心坐标法
        else        raster::triangle_scanline(img, tri, cfg::kColorYellow);   // 扫描线法
    }

    draw_separators(img, 2, 1);                                   // 分隔条
    save_image(img, "第1项_三角形填充");                           // 落盘
}

// ---------------------------------------------------------------- 第 2 项：基本变换
void demo_transforms() {
    Image img(grid_width(3), grid_height(2));                     // 3 列 2 行，共 6 格
    img.clear(cfg::kColorBackground);                             // 黑底

    const int h = cfg::kDemoSquareHalf;                           // 基准图形半边长
    // 用【不对称】的三角形作基准：正方形做关于 y 轴的对称后与自身重合，
    // 看不出效果；三角形一眼就能看出镜像方向。
    Vec2i shape[3] = {                                            // 局部坐标的基准三角形
        Vec2i(-h, -h),                                            // 左下角
        Vec2i( h, -h),                                            // 右下角
        Vec2i(-h,  h),                                            // 左上角
    };

    struct Item {                                                 // 一个格子 = 一个矩阵 + 一种颜色
        Mat4 mat;                                                 // 变换矩阵
        unsigned color;                                           // 线条颜色
    };

    Item items[6] = {                                             // 六种变换依次排开
        {Mat4::identity(), cfg::kColorForeground},                                    // 原图（白）
        {mat_translation(static_cast<float>(cfg::kDemoTranslateX),
                         static_cast<float>(cfg::kDemoTranslateY), 0.0f),
                         cfg::kColorGreen},                                           // 平移（绿）
        {mat_scale(static_cast<float>(cfg::kDemoScaleX),
                   static_cast<float>(cfg::kDemoScaleY), 1.0f),
                   cfg::kColorBlue},                                                  // 缩放（蓝）
        {mat_rotation_z(static_cast<float>(cfg::kDemoRotateDeg)),
              cfg::kColorRed},                                                        // 旋转（红）
        {mat_symmetry_y(), cfg::kColorYellow},                                        // 关于 y 轴对称（黄）
        {mat_shear(static_cast<float>(cfg::kDemoShearX),
                   static_cast<float>(cfg::kDemoShearY)),
                   cfg::kColorCyan},                                                  // 错切（青）
    };

    for (int i = 0; i < 6; ++i) {                                 // 逐个格子绘制
        int col = i % 3;                                          // 第几列
        int row = i / 3;                                          // 第几行
        int cx = cell_x(col) + cfg::kCellWidth / 2;               // 格子中心 x
        int cy = cell_y(row) + cfg::kCellHeight / 2;              // 格子中心 y
        draw_shape(img, shape, 3, items[i].mat, cx, cy, items[i].color);  // 变换后绘制
    }

    draw_separators(img, 3, 2);                                   // 分隔条
    save_image(img, "第2项_二维基本变换");                          // 落盘
}

// ---------------------------------------------------------------- 第 3 项：绕任意点
void demo_rotation_about() {
    Image img(grid_width(2), grid_height(1));                     // 两个格子并排
    img.clear(cfg::kColorBackground);                             // 黑底

    const int h = cfg::kDemoSquareHalf;                           // 基准图形半边长
    Vec2i shape[3] = {                                            // 局部坐标的基准三角形（不对称）
        Vec2i(-h, -h), Vec2i(h, -h), Vec2i(-h, h)
    };

    const float px = static_cast<float>(cfg::kDemoPivotX);        // 旋转中心 x
    const float py = static_cast<float>(cfg::kDemoPivotY);        // 旋转中心 y
    const float deg = static_cast<float>(cfg::kDemoRotateDeg);    // 旋转角度

    // ---- 左格：绕原点旋转 ----
    int cx0 = cell_x(0) + cfg::kCellWidth / 2;                    // 格子中心 x
    int cy0 = cell_y(0) + cfg::kCellHeight / 2;                   // 格子中心 y
    draw_shape(img, shape, 3, Mat4::identity(), cx0, cy0, cfg::kColorGuide);     // 原图（灰）
    draw_shape(img, shape, 3, mat_rotation_z(deg), cx0, cy0, cfg::kColorRed);    // 绕原点旋转 45°（红）

    // ---- 右格：绕任意点旋转 ----
    int cx1 = cell_x(1) + cfg::kCellWidth / 2;                    // 格子中心 x
    int cy1 = cell_y(1) + cfg::kCellHeight / 2;                   // 格子中心 y
    draw_shape(img, shape, 3, Mat4::identity(), cx1, cy1, cfg::kColorGuide);     // 原图（灰）
    draw_shape(img, shape, 3, mat_rotation_about(deg, px, py), cx1, cy1, cfg::kColorGreen);  // 绕任意点（绿）

    // 在右格里标出旋转中心：画一个小十字，说明"绕谁转"
    int mark_x = cx1 + static_cast<int>(px);                      // 旋转中心屏幕 x
    int mark_y = cy1 + static_cast<int>(py);                      // 旋转中心屏幕 y
    raster::line_bresenham(img, mark_x - cfg::kCellGap, mark_y,
                           mark_x + cfg::kCellGap, mark_y, cfg::kColorForeground);  // 横线
    raster::line_bresenham(img, mark_x, mark_y - cfg::kCellGap,
                           mark_x, mark_y + cfg::kCellGap, cfg::kColorForeground);  // 竖线

    draw_separators(img, 2, 1);                                   // 分隔条
    save_image(img, "第3项_绕任意点旋转");                          // 落盘
}

// ---------------------------------------------------------------- 第 6 项：裁剪
void demo_clip() {
    Image img(grid_width(3), grid_height(1));                     // 三个格子并排
    img.clear(cfg::kColorBackground);                             // 黑底

    const ClipRect win = {cfg::kClipWinX, cfg::kClipWinY,         // 裁剪窗口
                          cfg::kClipWinW, cfg::kClipWinH};

    // 三格分别是：原始（不裁剪） / 编码裁剪 / 梁友栋裁剪。
    // 两种算法结果必然一致，放在不同格子里才能各自看清。
    for (int c = 0; c < 3; ++c) {
        int ox = cell_x(c);                                       // 格子偏移 x
        int oy = cell_y(0);                                       // 格子偏移 y

        // 先把裁剪窗口的边框画出来，让人知道"被裁到哪里"
        Vec2i frame[4] = {
            Vec2i(ox + win.x,          oy + win.y),               // 左上
            Vec2i(ox + win.x + win.w,  oy + win.y),               // 右上
            Vec2i(ox + win.x + win.w,  oy + win.y + win.h),       // 右下
            Vec2i(ox + win.x,          oy + win.y + win.h),       // 左下
        };
        raster::polygon_wireframe(img, frame, 4, cfg::kColorForeground);  // 白色窗口框

        for (int i = 0; i < cfg::kClipLineCount; ++i) {           // 遍历测试线段
            int x0 = ox + cfg::kClipLines[i][0];                  // 起点 x
            int y0 = oy + cfg::kClipLines[i][1];                  // 起点 y
            int x1 = ox + cfg::kClipLines[i][2];                  // 终点 x
            int y1 = oy + cfg::kClipLines[i][3];                  // 终点 y

            if (c == 0) {                                         // 第一格：不裁剪，直接画
                raster::line_bresenham(img, x0, y0, x1, y1, cfg::kColorDim);   // 暗色
            } else if (c == 1) {                                  // 第二格：编码裁剪
                int a0 = x0, b0 = y0, a1 = x1, b1 = y1;           // 端点副本
                if (clip_cohen_sutherland(
                        ClipRect{win.x + ox, win.y + oy, win.w, win.h},
                        a0, b0, a1, b1)) {                        // 裁剪
                    raster::line_bresenham(img, a0, b0, a1, b1, cfg::kColorRed);   // 保留段：红
                }
            } else {                                              // 第三格：梁友栋裁剪
                int c0 = x0, d0 = y0, c1 = x1, d1 = y1;           // 端点副本
                if (clip_liang_barsky(
                        ClipRect{win.x + ox, win.y + oy, win.w, win.h},
                        c0, d0, c1, d1)) {                        // 裁剪
                    raster::line_bresenham(img, c0, d0, c1, d1, cfg::kColorGreen); // 保留段：绿
                }
            }
        }
    }

    draw_separators(img, 3, 1);                                   // 分隔条
    save_image(img, "第6项_直线裁剪");                             // 落盘
}

// ---------------------------------------------------------------- 第 9 项：正投影 vs 透视
void demo_projection() {
    Image img(grid_width(2), grid_height(1));                     // 两个格子
    img.clear(cfg::kColorBackground);                             // 黑底

    Model cube = Model::make_cube(cfg::kCubeHalf);                // 程序化立方体

    Camera cam;                                                   // 相机
    cam.eye = Vec3f(cfg::kEyePos[0], cfg::kEyePos[1], cfg::kEyePos[2]);  // 观察点
    cam.center = Vec3f(0.0f, 0.0f, 0.0f);                         // 注视原点
    cam.up = Vec3f(cfg::kUpDir[0], cfg::kUpDir[1], cfg::kUpDir[2]);      // 上方向

    Light light;                                                  // 点光源
    light.pos = Vec3f(cfg::kLightPos[0], cfg::kLightPos[1], cfg::kLightPos[2]);
    light.color = Vec3f(cfg::kLightColor[0], cfg::kLightColor[1], cfg::kLightColor[2]);

    Material mat;                                                 // 材质
    mat.ka = Vec3f(cfg::kMaterialKa[0], cfg::kMaterialKa[1], cfg::kMaterialKa[2]);
    mat.kd = Vec3f(cfg::kMaterialKd[0], cfg::kMaterialKd[1], cfg::kMaterialKd[2]);
    mat.ks = Vec3f(cfg::kMaterialKs[0], cfg::kMaterialKs[1], cfg::kMaterialKs[2]);
    mat.shininess = cfg::kShininess;

    Renderer renderer(img);                                       // 渲染器（自带深度缓冲）
    renderer.clear(cfg::kColorBackground);                        // 清屏

    const float aspect = static_cast<float>(cfg::kCellWidth) / cfg::kCellHeight;  // 宽高比
    Mat4 model_mat = mat_rotation_y(cfg::kDemoRotYDeg) * mat_rotation_x(cfg::kDemoRotXDeg);  // 摆个角度
    Mat4 view = mat_lookat(cam);                                  // 观察矩阵（第 8 项）

    for (int c = 0; c < 2; ++c) {                                 // 左：正交；右：透视
        int ox = cell_x(c);                                       // 格子偏移 x
        int oy = cell_y(0);                                       // 格子偏移 y
        Mat4 vp = mat_translation(static_cast<float>(ox),         // 先把视口平移到格子
                                  static_cast<float>(oy), 0.0f) *
                  mat_viewport(cfg::kCellWidth, cfg::kCellHeight,
                               cfg::kViewportDepth);              // 再映射到格子尺寸

        Mat4 proj = (c == 0)
            ? mat_ortho(-cfg::kOrthoHalfExtent, cfg::kOrthoHalfExtent,             // 正交：左右
                        -cfg::kOrthoHalfExtent / aspect, cfg::kOrthoHalfExtent / aspect,  // 上下
                        cfg::kNearPlane, cfg::kFarPlane)
            : mat_perspective(cfg::kFovDeg, aspect, cfg::kNearPlane, cfg::kFarPlane);    // 透视

        renderer.draw(cube, model_mat, view, proj, vp,            // 画立方体
                      ShadeModel::Phong, light, mat, true);       // Phong 着色 + 背面剔除
    }

    draw_separators(img, 2, 1);                                   // 分隔条
    save_image(img, "第9项_正投影与透视");                          // 落盘
}

// ---------------------------------------------------------------- 第 11 项：三种着色
void demo_shading() {
    Image img(grid_width(3), grid_height(1));                     // 三个格子
    img.clear(cfg::kColorBackground);                             // 黑底

    Model sphere = Model::make_sphere(cfg::kSphereRadius,         // 球体最能体现三者差异
                                      cfg::kSphereSlices, cfg::kSphereStacks);

    Camera cam;                                                   // 相机
    cam.eye = Vec3f(cfg::kEyePos[0], cfg::kEyePos[1], cfg::kEyePos[2]);
    cam.center = Vec3f(0.0f, 0.0f, 0.0f);
    cam.up = Vec3f(cfg::kUpDir[0], cfg::kUpDir[1], cfg::kUpDir[2]);

    Light light;                                                  // 点光源
    light.pos = Vec3f(cfg::kLightPos[0], cfg::kLightPos[1], cfg::kLightPos[2]);
    light.color = Vec3f(cfg::kLightColor[0], cfg::kLightColor[1], cfg::kLightColor[2]);

    Material mat;                                                 // 材质
    mat.ka = Vec3f(cfg::kMaterialKa[0], cfg::kMaterialKa[1], cfg::kMaterialKa[2]);
    mat.kd = Vec3f(cfg::kMaterialKd[0], cfg::kMaterialKd[1], cfg::kMaterialKd[2]);
    mat.ks = Vec3f(cfg::kMaterialKs[0], cfg::kMaterialKs[1], cfg::kMaterialKs[2]);
    mat.shininess = cfg::kShininess;

    Renderer renderer(img);                                       // 渲染器
    renderer.clear(cfg::kColorBackground);                        // 清屏

    const float aspect = static_cast<float>(cfg::kCellWidth) / cfg::kCellHeight;  // 宽高比
    Mat4 view = mat_lookat(cam);                                  // 观察矩阵
    Mat4 proj = mat_perspective(cfg::kFovDeg, aspect,             // 透视投影
                                cfg::kNearPlane, cfg::kFarPlane);

    const ShadeModel models[3] = {ShadeModel::Flat,               // 均匀着色
                                  ShadeModel::Gouraud,            // 平滑着色
                                  ShadeModel::Phong};             // Phong 着色

    for (int c = 0; c < 3; ++c) {                                 // 逐格渲染
        int ox = cell_x(c);                                       // 格子偏移
        int oy = cell_y(0);
        Mat4 vp = mat_translation(static_cast<float>(ox),         // 视口平移到格子
                                  static_cast<float>(oy), 0.0f) *
                  mat_viewport(cfg::kCellWidth, cfg::kCellHeight, cfg::kViewportDepth);

        renderer.draw(sphere, Mat4::identity(), view, proj, vp,   // 画球
                      models[c], light, mat, true);               // 指定着色模型
    }

    draw_separators(img, 3, 1);                                   // 分隔条
    save_image(img, "第11项_三种着色");                            // 落盘
}

// ---------------------------------------------------------------- 第 12 项：纹理映射
// 2×2 四格，一次覆盖任务书点名的三类纹理：
//   左上：颜色纹理 + 透视校正      右上：颜色纹理 + 未校正（仿射）
//   左下：几何纹理（凹凸映射）     右下：环境纹理（反射向量查图）
// 左上/右上这一对棋盘格，就是设计文档要求的"透视校正 vs 未校正"验收图。
void demo_texture() {
    Image img(grid_width(2), grid_height(2));                     // 2 列 2 行
    img.clear(cfg::kColorBackground);                             // 黑底

    // ---- 三张程序化纹理（颜色 / 几何 / 环境）----
    Texture checker = make_checker(cfg::kTexSize, cfg::kCheckerCells,
                                   cfg::kColorRed, cfg::kColorForeground);  // 红白棋盘
    Texture bump = make_bump_stripes(cfg::kTexSize, cfg::kBumpStripes);     // 灰度条纹高度场
    Texture env = make_environment(cfg::kTexSize);                          // 经纬环境图

    // ---- 两个模型 ----
    Model plane = Model::make_plane(cfg::kTexPlaneHalf);          // 斜置地面：透视形变明显
    Model sphere = Model::make_sphere(cfg::kSphereRadius,         // 球：环境反射最直观
                                      cfg::kSphereSlices, cfg::kSphereStacks);

    Camera cam;                                                   // 俯视地块的相机
    cam.eye = Vec3f(cfg::kTexCamEye[0], cfg::kTexCamEye[1], cfg::kTexCamEye[2]);
    cam.center = Vec3f(cfg::kTexCamCenter[0], cfg::kTexCamCenter[1], cfg::kTexCamCenter[2]);
    cam.up = Vec3f(cfg::kUpDir[0], cfg::kUpDir[1], cfg::kUpDir[2]);

    Light light;                                                  // 点光源
    light.pos = Vec3f(cfg::kLightPos[0], cfg::kLightPos[1], cfg::kLightPos[2]);
    light.color = Vec3f(cfg::kLightColor[0], cfg::kLightColor[1], cfg::kLightColor[2]);

    Material base;                                                // 基础材质
    base.ka = Vec3f(cfg::kMaterialKa[0], cfg::kMaterialKa[1], cfg::kMaterialKa[2]);
    base.kd = Vec3f(cfg::kMaterialKd[0], cfg::kMaterialKd[1], cfg::kMaterialKd[2]);
    base.ks = Vec3f(cfg::kMaterialKs[0], cfg::kMaterialKs[1], cfg::kMaterialKs[2]);
    base.shininess = cfg::kShininess;

    Renderer renderer(img);                                       // 渲染器
    renderer.clear(cfg::kColorBackground);                        // 清屏

    const float aspect = static_cast<float>(cfg::kCellWidth) / cfg::kCellHeight;  // 宽高比
    Mat4 view_plane = mat_lookat(cam);                            // 地面用的观察矩阵
    Mat4 proj = mat_perspective(cfg::kFovDeg, aspect,             // 透视投影
                                cfg::kNearPlane, cfg::kFarPlane);

    Camera cam_env = cam;                                         // 环境球专用相机
    cam_env.eye = Vec3f(cfg::kTexSphereEye[0], cfg::kTexSphereEye[1], cfg::kTexSphereEye[2]);
    cam_env.center = Vec3f(0.0f, 0.0f, 0.0f);                     // 正对原点
    Mat4 view_env = mat_lookat(cam_env);                          // 球的观察矩阵

    for (int i = 0; i < 4; ++i) {                                 // 四格逐一渲染
        int col = i % 2;                                          // 第几列
        int row = i / 2;                                          // 第几行
        int ox = cell_x(col);                                     // 格子左上角 x
        int oy = cell_y(row);                                     // 格子左上角 y
        Mat4 vp = mat_translation(static_cast<float>(ox),         // 视口平移到格子
                                  static_cast<float>(oy), 0.0f) *
                  mat_viewport(cfg::kCellWidth, cfg::kCellHeight,
                               cfg::kViewportDepth);

        RenderOptions opt;                                        // 每格独立的选项
        opt.light = light;                                        // 光源
        opt.material = base;                                      // 材质
        opt.eye_pos = cam.eye;                                    // 真实观察点（环境反射用）
        opt.cull_backface = false;                                // 地面是单面片，无需剔除
        opt.clip_x = ox;                                          // 栅格限制在本格内
        opt.clip_y = oy;
        opt.clip_w = cfg::kCellWidth;
        opt.clip_h = cfg::kCellHeight;

        const Model* model = &plane;                              // 默认画地面
        if (i == 0) {                                             // 左上：颜色纹理 + 透视校正
            opt.color_map = &checker;
            opt.perspective_correct = true;
        } else if (i == 1) {                                      // 右上：颜色纹理 + 未校正
            opt.color_map = &checker;
            opt.perspective_correct = false;                      // 关键对照：仿射插值
        } else if (i == 2) {                                      // 左下：几何纹理（凹凸）
            opt.material.kd = Vec3f(cfg::kTexBumpKd[0], cfg::kTexBumpKd[1], cfg::kTexBumpKd[2]);
            opt.bump_map = &bump;
            opt.bump_strength = cfg::kBumpStrength;
        } else {                                                  // 右下：环境纹理
            model = &sphere;                                      // 换成球
            opt.cull_backface = true;                             // 球体开剔除
            opt.eye_pos = cam_env.eye;                            // 反射用球相机位置
            opt.material.kd = Vec3f(cfg::kTexEnvKd[0], cfg::kTexEnvKd[1], cfg::kTexEnvKd[2]);
            opt.env_map = &env;
            opt.env_strength = cfg::kEnvStrength;
        }

        Mat4 view = (i == 3) ? view_env : view_plane;             // 选对应观察矩阵
        renderer.draw(*model, Mat4::identity(), view, proj, vp, opt);  // 绘制本格
    }

    draw_separators(img, 2, 2);                                   // 白色分隔条
    save_image(img, "第12项_纹理映射");                            // 落盘
}

}  // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);                                  // 控制台按 UTF-8 输出中文
#endif

    demo_lines();                                                 // 第 1 项：直线
    demo_circle();                                                // 第 1 项：圆
    demo_triangle();                                              // 第 1 项：三角形
    demo_transforms();                                            // 第 2 项：基本变换
    demo_rotation_about();                                        // 第 3 项：绕任意点
    demo_clip();                                                  // 第 6 项：裁剪
    demo_projection();                                            // 第 9 项：正投影 vs 透视
    demo_shading();                                               // 第 11 项：三种着色
    demo_texture();                                               // 第 12 项：纹理映射

    return 0;                                                     // 全部成功
}
