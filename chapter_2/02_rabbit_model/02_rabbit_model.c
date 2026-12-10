/*
 * 02_rabbit_model.c —— 用 GLUT / GLU 基本体拼一只 3D 兔子
 *
 * 学习目标：
 *   1. 用 gluSphere + glScale 组合出椭球，拼装复杂形体（建模的最小套路）
 *   2. 层级变换：耳朵相对头部、腿相对身体，用 glPushMatrix / glPopMatrix 隔离
 *   3. 光照 + 材质：GL_LIGHT0 主光 + GL_LIGHT1 补光 + GL_COLOR_MATERIAL
 *   4. 交互：鼠标拖拽环绕、滚轮缩放、键盘切换自动旋转 / 线框
 *
 * 编译（VS Code 打开本文件后按 Ctrl+Shift+B，等价命令）：
 *   gcc chapter_2/02_rabbit_model/02_rabbit_model.c -o .build/02_rabbit_model.exe -DFREEGLUT_STATIC
 *       -Ithird_party/freeglut/include third_party/freeglut/lib/libfreeglut.a
 *       -lopengl32 -lglu32 -lgdi32 -lwinmm -luser32 -std=c17 -Wall -Wextra -g -O0
 *
 * 也可以直接用系统里的 freeglut（本项目已装好）：
 *   gcc 02_rabbit_model.c -o 02_rabbit_model -lfreeglut -lopengl32 -lglu32
 *
 * 操作：
 *   左键拖拽 = 环绕旋转    滚轮 = 缩放          方向键 = 微调视角
 *   A = 自动旋转开关       W = 线框模式         R = 复位视角
 *   Q / ESC = 退出
 *
 * 建模思路（坐标系：y 向上，+z 朝前，1 单位 ≈ 一个兔头半径）：
 *   身体 → 尾巴 → 腿 → 头 → 口鼻 → 鼻子 → 眼睛 → 耳朵
 *   先画大块，再画小块；所有部件都基于椭球，只改三轴缩放比例。
 */

#include <GL/freeglut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>          /* 只为 SetConsoleOutputCP，freeglut 已定义 WIN32_LEAN_AND_MEAN */
#endif

#define PI 3.14159265358979f

/* MinGW 的 GL/gl.h 只暴露 GL 1.1，抗锯齿常量需自行补上（值来自 glext.h） */
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif

/* ------------------------------ 颜色 ------------------------------ */
static const GLfloat FUR[3]   = { 0.94f, 0.91f, 0.86f };  /* 毛色：暖白 */
static const GLfloat FUR_D[3] = { 0.86f, 0.82f, 0.76f };  /* 口鼻：略深 */
static const GLfloat PINK[3]  = { 1.00f, 0.62f, 0.70f };  /* 内耳 / 鼻子 */
static const GLfloat DARK[3]  = { 0.05f, 0.05f, 0.07f };  /* 眼珠 */
static const GLfloat WHITE[3] = { 1.00f, 1.00f, 1.00f };  /* 眼睛高光 */

/* ------------------------------ 状态 ------------------------------ */
static GLUquadric *quad;                 /* 复用的二次曲面对象 */
static float spin       = 0.0f;          /* 模型自转角（度） */
static float ear_phase  = 0.0f;          /* 耳朵摆动相位 */
static float cam_yaw    = 32.0f;         /* 相机水平角（度） */
static float cam_pitch  = 10.0f;         /* 相机俯仰角（度） */
static float cam_dist   = 8.0f;          /* 相机距离 */
static int   auto_rotate = 1;            /* 默认自动旋转 */
static int   wireframe   = 0;            /* 线框模式 */
static int   dragging    = 0;
static int   last_x = 0, last_y = 0;

/* ---------------------------- 基础绘制 ---------------------------- */

static void set_color(const GLfloat c[3])
{
    glColor3fv(c);
}

/*
 * 椭球：把单位球按三轴缩放。
 * 注意 init() 里开了 GL_NORMALIZE —— 非均匀缩放会拉歪法线，
 * 不归一化的话光照会发暗、发脏。
 */
static void ellipsoid(float x, float y, float z,
                      float rx, float ry, float rz)
{
    glPushMatrix();
        glTranslatef(x, y, z);
        glScalef(rx, ry, rz);
        gluSphere(quad, 1.0, 32, 24);   /* 半径 1，靠上面的缩放决定大小 */
    glPopMatrix();
}

/* ---------------------------- 兔子部件 ---------------------------- */

/* 一只耳朵：side = -1 左耳，+1 右耳 */
static void draw_ear(float side)
{
    /* 左右反相轻摆，像呼吸一样 */
    float wiggle = 2.5f * sinf(ear_phase) * side;

    glPushMatrix();
        /* 以头顶为基准点，耳朵从这里“长”出去 */
        glTranslatef(0.22f * side, 2.48f, 0.12f);
        glRotatef(-10.0f, 1.0f, 0.0f, 0.0f);                 /* 整体略向后仰 */
        glRotatef(12.0f * side + wiggle, 0.0f, 0.0f, 1.0f);  /* 向外张开 */

        set_color(FUR);
        ellipsoid(0.0f, 0.65f, 0.0f, 0.16f, 0.68f, 0.11f);   /* 外耳 */

        set_color(PINK);
        ellipsoid(0.0f, 0.62f, 0.06f, 0.10f, 0.52f, 0.07f);  /* 内耳（前移一点） */
    glPopMatrix();
}

/* 四条腿 + 脚掌 */
static void draw_legs(void)
{
    set_color(FUR);
    for (int s = -1; s <= 1; s += 2) {
        /* 前腿：短而直，撑在胸前 */
        ellipsoid(0.32f * s, 0.78f, 0.50f, 0.13f, 0.30f, 0.13f);
        ellipsoid(0.32f * s, 0.48f, 0.58f, 0.14f, 0.11f, 0.20f);  /* 前掌 */

        /* 后腿：粗壮，蹲坐姿态 */
        ellipsoid(0.58f * s, 0.50f, 0.02f, 0.28f, 0.33f, 0.40f);
        ellipsoid(0.58f * s, 0.18f, 0.28f, 0.20f, 0.13f, 0.32f);  /* 后脚 */
    }
}

/* 整只兔子：按“从大到小”的顺序画 */
static void draw_rabbit(void)
{
    /* ---- 身体与尾巴 ---- */
    set_color(FUR);
    ellipsoid(0.0f, 1.02f, 0.0f, 0.92f, 0.86f, 0.78f);     /* 身体 */
    ellipsoid(0.0f, 0.95f, -0.74f, 0.22f, 0.22f, 0.20f);   /* 尾巴 */

    draw_legs();

    /* ---- 头 ---- */
    ellipsoid(0.0f, 2.02f, 0.28f, 0.58f, 0.56f, 0.56f);

    /* ---- 口鼻 ---- */
    set_color(FUR_D);
    ellipsoid(0.0f, 1.86f, 0.72f, 0.30f, 0.24f, 0.30f);

    /* ---- 鼻子 ---- */
    set_color(PINK);
    ellipsoid(0.0f, 1.95f, 1.00f, 0.085f, 0.07f, 0.06f);

    /* ---- 眼睛（左右对称）---- */
    set_color(DARK);
    ellipsoid(-0.25f, 2.16f, 0.70f, 0.075f, 0.085f, 0.07f);
    ellipsoid( 0.25f, 2.16f, 0.70f, 0.075f, 0.085f, 0.07f);

    /* 高光：让眼睛“有神” */
    set_color(WHITE);
    ellipsoid(-0.285f, 2.19f, 0.765f, 0.025f, 0.025f, 0.025f);
    ellipsoid( 0.215f, 2.19f, 0.765f, 0.025f, 0.025f, 0.025f);

    /* ---- 耳朵 ---- */
    draw_ear(-1.0f);
    draw_ear( 1.0f);
}

/* ---------------------------- 渲染流程 ---------------------------- */

static void init(void)
{
    glClearColor(0.07f, 0.08f, 0.11f, 1.0f);   /* 深色背景，突出主体 */
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);                    /* 非均匀缩放后重新归一化法线 */
    glEnable(GL_MULTISAMPLE);
    glShadeModel(GL_SMOOTH);

    /* 让 glColor3f 直接决定材质的环境光 + 漫反射，省去逐部件设材质 */
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 24.0f);

    /* 主光：右上前方的暖白光 */
    GLfloat key_pos[] = { 4.0f, 6.0f, 6.0f, 1.0f };
    GLfloat key_dif[] = { 1.00f, 0.96f, 0.90f, 1.0f };
    GLfloat key_amb[] = { 0.20f, 0.20f, 0.22f, 1.0f };
    glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_POSITION, key_pos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, key_dif);
    glLightfv(GL_LIGHT0, GL_AMBIENT, key_amb);

    /* 补光：左后方的冷色弱光，勾出轮廓 */
    GLfloat fill_pos[] = { -5.0f, 3.0f, 2.0f, 1.0f };
    GLfloat fill_dif[] = { 0.35f, 0.42f, 0.55f, 1.0f };
    glEnable(GL_LIGHT1);
    glLightfv(GL_LIGHT1, GL_POSITION, fill_pos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, fill_dif);

    glEnable(GL_LIGHTING);

    /* 整个模型共用同一个 quadric，减少重复创建 */
    quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
}

static void reshape(int w, int h)
{
    if (h == 0) {
        h = 1;
    }
    glViewport(0, 0, w, h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)w / (double)h, 0.5, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

static void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* 相机：球坐标环绕，始终看向兔子胸口 (0, 1.30, 0) */
    float ry = cam_yaw   * PI / 180.0f;
    float rp = cam_pitch * PI / 180.0f;
    float ex = cam_dist * cosf(rp) * sinf(ry);
    float ey = cam_dist * sinf(rp) + 1.30f;
    float ez = cam_dist * cosf(rp) * cosf(ry);

    glLoadIdentity();
    gluLookAt(ex, ey, ez,
              0.0, 1.30, 0.0,
              0.0, 1.0, 0.0);

    /* 线框模式下关掉光照，否则线条几乎看不清 */
    if (wireframe) {
        glDisable(GL_LIGHTING);
    } else {
        glEnable(GL_LIGHTING);
    }
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);

    glPushMatrix();
        glRotatef(spin, 0.0f, 1.0f, 0.0f);   /* 模型自转，相机不动 */
        draw_rabbit();
    glPopMatrix();

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glutSwapBuffers();
}

static void idle(void)
{
    static int last = 0;
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = last ? (now - last) / 1000.0f : 0.0f;
    last = now;

    /* 切窗口回来时 dt 可能很大，限幅避免动画“跳帧” */
    if (dt > 0.1f) {
        dt = 0.1f;
    }

    if (auto_rotate) {
        spin += 18.0f * dt;          /* 每秒约 18°，慢速转 */
        if (spin >= 360.0f) {
            spin -= 360.0f;
        }
    }
    ear_phase += 2.6f * dt;

    glutPostRedisplay();
}

/* ---------------------------- 交互 ---------------------------- */

static void clamp_pitch(void)
{
    if (cam_pitch > 80.0f)  cam_pitch = 80.0f;
    if (cam_pitch < -30.0f) cam_pitch = -30.0f;
}

static void keyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;

    switch (key) {
    case 27:               /* ESC */
    case 'q':
    case 'Q':
        exit(0);
    case 'r':
    case 'R':
        cam_yaw = 32.0f;
        cam_pitch = 10.0f;
        cam_dist = 8.0f;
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
    default:
        break;
    }
    glutPostRedisplay();
}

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

static void mouse(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON) {
        dragging = (state == GLUT_DOWN);
        last_x = x;
        last_y = y;
    } else if (state == GLUT_DOWN && button == 3) {   /* 滚轮上：拉近 */
        cam_dist *= 0.92f;
    } else if (state == GLUT_DOWN && button == 4) {   /* 滚轮下：推远 */
        cam_dist *= 1.08f;
    }

    if (cam_dist < 3.0f)  cam_dist = 3.0f;
    if (cam_dist > 24.0f) cam_dist = 24.0f;

    glutPostRedisplay();
}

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

/* ------------------------------ 入口 ------------------------------ */

int main(int argc, char **argv)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   /* 让控制台中文提示不乱码 */
#endif

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_MULTISAMPLE);
    glutInitWindowSize(900, 700);
    glutInitWindowPosition(180, 100);
    glutCreateWindow("02 Rabbit Model - CG");

    init();
    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutIdleFunc(idle);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);

    printf("兔子模型：左键拖拽旋转 | 滚轮缩放 | 方向键微调\n");
    printf("  A 自动旋转   W 线框   R 复位   Q/ESC 退出\n");

    glutMainLoop();   /* 进入事件循环，不返回 */
    return 0;
}
