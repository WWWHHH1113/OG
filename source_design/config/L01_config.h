#pragma once

// ============================================================================
//  L01_config.h —— 全局唯一参数源
//
//  工程铁律：
//    课程报告/ 下所有 .h / .cpp 禁止出现字面量魔法数字。
//    尺寸、颜色、精度、路径、采样数等一律在此定义，其它文件只能引用
//    cg::cfg::kXxx。改参数只改这一个文件。
//
//  为什么用头文件而不是 .ini / .yaml：
//    本工程只有 g++ 一条工具链，没有引入配置解析库。constexpr 常量可以在
//    编译期参与常量折叠（数组尺寸、循环上界都能直接吃），又不需要额外的
//    运行时解析代码，比外部配置文件更轻也更快。
// ============================================================================

namespace cg {
namespace cfg {

// ------------------------------------------------------------------ 实验编号
// 每做一次实验改这一处：产物目录名、文件名会自动跟着变（见 L04_path）。
// 命名规则由代码统一生成，禁止在业务代码里手写文件名。
inline constexpr int kExpNo = 1;

// ------------------------------------------------------------------ 画布
inline constexpr int kCanvasWidth  = 800;   // 帧缓冲宽度（像素）
inline constexpr int kCanvasHeight = 600;   // 帧缓冲高度（像素）

// ------------------------------------------------------------------ 颜色
// 统一用 0xRRGGBB，避免每个文件各自拆 r/g/b 三个数、也避免写错通道顺序。
inline constexpr unsigned kColorBackground = 0x000000;  // 背景：黑
inline constexpr unsigned kColorForeground = 0xFFFFFF;  // 前景：白
inline constexpr unsigned kColorRed        = 0xFF0000;
inline constexpr unsigned kColorGreen      = 0x00FF00;
inline constexpr unsigned kColorBlue       = 0x0000FF;
inline constexpr unsigned kColorCyan       = 0x00FFFF;  // 青
inline constexpr unsigned kColorYellow     = 0xFFFF00;  // 黄
inline constexpr unsigned kColorMagenta    = 0xFF00FF;  // 品红
inline constexpr unsigned kColorGuide      = 0x808080;  // 辅助线：灰
inline constexpr unsigned kColorDim        = 0x404040;  // 暗色：标记"被裁掉"的部分

// ------------------------------------------------------------------ 绘图
inline constexpr int    kPointSize      = 1;      // 像素点默认边长
inline constexpr double kAxisHalfLength = 200.0;  // 坐标轴半长（像素）

// 帧缓冲自检图案：四色方块 + 边框，用于验证三件事
//   ① 颜色通道顺序（BMP 内部是 BGR，写反了红蓝会互换）
//   ② 行方向（BMP 自下而上存储，缓冲区自上而下，写反了图会上下颠倒）
//   ③ 行对齐（24 位每行按 4 字节对齐，漏了填充会出现斜向撕裂）
inline constexpr int kSelfTestBorder = 4;   // 自检图边框宽度（像素）

// ------------------------------------------------------------------ 第 1 项：光栅化演示
// 演示图分成若干等大的格子并排摆放，每个格子画一种算法，便于对比。
inline constexpr int kCellWidth  = 400;   // 单个子图宽度（像素）
inline constexpr int kCellHeight = 300;   // 单个子图高度（像素）
inline constexpr int kCellGap    = 4;     // 子图之间的白色分隔线宽度

// 直线演示：两个端点（相对每个格子的左上角）
inline constexpr int kDemoLineX0 = 40;    // 起点 x
inline constexpr int kDemoLineY0 = 40;    // 起点 y
inline constexpr int kDemoLineX1 = 360;   // 终点 x
inline constexpr int kDemoLineY1 = 260;   // 终点 y

// 圆演示：同一圆心、三个半径，验证大圆小圆都闭合
inline constexpr int kDemoCircleCx      = 200;  // 圆心 x（相对格子）
inline constexpr int kDemoCircleCy      = 150;  // 圆心 y（相对格子）
inline constexpr int kDemoCircleRadius1 = 40;   // 小圆半径
inline constexpr int kDemoCircleRadius2 = 80;   // 中圆半径
inline constexpr int kDemoCircleRadius3 = 140;  // 大圆半径

// 三角形演示：三个顶点（相对格子）
inline constexpr int kDemoTriX[3] = {40, 360, 200};   // 三个顶点的 x
inline constexpr int kDemoTriY[3] = {260, 260, 40};   // 三个顶点的 y

// ------------------------------------------------------------------ 第 2、3 项：二维变换演示
// 演示用的基准图形是一个正方形，定义在【局部坐标】里、中心位于原点。
// 这样"绕原点旋转"就等于绕图形自身中心旋转，结果留在格子内，也符合教科书图示。
// 画到格子里时再由入口程序统一加上格子中心偏移。
inline constexpr int    kDemoSquareHalf = 60;    // 正方形半边长（局部坐标）
inline constexpr double kDemoTranslateX = 120.0; // 平移量 x
inline constexpr double kDemoTranslateY = 60.0;  // 平移量 y
inline constexpr double kDemoScaleX     = 1.6;   // 缩放系数 x
inline constexpr double kDemoScaleY     = 0.7;   // 缩放系数 y
inline constexpr double kDemoRotateDeg  = 45.0;  // 旋转角度（度）
inline constexpr double kDemoShearX     = 0.6;   // x 方向错切系数
inline constexpr double kDemoShearY     = 0.0;   // y 方向错切系数
// 复合变换的旋转中心，取局部坐标里偏离原点的一点，
// 这样"绕原点"与"绕任意点"的差别一眼可见。
inline constexpr double kDemoPivotX     = -120.0;
inline constexpr double kDemoPivotY     = -80.0;

// ------------------------------------------------------------------ 第 6 项：裁剪演示
inline constexpr int kClipWinX = 100;   // 裁剪窗口左上角 x
inline constexpr int kClipWinY = 60;    // 裁剪窗口左上角 y
inline constexpr int kClipWinW = 220;   // 裁剪窗口宽
inline constexpr int kClipWinH = 180;   // 裁剪窗口高
inline constexpr int kClipLineCount = 8;    // 参与裁剪的线段条数

// 八条测试线段，每条 {x0, y0, x1, y1}。刻意覆盖四种情形：
// 完全在内、完全在外、穿过一条边、穿过两条边。
inline constexpr int kClipLines[kClipLineCount][4] = {
    { 20,  20,  360, 280},   // 斜穿整个窗口
    { 20,  20,   80,  40},   // 完全在窗口外（左上角）
    { 150, 90,  260, 160},   // 完全在窗口内
    { 40,  150, 340, 150},   // 水平穿过左右两边
    { 200, 10,  200, 280},   // 垂直穿过上下两边
    { 10,  260, 380, 20 },   // 从左上到右下斜穿
    { 60,  30,  120, 30 },   // 完全在上方外部
    { 330, 200, 380, 270},   // 完全在右下方外部
};

// ------------------------------------------------------------------ 第 8–12 项：三维管线
inline constexpr float kFovDeg     = 60.0f;   // 透视投影的视场角（度）
inline constexpr float kNearPlane  = 0.1f;    // 近裁剪面距离
inline constexpr float kFarPlane   = 100.0f;  // 远裁剪面距离
inline constexpr float kEyePos[3]  = {0.0f, 0.0f, 4.0f};   // 默认相机位置
inline constexpr float kUpDir[3]   = {0.0f, 1.0f, 0.0f};   // 默认相机上方向

// 第 7 项：程序化模型参数
inline constexpr float kCubeHalf      = 0.7f;   // 立方体半边长
inline constexpr float kSphereRadius  = 1.0f;   // 球体半径
inline constexpr int   kSphereSlices  = 48;     // 球体经线数
inline constexpr int   kSphereStacks  = 32;     // 球体纬线数

// 第 9 项：投影演示
inline constexpr float kOrthoHalfExtent = 1.8f;  // 正交投影的半边长
inline constexpr float kDemoRotXDeg      = 20.0f; // 演示模型绕 x 轴旋转角
inline constexpr float kDemoRotYDeg      = 30.0f; // 演示模型绕 y 轴旋转角
inline constexpr int   kViewportDepth    = 255;   // 视口变换的深度范围

// 第 11、12 项：光照与材质
inline constexpr float kLightPos[3]    = {4.0f, 5.0f, 6.0f};        // 点光源位置
inline constexpr float kLightColor[3]  = {1.0f, 1.0f, 1.0f};        // 光源颜色
inline constexpr float kMaterialKa[3]  = {0.15f, 0.15f, 0.18f};     // 环境光系数
inline constexpr float kMaterialKd[3]  = {0.85f, 0.35f, 0.30f};     // 漫反射系数
inline constexpr float kMaterialKs[3]  = {0.95f, 0.95f, 0.95f};     // 镜面反射系数
inline constexpr float kShininess      = 48.0f;                     // 高光指数

// ------------------------------------------------------------------ 第 12 项：纹理映射演示
// 三张程序化纹理都是"算"出来的，不读外部图片：本工程只依赖 g++，
// 没有图像解码库，程序化生成既免依赖，又能保证每次运行结果完全一致。
inline constexpr int   kTexSize       = 256;   // 每张纹理的边长（像素）
inline constexpr int   kCheckerCells  = 4;     // 棋盘格每边的格数（无 mipmap 时取小值抑制摩尔纹）
inline constexpr int   kBumpStripes   = 16;    // 凹凸纹理的条纹数（沿 u 方向）
inline constexpr float kBumpStrength  = 1.10f; // 凹凸扰动强度：0 平坦，越大起伏越强
inline constexpr float kEnvStrength   = 0.85f; // 环境反射权重
inline constexpr float kTexPlaneHalf  = 3.0f;  // 演示平面半边长（世界坐标）
inline constexpr float kTexSphereEye[3] = {0.0f, 0.0f, 3.2f};  // 环境球专用观察点

// 演示相机：俯视一块向远处延伸的地面，透视形变最明显，
// "未校正 vs 校正"的棋盘格差异一眼可见。
inline constexpr float kTexCamEye[3]    = {0.0f, 1.9f, 3.4f};   // 观察点
inline constexpr float kTexCamCenter[3] = {0.0f, 0.0f, -0.8f};  // 注视点

// 凹凸演示用中性灰材质（纹理只扰动法线，颜色保持中性才看得清明暗）
inline constexpr float kTexBumpKd[3] = {0.78f, 0.78f, 0.80f};
// 环境映射演示用近黑漫反射，让反射色成为画面主体
inline constexpr float kTexEnvKd[3]  = {0.05f, 0.05f, 0.06f};

// ------------------------------------------------------------------ 路径
// 相对路径的基准是运行时的当前工作目录（应为本目录，即 课程报告/）。
inline constexpr const char* kOutputRoot  = "output";
inline constexpr const char* kImageSuffix = ".bmp";

}  // namespace cfg
}  // namespace cg
