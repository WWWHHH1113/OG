/*
 * 01_hello_triangle.c —— 第一个 OpenGL 程序：旋转的彩色三角形
 *
 * 学习目标：
 *   1. freeglut 的最小骨架：init / reshape / display / idle / main
 *   2. 双缓冲 + 深度测试 + 透视投影的固定管线写法
 *   3. 用 idle 回调驱动动画（angle 每帧递增）
 *
 * 编译（VS Code 里按 Ctrl+Shift+B 即可，等价命令）：
 *   gcc chapter_2/01_hello_triangle/01_hello_triangle.c -o .build/01_hello_triangle.exe -DFREEGLUT_STATIC
 *       -Ithird_party/freeglut/include third_party/freeglut/lib/libfreeglut.a
 *       -lopengl32 -lglu32 -lgdi32 -lwinmm -luser32 -std=c17 -Wall -Wextra -g -O0
 *
 * 也可以直接用系统里的 freeglut（本项目已装好）：
 *   gcc 01_hello_triangle.c -o 01_hello_triangle -lfreeglut -lopengl32 -lglu32
 *
 * 运行：任务「运行：编译并运行当前 C 文件」，或本目录下 `build run`
 */

#include <GL/freeglut.h>

static float angle = 0.0f;   /* 当前旋转角度（度） */

/* 只执行一次的初始化 */
static void init(void)
{
    glClearColor(0.08f, 0.09f, 0.12f, 1.0f);  /* 深灰背景 */
    glEnable(GL_DEPTH_TEST);                  /* 开启深度测试，后面画 3D 物体必需 */
}

/* 窗口尺寸变化时由 freeglut 回调：重建投影矩阵 */
static void reshape(int w, int h)
{
    if (h == 0) {
        h = 1;                                /* 防止除零 */
    }
    glViewport(0, 0, w, h);

    glMatrixMode(GL_PROJECTION);              /* 之后修改的是投影矩阵 */
    glLoadIdentity();
    /* 视角 45°，宽高比 w/h，近裁剪面 0.1，远裁剪面 100 */
    gluPerspective(45.0, (double)w / (double)h, 0.1, 100.0);

    glMatrixMode(GL_MODELVIEW);               /* 切回模型视图矩阵 */
}

/* 每一帧：清屏 → 设置相机 → 画三角形 → 交换缓冲 */
static void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glLoadIdentity();
    gluLookAt(0.0, 0.0, 4.0,     /* 相机位置 */
              0.0, 0.0, 0.0,     /* 看向原点 */
              0.0, 1.0, 0.0);    /* 上方向 +y */
    glRotatef(angle, 0.0f, 1.0f, 0.0f);  /* 绕 y 轴旋转 */

    glBegin(GL_TRIANGLES);
        glColor3f(1.0f, 0.25f, 0.25f); glVertex3f( 0.0f,  1.0f, 0.0f);  /* 上：红 */
        glColor3f(0.25f, 1.0f, 0.35f); glVertex3f(-0.9f, -0.7f, 0.0f);  /* 左下：绿 */
        glColor3f(0.25f, 0.55f, 1.0f); glVertex3f( 0.9f, -0.7f, 0.0f);  /* 右下：蓝 */
    glEnd();

    glutSwapBuffers();                        /* 双缓冲：把后台缓冲推到前台 */
}

/* 空闲回调：没有输入事件时持续调用，用来推进动画 */
static void idle(void)
{
    angle += 0.5f;
    if (angle >= 360.0f) {
        angle -= 360.0f;
    }
    glutPostRedisplay();                      /* 请求重绘，进而再次触发 display */
}

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    /* 双缓冲 + RGB 颜色 + 深度缓冲 */
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutInitWindowPosition(200, 120);
    glutCreateWindow("01 Hello Triangle - CG");

    init();
    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutIdleFunc(idle);

    glutMainLoop();                           /* 进入事件循环，不返回 */
    return 0;
}
