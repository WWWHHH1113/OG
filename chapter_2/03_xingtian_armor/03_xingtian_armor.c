/*
 * 03_xingtian_armor.c —— “刑天铠甲”风格硬表面机甲（科技感强化版）
 *
 * ============================ 造型依据 ============================
 * 参考公开资料整理：
 *   · 主色红，配银白装甲，整体强调科技感
 *   · 原型为《山海经》刑天：“以乳为目，以脐为口”
 *   · 头部与胸部有 X 形结构；战神形态下 X 结构展开
 *   · 战神形态肩甲由白转金，后脑出现剑状突起
 *   · 武器为火刑剑；擅长掌法，手甲带“天”字
 * 说明：以下是用基本体拼出的原创低模，不使用任何官方模型 / 贴图。
 *       完整的 Blender 高模 / 游戏低模 / 3D 打印方案见同目录
 *       《刑天铠甲建模方案.md》（含尺寸基准、分件清单、AI 提示词库）。
 *
 * ============================ 科技感来源 ============================
 *   1. 硬表面：装甲全部用有棱角的方板 / 六边形柱，不再用圆球堆
 *   2. 分层：每块甲片都有“底色 + 亮面 + 金属包边”三层
 *   3. 发光缝：胸口、护腕、护胫、头盔都嵌入自发光能量条
 *   4. 呼吸脉冲：核心与能量条的亮度随时间起伏（pulse）
 *   5. HUD 底座：旋转弧段 + 刻度环，像机甲展示台
 *   6. 战神形态：按 T 键，肩甲转金、胸口 X 结构向两侧展开、核心增亮
 *
 * ============================ 坐标系 ============================
 *   y = 0.00 脚底 / 底座      y = 0.16 靴子
 *   y = 0.50 小腿             y = 0.80 膝盖
 *   y = 1.10 大腿             y = 1.43 腰带
 *   y = 1.94 胸甲中心         y = 2.06 领口
 *   y = 2.30 头部中心         y = 2.55 头冠顶
 *   -x 左 / +x 右，面朝 +z，上方 +y；整体高约 2.7 单位。
 *
 * ============================ 编译运行 ============================
 *   .\build        只编译
 *   .\build run    编译并运行
 *
 * ============================ 操作 ============================
 *   左键拖拽 = 环绕旋转      滚轮 = 缩放        方向键 = 微调视角
 *   A = 自动旋转             W = 线框          T = 战神形态
 *   P = 暂停动画             F = 全屏          R = 复位
 *   Q / ESC = 退出
 */

#include <GL/freeglut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define PI 3.14159265358979f

#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif

/* ============================== 配色 ============================== */
static const GLfloat RED[3]      = { 0.72f, 0.08f, 0.07f };  /* 主装甲红 */
static const GLfloat RED_L[3]    = { 0.93f, 0.24f, 0.14f };  /* 受光面亮红 */
static const GLfloat RED_D[3]    = { 0.36f, 0.03f, 0.03f };  /* 暗部红 */
static const GLfloat SILVER[3]   = { 0.84f, 0.86f, 0.90f };  /* 银白装甲 */
static const GLfloat SILVER_D[3] = { 0.55f, 0.58f, 0.64f };  /* 银灰暗部 */
static const GLfloat GOLD[3]     = { 0.97f, 0.79f, 0.30f };  /* 金色边饰 */
static const GLfloat DARK[3]     = { 0.07f, 0.07f, 0.09f };  /* 内衬 / 关节 */
static const GLfloat GLOW[3]     = { 1.00f, 0.45f, 0.08f };  /* 能量橙 */

/* ============================== 状态 ============================== */
static GLUquadric *qs;                  /* 平滑法线：头盔、核心等曲面 */
static GLUquadric *qf;                  /* 平面法线：六边形柱等硬表面 */
static float spin       = 0.0f;         /* 模型自转角 */
static float breathe    = 0.0f;         /* 动画时间（秒） */
static float pulse      = 1.0f;         /* 发光脉冲系数 0~1 */
static float cam_yaw    = 26.0f;
static float cam_pitch  = 6.0f;
static float cam_dist   = 6.6f;
static int   auto_rotate = 1;
static int   wireframe   = 0;
static int   titan       = 0;           /* 0=普通形态，1=战神形态 */
static int   dragging    = 0;
static int   last_x = 0, last_y = 0;

/* ---------------- 可调参数（改这里就能调手感，不必翻代码） ---------------- */
#define CAM_YAW0      26.0f     /* 初始水平角 */
#define CAM_PITCH0     6.0f     /* 初始俯仰角 */
#define CAM_DIST0      6.6f     /* 初始距离 */
#define SPIN_SPEED    16.0f     /* 自动旋转：度/秒 */
#define PULSE_SPEED    3.0f     /* 发光脉冲：弧度/秒 */
#define FPS_WINDOW_MS 500       /* 标题栏 FPS 刷新间隔 */

/* ---------------- 运行状态 ---------------- */
static int   paused      = 0;   /* P 键暂停动画 */
static int   fullscreen  = 0;   /* F 键全屏 */
static int   win_x = 220, win_y = 60, win_w = 900, win_h = 800;
static int   frames = 0, fps = 0, fps_t0 = 0;

/* ============================ 材质工具 ============================ */

static void set_color(const GLfloat c[3])
{
    glColor3fv(c);
}

/* 金属：高光强、镜面锐利，银甲和红甲都适用 */
static void metal_material(void)
{
    GLfloat spec[] = { 0.95f, 0.96f, 1.00f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 96.0f);
}

/* 内衬：几乎不反光，和金属形成材质对比 */
static void matte_material(void)
{
    GLfloat spec[] = { 0.05f, 0.05f, 0.05f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 8.0f);
}

/* 自发光：能量核心 / 能量缝。画完必须复位为 0 */
static void set_emission(float r, float g, float b)
{
    GLfloat e[] = { r, g, b, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, e);
}

/* ============================ 基础几何 ============================ */

/*
 * 椭球（平滑）：中心 (x,y,z)，三轴半轴 (rx,ry,rz)。
 * 用于头盔、能量核心这类需要圆润表面的零件。
 */
static void ellipsoid(float x, float y, float z,
                      float rx, float ry, float rz)
{
    glPushMatrix();
        glTranslatef(x, y, z);
        glScalef(rx, ry, rz);
        gluSphere(qs, 1.0, 28, 20);
    glPopMatrix();
}

/*
 * 方块（硬表面）：装甲板、剑刃、腰带、能量缝都用它。
 * (x,y,z) 中心，(sx,sy,sz) 三边长度。
 */
static void box(float x, float y, float z,
                float sx, float sy, float sz)
{
    glPushMatrix();
        glTranslatef(x, y, z);
        glScalef(sx, sy, sz);
        glutSolidCube(1.0);
    glPopMatrix();
}

/*
 * 六边形柱：科技感的关键之一。
 *   r  外接圆半径；h 柱高；rotY 绕竖直轴的朝向
 * 用 qf（平面法线），六个侧面就是六块清晰的硬面，
 * 不会像平滑圆柱那样糊成一圈。
 * gluCylinder 默认沿 +z 生长，绕 x 转 -90° 后改为沿 +y 向上。
 */
static void hex_prism(float x, float y, float z,
                      float r, float h, float rotY)
{
    glPushMatrix();
        glTranslatef(x, y, z);
        glRotatef(rotY, 0.0f, 1.0f, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(qf, r, r, h, 6, 1);
    glPopMatrix();
}

/* 圆环：默认躺在 xy 平面、孔轴朝 +z */
static void ring(float x, float y, float z, float inner, float outer)
{
    glPushMatrix();
        glTranslatef(x, y, z);
        glutSolidTorus(inner, outer, 16, 32);
    glPopMatrix();
}

/*
 * 发光能量条：自发光 + 细长方块。
 * k 是脉冲系数（0~1 多一点），由全局 pulse 传入。
 * 画完立刻把 EMISSION 清零，避免污染后面的零件。
 */
static void glow_bar(float x, float y, float z,
                     float sx, float sy, float sz, float k)
{
    set_emission(1.00f * k, 0.32f * k, 0.04f * k);
    set_color(GLOW);
    box(x, y, z, sx, sy, sz);
    set_emission(0.0f, 0.0f, 0.0f);
}

/* ============================ HUD 底座 ============================ */

/*
 * 展示台：
 *   ① 深色台面 + 银色包边 + 台体侧面
 *   ② 12 个刻度块，围成一圈
 *   ③ 三段 45° 的发光弧，随时间反向旋转
 * 底座把角色“托”起来，同时提供科技感的 HUD 元素。
 */
static void draw_platform(void)
{
    /* ① 台面 */
    matte_material();
    set_color(DARK);
    glPushMatrix();
        glTranslatef(0.0f, -0.03f, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluDisk(qs, 0.0, 1.02, 48, 1);
    glPopMatrix();

    /* 银色包边 */
    metal_material();
    set_color(SILVER_D);
    glPushMatrix();
        glTranslatef(0.0f, -0.028f, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluDisk(qs, 1.02, 1.10, 48, 1);
    glPopMatrix();

    /* 台体侧面 */
    glPushMatrix();
        glTranslatef(0.0f, -0.14f, 0.0f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        set_color(DARK);
        gluCylinder(qs, 1.10, 1.10, 0.11, 48, 1);
    glPopMatrix();

    /* ② 12 个刻度块：每 30° 一个，沿切线方向摆放 */
    for (int i = 0; i < 12; i++) {
        float a = i * 30.0f * PI / 180.0f;
        float x = 0.93f * sinf(a);
        float z = 0.93f * cosf(a);
        glPushMatrix();
            glTranslatef(x, 0.012f, z);
            glRotatef(-i * 30.0f, 0.0f, 1.0f, 0.0f);
            glow_bar(0.0f, 0.0f, 0.0f, 0.018f, 0.008f, 0.070f, 0.55f);
        glPopMatrix();
    }

    /* ③ 三段发光弧：位置随 breathe 旋转，和模型自转方向相反 */
    set_emission(0.90f, 0.28f, 0.03f);
    set_color(GLOW);
    for (int i = 0; i < 3; i++) {
        glPushMatrix();
            glTranslatef(0.0f, 0.004f, 0.0f);
            glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
            glRotatef(breathe * 22.0f + i * 120.0f, 0.0f, 0.0f, 1.0f);
            gluPartialDisk(qs, 0.97, 1.02, 20, 1, 0.0, 45.0);
        glPopMatrix();
    }
    set_emission(0.0f, 0.0f, 0.0f);
}

/* ============================== 头部 ============================== */

/*
 * 头部结构：
 *   深色颈 → 红色头盔 → 银色面甲 → 深色面罩
 *   → 发光眼 → V 形眉甲 → X 形额饰 → 中央头冠
 *   → 侧天线 → 后脑剑状突起 → 两侧能量点
 * 头盔用平滑球体，面甲和饰条用方板，软硬对比出机甲感。
 */
static void draw_head(void)
{
    /* 颈 */
    matte_material();
    set_color(DARK);
    ellipsoid(0.0f, 2.10f, 0.0f, 0.075f, 0.09f, 0.075f);

    /* 头盔主体 */
    metal_material();
    set_color(RED);
    ellipsoid(0.0f, 2.30f, 0.0f, 0.17f, 0.19f, 0.17f);

    /* 银色面甲：略小于头盔，形成红色外盔包住银色面板 */
    set_color(SILVER);
    box(0.0f, 2.28f, 0.135f, 0.145f, 0.13f, 0.05f);

    /* 深色面罩：再向 +z 凸出，制造凹槽阴影 */
    matte_material();
    set_color(DARK);
    box(0.0f, 2.31f, 0.168f, 0.132f, 0.052f, 0.022f);

    /* 发光眼：脉冲亮度 */
    set_emission(0.95f * pulse, 0.30f * pulse, 0.03f * pulse);
    set_color(GLOW);
    ellipsoid(-0.045f, 2.31f, 0.181f, 0.027f, 0.013f, 0.012f);
    ellipsoid( 0.045f, 2.31f, 0.181f, 0.027f, 0.013f, 0.012f);
    set_emission(0.0f, 0.0f, 0.0f);

    /* V 形眉甲：两道金条向外下压，压住眼睛上方 */
    metal_material();
    set_color(GOLD);
    for (int i = -1; i <= 1; i += 2) {
        glPushMatrix();
            glTranslatef(0.045f * i, 2.365f, 0.168f);
            glRotatef(22.0f * i, 0.0f, 0.0f, 1.0f);
            box(0.0f, 0.0f, 0.0f, 0.105f, 0.018f, 0.015f);
        glPopMatrix();
    }

    /* X 形额饰：与胸口 X 结构呼应 */
    for (int i = -1; i <= 1; i += 2) {
        glPushMatrix();
            glTranslatef(0.0f, 2.415f, 0.145f);
            glRotatef(42.0f * i, 0.0f, 0.0f, 1.0f);
            box(0.0f, 0.0f, 0.0f, 0.15f, 0.016f, 0.014f);
        glPopMatrix();
    }

    /* 中央头冠：主色随机甲颜色，战神形态下镶金边更亮 */
    set_color(titan ? GOLD : RED_L);
    box(0.0f, 2.47f, 0.0f, 0.024f, 0.16f, 0.09f);
    set_color(GOLD);
    box(0.0f, 2.55f, 0.0f, 0.016f, 0.06f, 0.055f);

    /* 侧天线：向外 22°，向后 22° */
    for (int s = -1; s <= 1; s += 2) {
        glPushMatrix();
            glTranslatef(0.12f * s, 2.40f, -0.02f);
            glRotatef(-22.0f * s, 0.0f, 0.0f, 1.0f);
            glRotatef(22.0f, 1.0f, 0.0f, 0.0f);
            set_color(GOLD);
            box(0.0f, 0.09f, 0.0f, 0.016f, 0.18f, 0.035f);
        glPopMatrix();
    }

    /* 后脑剑状突起 */
    glPushMatrix();
        glTranslatef(0.0f, 2.38f, -0.15f);
        glRotatef(20.0f, 1.0f, 0.0f, 0.0f);
        set_color(SILVER);
        box(0.0f, 0.0f, 0.0f, 0.02f, 0.22f, 0.045f);
        set_color(RED);
        box(0.0f, 0.0f, 0.026f, 0.014f, 0.18f, 0.02f);
    glPopMatrix();

    /* 两侧能量点：小面积自发光，像传感器 */
    for (int s = -1; s <= 1; s += 2) {
        glow_bar(0.155f * s, 2.32f, 0.055f, 0.012f, 0.012f, 0.03f, pulse * 0.8f);
    }
}

/* ============================== 躯干 ============================== */

/*
 * 躯干分四层：
 *   ① 深色内衬（腰腹）
 *   ② 红色主胸甲 + 银白胸板
 *   ③ X 形结构（战神形态会向两侧滑开）
 *   ④ 能量核心 + 腰带 + 裙甲
 * X 形结构是这套装甲的识别符号，头部也做了同款。
 */
static void draw_torso(void)
{
    /* ① 内衬 */
    matte_material();
    set_color(DARK);
    ellipsoid(0.0f, 1.74f, 0.0f, 0.25f, 0.30f, 0.155f);

    /* 腹部横甲：三段，逐段收窄，中间嵌银色细条 */
    metal_material();
    for (int i = 0; i < 3; i++) {
        set_color(RED_D);
        box(0.0f, 1.60f - 0.085f * i, 0.135f,
            0.21f - 0.02f * i, 0.032f, 0.032f);
        set_color(SILVER_D);
        box(0.0f, 1.60f - 0.085f * i, 0.152f,
            0.18f - 0.02f * i, 0.006f, 0.006f);
    }

    /* ② 胸甲主体：方形硬壳，比椭球更有机械感 */
    set_color(RED);
    box(0.0f, 1.94f, 0.01f, 0.44f, 0.30f, 0.22f);

    /* 胸甲倒角：上下各压一条暗红，模拟装甲折边 */
    set_color(RED_D);
    box(0.0f, 2.085f, 0.01f, 0.44f, 0.025f, 0.22f);
    box(0.0f, 1.795f, 0.01f, 0.40f, 0.025f, 0.20f);

    /* 银白胸板：左右各一块，向外倾 8° */
    set_color(SILVER);
    for (int s = -1; s <= 1; s += 2) {
        glPushMatrix();
            glTranslatef(0.15f * s, 1.985f, 0.135f);
            glRotatef(-8.0f * s, 0.0f, 0.0f, 1.0f);
            box(0.0f, 0.0f, 0.0f, 0.175f, 0.135f, 0.045f);
        glPopMatrix();
    }

    /* 胸侧散热格栅：三条细银线 */
    for (int s = -1; s <= 1; s += 2) {
        for (int i = 0; i < 3; i++) {
            set_color(SILVER_D);
            box(0.215f * s, 1.90f + 0.045f * i, 0.10f,
                0.012f, 0.014f, 0.10f);
        }
    }

    /* ③ X 形结构：两根金条交叉；战神形态向两侧滑开 */
    float open = titan ? 1.0f : 0.0f;
    for (int i = -1; i <= 1; i += 2) {
        glPushMatrix();
            glTranslatef(0.0f, 1.94f, 0.185f);
            glRotatef(38.0f * i, 0.0f, 0.0f, 1.0f);
            /* 沿条自身方向外移，中心就裂开一道缝 */
            glTranslatef(0.0f, 0.045f * open, 0.018f * open);
            glRotatef(-10.0f * i * open, 0.0f, 0.0f, 1.0f);
            set_color(titan ? GOLD : SILVER);
            box(0.0f, 0.0f, 0.0f, 0.34f, 0.034f, 0.022f);
            /* X 条中央的发光缝 */
            glow_bar(0.0f, 0.0f, 0.014f, 0.28f, 0.010f, 0.008f, pulse);
        glPopMatrix();
    }

    /* ④ 能量核心：金环 + 发光球，战神形态更亮 */
    metal_material();
    set_color(GOLD);
    ring(0.0f, 1.86f, 0.205f, 0.020f, 0.085f);

    set_emission(1.0f * pulse, 0.34f * pulse, 0.04f * pulse);
    set_color(GLOW);
    ellipsoid(0.0f, 1.86f, 0.215f, 0.060f, 0.060f, 0.045f);
    set_emission(0.0f, 0.0f, 0.0f);

    /* 领口银环 */
    set_color(SILVER_D);
    glPushMatrix();
        glTranslatef(0.0f, 2.09f, 0.0f);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        glutSolidTorus(0.016f, 0.10f, 12, 24);
    glPopMatrix();

    /* 腰带 + 金扣 + 发光带 */
    matte_material();
    set_color(DARK);
    box(0.0f, 1.43f, 0.0f, 0.42f, 0.07f, 0.24f);
    metal_material();
    set_color(GOLD);
    box(0.0f, 1.43f, 0.13f, 0.08f, 0.075f, 0.02f);
    glow_bar(0.0f, 1.462f, 0.126f, 0.30f, 0.008f, 0.008f, pulse * 0.9f);

    /* 前裙甲 */
    set_color(RED);
    glPushMatrix();
        glTranslatef(0.0f, 1.28f, 0.135f);
        glRotatef(-12.0f, 1.0f, 0.0f, 0.0f);
        box(0.0f, 0.0f, 0.0f, 0.18f, 0.21f, 0.035f);
        glow_bar(0.0f, -0.02f, 0.022f, 0.10f, 0.05f, 0.006f, pulse * 0.7f);
    glPopMatrix();

    /* 侧裙甲：向外张开，底部金边 */
    for (int s = -1; s <= 1; s += 2) {
        glPushMatrix();
            glTranslatef(0.27f * s, 1.27f, 0.0f);
            glRotatef(14.0f * s, 0.0f, 0.0f, 1.0f);
            set_color(RED);
            box(0.0f, 0.0f, 0.0f, 0.035f, 0.21f, 0.16f);
            set_color(GOLD);
            box(0.0f, -0.10f, 0.0f, 0.04f, 0.02f, 0.16f);
        glPopMatrix();
    }

    /* 后裙甲 */
    set_color(RED_D);
    glPushMatrix();
        glTranslatef(0.0f, 1.27f, -0.14f);
        glRotatef(10.0f, 1.0f, 0.0f, 0.0f);
        box(0.0f, 0.0f, 0.0f, 0.18f, 0.20f, 0.03f);
    glPopMatrix();

    /* 背部：X 形散热鳍 + 两处推进口 */
    glPushMatrix();
        glTranslatef(0.0f, 1.92f, -0.135f);
        set_color(SILVER_D);
        for (int i = -1; i <= 1; i += 2) {
            glPushMatrix();
                glRotatef(34.0f * i, 0.0f, 0.0f, 1.0f);
                box(0.0f, 0.0f, 0.0f, 0.26f, 0.045f, 0.03f);
            glPopMatrix();
        }
    glPopMatrix();

    for (int s = -1; s <= 1; s += 2) {
        set_color(DARK);
        box(0.14f * s, 1.80f, -0.14f, 0.10f, 0.16f, 0.05f);
        glow_bar(0.14f * s, 1.80f, -0.168f, 0.06f, 0.10f, 0.008f, pulse * 0.8f);
    }
}

/* ============================== 手臂 ============================== */

/* 前置声明：draw_arm() 内部会调用 draw_hand()，而它的定义在后面 */
static void draw_hand(float side);

/*
 * 手臂从肩到手的层次：
 *   银白肩甲（战神形态转金）→ 红色下层 → 金色外缘
 *   → 六边形上臂（深色）→ 金色肘环
 *   → 六边形前臂（红色）+ 外侧银板 + 发光缝 → 手掌
 * 六边形柱让四肢有明显的棱线，是科技感的主要来源。
 */
static void draw_arm(float side)
{
    /* 肩甲主色：普通形态银白，战神形态金色 */
    metal_material();
    set_color(titan ? GOLD : SILVER);
    box(0.47f * side, 2.02f, 0.0f, 0.26f, 0.20f, 0.26f);

    /* 肩甲上盖：略小、略靠上，形成第二层 */
    set_color(titan ? GOLD : SILVER_D);
    box(0.47f * side, 2.12f, 0.0f, 0.20f, 0.06f, 0.20f);

    /* 下层红甲 */
    set_color(RED);
    box(0.55f * side, 1.92f, 0.0f, 0.18f, 0.12f, 0.22f);

    /* 金色外缘 */
    set_color(GOLD);
    box(0.665f * side, 2.02f, 0.0f, 0.035f, 0.17f, 0.20f);

    /* 肩甲发光缝 */
    glow_bar(0.665f * side, 2.02f, 0.105f, 0.012f, 0.14f, 0.008f, pulse);

    /* 上臂：六边形深色内衬 */
    matte_material();
    set_color(DARK);
    hex_prism(0.47f * side, 1.55f, 0.0f, 0.095f, 0.40f, 30.0f);

    /* 上臂护甲片 */
    metal_material();
    set_color(RED_D);
    box(0.47f * side, 1.75f, 0.085f, 0.14f, 0.22f, 0.04f);

    /* 金色肘环 */
    set_color(GOLD);
    hex_prism(0.48f * side, 1.545f, 0.0f, 0.105f, 0.05f, 30.0f);

    /* 前臂：六边形红甲 */
    set_color(RED);
    hex_prism(0.50f * side, 1.14f, 0.0f, 0.115f, 0.40f, 30.0f);

    /* 前臂外侧银板 */
    set_color(SILVER);
    box(0.585f * side, 1.36f, 0.0f, 0.028f, 0.30f, 0.115f);

    /* 前臂发光缝 */
    glow_bar(0.605f * side, 1.36f, 0.0f, 0.008f, 0.24f, 0.020f, pulse * 0.9f);

    /* 护腕金环 */
    set_color(GOLD);
    hex_prism(0.50f * side, 1.16f, 0.0f, 0.125f, 0.045f, 30.0f);

    draw_hand(side);
}

/* ---------------------------- 手掌 ---------------------------- */

/*
 * 手掌：对应“擅长掌法”的设定。
 *   掌体 + 四指 + 拇指 + 手背金色手甲 + 掌心能量点。
 * 手指从掌心下缘伸出，按 i 做扇形外张；
 * 拇指用 -0.058*side 自动镜像到靠身体的一侧。
 */
static void draw_hand(float side)
{
    glPushMatrix();
        glTranslatef(0.50f * side, 1.06f, 0.06f);

        /* 掌体 */
        matte_material();
        set_color(DARK);
        box(0.0f, 0.0f, 0.0f, 0.095f, 0.115f, 0.048f);

        /* 四指 */
        for (int i = 0; i < 4; i++) {
            float off = -0.033f + 0.022f * i;
            glPushMatrix();
                glTranslatef(off, -0.086f, 0.0f);
                glRotatef((float)(i * 2 - 3) * 2.5f, 0.0f, 0.0f, 1.0f);
                set_color(DARK);
                box(0.0f, 0.0f, 0.0f, 0.016f, 0.062f, 0.020f);
            glPopMatrix();
        }

        /* 拇指 */
        glPushMatrix();
            glTranslatef(-0.058f * side, -0.02f, 0.0f);
            glRotatef(-28.0f * side, 0.0f, 0.0f, 1.0f);
            box(0.0f, 0.0f, 0.0f, 0.018f, 0.052f, 0.020f);
        glPopMatrix();

        /* 手背金色手甲 */
        metal_material();
        set_color(GOLD);
        box(0.0f, 0.012f, -0.032f, 0.064f, 0.064f, 0.010f);

        /* 掌心能量点 */
        glow_bar(0.0f, 0.0f, 0.030f, 0.030f, 0.030f, 0.006f, pulse * 0.8f);

    glPopMatrix();
}

/* ============================== 腿 ============================== */

/*
 * 腿的层次：
 *   六边形大腿（深色）+ 前甲 + 外侧银缝
 *   → 方形膝甲（红 + 金边 + 发光点）
 *   → 六边形小腿（红）+ 前银板 + 竖向发光缝
 *   → 靴子 + 银鞋尖 + 后跟鳍
 * 大腿和小腿都用六边形柱，和手臂保持同一套机械语言。
 */
static void draw_leg(float side)
{
    /* 大腿：六边形深色内衬 */
    matte_material();
    set_color(DARK);
    hex_prism(0.19f * side, 0.86f, 0.0f, 0.13f, 0.46f, 30.0f);

    /* 大腿前甲 */
    metal_material();
    set_color(RED);
    box(0.19f * side, 1.12f, 0.105f, 0.16f, 0.28f, 0.045f);

    /* 大腿外侧银缝 */
    set_color(SILVER_D);
    box(0.30f * side, 1.12f, 0.0f, 0.018f, 0.26f, 0.10f);

    /* 膝甲：红甲 + 金边 */
    set_color(RED_L);
    box(0.19f * side, 0.81f, 0.075f, 0.16f, 0.10f, 0.10f);
    set_color(GOLD);
    box(0.19f * side, 0.755f, 0.075f, 0.17f, 0.025f, 0.11f);

    /* 膝盖发光点 */
    glow_bar(0.19f * side, 0.815f, 0.132f, 0.05f, 0.02f, 0.008f, pulse);

    /* 小腿：六边形红甲 */
    set_color(RED);
    hex_prism(0.18f * side, 0.24f, 0.0f, 0.14f, 0.44f, 30.0f);

    /* 小腿前银板 */
    set_color(SILVER);
    box(0.18f * side, 0.46f, 0.115f, 0.095f, 0.30f, 0.028f);

    /* 小腿竖向发光缝 */
    glow_bar(0.18f * side, 0.46f, 0.132f, 0.012f, 0.22f, 0.006f, pulse * 0.9f);

    /* 靴子 */
    matte_material();
    set_color(RED_D);
    box(0.18f * side, 0.11f, 0.09f, 0.20f, 0.20f, 0.30f);

    /* 银色鞋尖 */
    metal_material();
    set_color(SILVER);
    box(0.18f * side, 0.09f, 0.275f, 0.17f, 0.10f, 0.10f);

    /* 后跟鳍 */
    set_color(SILVER_D);
    box(0.18f * side, 0.16f, -0.08f, 0.08f, 0.14f, 0.06f);
}

/* ============================ 火刑剑 ============================ */

/*
 * 火刑剑：右手持握，剑身沿 +y 向上。
 *   剑柄 → 金色护手 → 红芯剑身 + 两侧银锋 → 发光刃线 → 剑尖
 * 刃线是细长自发光条，随脉冲闪烁，是整把剑的“科技感”来源。
 */
static void draw_sword(void)
{
    glPushMatrix();
        glTranslatef(0.50f, 1.06f, 0.06f);
        glRotatef(-6.0f, 0.0f, 0.0f, 1.0f);

        /* 剑柄 */
        matte_material();
        set_color(DARK);
        box(0.0f, 0.06f, 0.0f, 0.042f, 0.14f, 0.042f);

        /* 金色护手 */
        metal_material();
        set_color(GOLD);
        box(0.0f, 0.145f, 0.0f, 0.21f, 0.035f, 0.055f);

        /* 红色剑身 + 两侧银锋 */
        set_color(RED_L);
        box(0.0f, 0.48f, 0.0f, 0.075f, 0.64f, 0.022f);
        set_color(SILVER);
        box(-0.043f, 0.48f, 0.0f, 0.012f, 0.64f, 0.024f);
        box( 0.043f, 0.48f, 0.0f, 0.012f, 0.64f, 0.024f);

        /* 刃线：自发光 */
        glow_bar(0.0f, 0.48f, 0.014f, 0.012f, 0.60f, 0.006f, pulse);

        /* 剑尖 */
        set_color(SILVER);
        ellipsoid(0.0f, 0.84f, 0.0f, 0.038f, 0.10f, 0.012f);

        /* 剑首发光点 */
        glow_bar(0.0f, -0.02f, 0.0f, 0.03f, 0.02f, 0.03f, pulse * 0.8f);
    glPopMatrix();
}

/* ============================== 整体 ============================== */

static void draw_model(void)
{
    /* 呼吸浮动：幅度很小，避免看起来在抖 */
    float bob = 0.010f * sinf(breathe);

    glPushMatrix();
        glTranslatef(0.0f, bob, 0.0f);

        draw_platform();
        draw_torso();
        draw_head();

        for (int s = -1; s <= 1; s += 2) {
            draw_arm((float)s);
            draw_leg((float)s);
        }

        draw_sword();
    glPopMatrix();
}

/* ============================ 动态特效 ============================ */

/*
 * 胸口能量环：绕 z 轴缓慢自转，环上带 3 个刻度块。
 * 它不在 draw_torso() 里，因为要独立于模型做旋转动画。
 */
static void draw_energy_ring(void)
{
    glPushMatrix();
        glTranslatef(0.0f, 1.86f, 0.225f);
        glRotatef(breathe * 110.0f, 0.0f, 0.0f, 1.0f);

        set_emission(1.00f * pulse, 0.34f * pulse, 0.04f * pulse);
        set_color(GLOW);
        glutSolidTorus(0.005f, 0.105f, 8, 48);

        /* 环上三个刻度块 */
        for (int i = 0; i < 3; i++) {
            glPushMatrix();
                glRotatef(i * 120.0f, 0.0f, 0.0f, 1.0f);
                box(0.0f, 0.105f, 0.0f, 0.018f, 0.022f, 0.010f);
            glPopMatrix();
        }
        set_emission(0.0f, 0.0f, 0.0f);
    glPopMatrix();
}

/*
 * 环绕粒子：6 个发光小点绕角色螺旋上升。
 * 位置由 breathe 驱动，不占用模型矩阵，所以不会跟着自转。
 */
static void draw_sparks(void)
{
    set_emission(1.00f * pulse, 0.38f * pulse, 0.05f * pulse);
    set_color(GLOW);

    for (int i = 0; i < 6; i++) {
        float a = breathe * 35.0f + i * 60.0f;
        float r = 0.95f + 0.05f * sinf(breathe * 1.7f + i);
        float x = r * cosf(a * PI / 180.0f);
        float z = r * sinf(a * PI / 180.0f);
        float y = 0.55f + 0.55f * (0.5f + 0.5f * sinf(breathe * 1.3f + i * 1.1f));
        ellipsoid(x, y, z, 0.014f, 0.014f, 0.014f);
    }
    set_emission(0.0f, 0.0f, 0.0f);
}

/* ============================ 渲染流程 ============================ */

/*
 * 刷新窗口标题：显示实时 FPS 与当前形态。
 * 只在 idle 里每 500 ms 调用一次，避免每帧拼接字符串。
 */
static void update_title(void)
{
    char buf[128];
    snprintf(buf, sizeof(buf),
             "03 Xingtian Armor - CG | %d FPS | %s",
             fps, titan ? "TITAN" : "NORMAL");
    glutSetWindowTitle(buf);
}

#ifdef _WIN32
/*
 * 开启垂直同步：把帧率锁到显示器刷新率（常见 60/144 Hz）。
 * 好处：① 不再无意义地跑 160+ FPS，降低 GPU 占用与发热；
 *       ② 消除双缓冲交换时的画面撕裂。
 * 通过 WGL 扩展获取函数指针，驱动不支持时静默跳过，不影响运行。
 */
typedef BOOL (WINAPI *PFN_wglSwapIntervalEXT)(int);

static void enable_vsync(void)
{
    /* 用 union 在 PROC 与函数指针之间转换，避免 -Wcast-function-type 警告 */
    union {
        PROC raw;
        PFN_wglSwapIntervalEXT fn;
    } u;

    u.raw = wglGetProcAddress("wglSwapIntervalEXT");
    if (u.fn) {
        u.fn(1);
    }
}
#endif

/* 退出前释放 GLU 对象，避免驱动层资源泄漏 */
static void cleanup(void)
{
    if (qs) {
        gluDeleteQuadric(qs);
        qs = NULL;
    }
    if (qf) {
        gluDeleteQuadric(qf);
        qf = NULL;
    }
}

/*
 * 初始化：GL 状态、材质默认值、三盏灯、两个 quadric。
 *   qs → GLU_SMOOTH，用于头盔 / 核心等曲面
 *   qf → GLU_FLAT，用于六边形柱等硬表面
 */
static void init(void)
{
    glClearColor(0.035f, 0.04f, 0.06f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);      /* 非均匀缩放后修正法线 */
    glEnable(GL_MULTISAMPLE);
    glShadeModel(GL_SMOOTH);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    matte_material();

    /* 主光：右前上方暖白 */
    GLfloat key_pos[] = { 4.0f, 7.0f, 6.0f, 1.0f };
    GLfloat key_dif[] = { 1.00f, 0.95f, 0.88f, 1.0f };
    GLfloat key_amb[] = { 0.12f, 0.12f, 0.15f, 1.0f };
    glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_POSITION, key_pos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, key_dif);
    glLightfv(GL_LIGHT0, GL_AMBIENT, key_amb);

    /* 补光：左后冷色，勾银甲轮廓 */
    GLfloat fill_pos[] = { -5.0f, 4.0f, 3.0f, 1.0f };
    GLfloat fill_dif[] = { 0.28f, 0.40f, 0.65f, 1.0f };
    glEnable(GL_LIGHT1);
    glLightfv(GL_LIGHT1, GL_POSITION, fill_pos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, fill_dif);

    /* 轮廓光：正后方红光，强化火属性 */
    GLfloat rim_pos[] = { 0.0f, 3.0f, -6.0f, 1.0f };
    GLfloat rim_dif[] = { 0.65f, 0.10f, 0.06f, 1.0f };
    glEnable(GL_LIGHT2);
    glLightfv(GL_LIGHT2, GL_POSITION, rim_pos);
    glLightfv(GL_LIGHT2, GL_DIFFUSE, rim_dif);

    glEnable(GL_LIGHTING);

    qs = gluNewQuadric();
    gluQuadricNormals(qs, GLU_SMOOTH);

    qf = gluNewQuadric();
    gluQuadricNormals(qf, GLU_FLAT);
}

static void reshape(int w, int h)
{
    if (h == 0) {
        h = 1;
    }
    glViewport(0, 0, w, h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(42.0, (double)w / (double)h, 0.5, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

/*
 * 每帧：
 *   清屏 → 球坐标摆相机 → 按线框开关设置光照/多边形模式
 *   → 模型绕 y 轴自转 → 画角色 → 交换缓冲。
 * 相机公式：
 *   ex = d·cos(pitch)·sin(yaw)
 *   ey = d·sin(pitch) + 1.40
 *   ez = d·cos(pitch)·cos(yaw)
 */
static void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float ry = cam_yaw   * PI / 180.0f;
    float rp = cam_pitch * PI / 180.0f;
    float ex = cam_dist * cosf(rp) * sinf(ry);
    float ey = cam_dist * sinf(rp) + 1.40f;
    float ez = cam_dist * cosf(rp) * cosf(ry);

    glLoadIdentity();
    gluLookAt(ex, ey, ez,
              0.0, 1.40, 0.0,
              0.0, 1.0, 0.0);

    if (wireframe) {
        glDisable(GL_LIGHTING);
    } else {
        glEnable(GL_LIGHTING);
    }
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);

    glPushMatrix();
        glRotatef(spin, 0.0f, 1.0f, 0.0f);
        draw_model();
        /* 能量环跟随模型一起转，但自身还有一层独立旋转 */
        draw_energy_ring();
    glPopMatrix();

    /* 粒子在世界坐标里，不跟模型自转 */
    draw_sparks();

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glutSwapBuffers();
}

/*
 * 动画：
 *   spin   —— 自动旋转
 *   breathe—— 时间轴，驱动底座弧段旋转与呼吸浮动
 *   pulse  —— 发光脉冲，0.55~1.0 之间正弦变化
 */
static void idle(void)
{
    static int last = 0;
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = last ? (now - last) / 1000.0f : 0.0f;
    last = now;

    /* 切窗口回来时 dt 会很大，限幅避免动画跳帧 */
    if (dt > 0.1f) {
        dt = 0.1f;
    }

    /* P 键暂停：冻结自转、呼吸、脉冲，但仍继续渲染与统计 FPS */
    if (!paused) {
        if (auto_rotate) {
            spin += SPIN_SPEED * dt;
            if (spin >= 360.0f) {
                spin -= 360.0f;
            }
        }
        breathe += dt;
        pulse = 0.55f + 0.45f * (0.5f + 0.5f * sinf(breathe * PULSE_SPEED));
    }

    /* FPS 统计：每 500 ms 结算一次并刷新标题 */
    frames++;
    if (now - fps_t0 >= FPS_WINDOW_MS) {
        fps = frames * 1000 / (now - fps_t0);
        frames = 0;
        fps_t0 = now;
        update_title();
    }

    glutPostRedisplay();
}

/* ============================== 交互 ============================== */

static void clamp_pitch(void)
{
    if (cam_pitch > 80.0f)  cam_pitch = 80.0f;
    if (cam_pitch < -25.0f) cam_pitch = -25.0f;
}

/*
 * 普通按键：
 *   Q / ESC 退出；R 复位；A 自动旋转；W 线框；T 战神形态。
 */
static void keyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;

    switch (key) {
    case 27:
    case 'q':
    case 'Q':
        exit(0);
    case 'r':
    case 'R':
        cam_yaw = CAM_YAW0;
        cam_pitch = CAM_PITCH0;
        cam_dist = CAM_DIST0;
        spin = 0.0f;
        break;
    case 'a':
    case 'A':
        auto_rotate = !auto_rotate;
        break;
    case 'w':
    case 'W':
        wireframe = !wireframe;
        break;
    case 't':
    case 'T':
        /* 战神形态：肩甲转金、胸口 X 结构展开、核心增亮 */
        titan = !titan;
        update_title();
        break;
    case 'p':
    case 'P':
        /* 暂停 / 继续动画，方便截图或观察细节 */
        paused = !paused;
        break;
    case 'f':
    case 'F':
        /* 全屏切换：先记住窗口位置和尺寸，退出全屏时还原 */
        fullscreen = !fullscreen;
        if (fullscreen) {
            win_x = glutGet(GLUT_WINDOW_X);
            win_y = glutGet(GLUT_WINDOW_Y);
            win_w = glutGet(GLUT_WINDOW_WIDTH);
            win_h = glutGet(GLUT_WINDOW_HEIGHT);
            glutFullScreen();
        } else {
            glutReshapeWindow(win_w, win_h);
            glutPositionWindow(win_x, win_y);
        }
        break;
    default:
        break;
    }
    glutPostRedisplay();
}

/* 方向键：微调相机水平角 / 俯仰角 */
static void special(int key, int x, int y)
{
    (void)x;
    (void)y;

    switch (key) {
    case GLUT_KEY_LEFT:  cam_yaw   -= 5.0f; break;
    case GLUT_KEY_RIGHT: cam_yaw   += 5.0f; break;
    case GLUT_KEY_UP:    cam_pitch += 4.0f; break;
    case GLUT_KEY_DOWN:  cam_pitch -= 4.0f; break;
    default: break;
    }
    clamp_pitch();
    glutPostRedisplay();
}

/*
 * 鼠标：
 *   左键拖拽 → 改 yaw / pitch；
 *   滚轮（button 3/4）→ 距离乘 0.92 / 1.08；
 *   最后把距离限制在 [3.2, 20]。
 */
static void mouse(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON) {
        dragging = (state == GLUT_DOWN);
        last_x = x;
        last_y = y;
    } else if (state == GLUT_DOWN && button == 3) {
        cam_dist *= 0.92f;
    } else if (state == GLUT_DOWN && button == 4) {
        cam_dist *= 1.08f;
    }

    if (cam_dist < 3.2f)  cam_dist = 3.2f;
    if (cam_dist > 20.0f) cam_dist = 20.0f;

    glutPostRedisplay();
}

/* 拖拽灵敏度：0.4 / 0.3 度每像素 */
static void motion(int x, int y)
{
    if (!dragging) {
        return;
    }
    cam_yaw   += (float)(x - last_x) * 0.4f;
    cam_pitch += (float)(y - last_y) * 0.3f;
    last_x = x;
    last_y = y;

    clamp_pitch();
    glutPostRedisplay();
}

/* ============================== 入口 ============================== */

int main(int argc, char **argv)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_MULTISAMPLE);
    glutInitWindowSize(900, 800);
    glutInitWindowPosition(220, 60);
    glutCreateWindow("03 Xingtian Armor - CG");

#ifdef _WIN32
    enable_vsync();               /* 有 GL 上下文后才能设置 */
#endif

    init();
    atexit(cleanup);              /* 正常退出时释放 GLU 资源 */

    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutIdleFunc(idle);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);

    fps_t0 = glutGet(GLUT_ELAPSED_TIME);
    update_title();

    printf("刑天铠甲风格机甲（科技感版）\n");
    printf("  左键拖拽旋转 | 滚轮缩放 | 方向键微调\n");
    printf("  T 战神形态 | A 自动旋转 | W 线框 | R 复位 | P 暂停 | F 全屏 | Q 退出\n");

    glutMainLoop();
    return 0;
}
