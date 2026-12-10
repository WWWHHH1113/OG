// 提示：写完代码请保存之后再进行评测
#include <GL/freeglut.h>
#include<stdio.h>

// 评测代码所用头文件-开始
#ifndef _WIN32
#include<opencv2/core/core.hpp>
#include<opencv2/highgui/highgui.hpp>
#include<opencv2/imgproc/imgproc.hpp>
#endif
// 评测代码所用头文件-结束


// ============================================================
// DDA 直线生成算法（Digital Differential Analyzer，数值微分法）
// 只处理 0 < k < 1 的情况：x 每步 +1，y 每步 +k，取整后落笔
// 参数：x0,y0 起点；x1,y1 终点
// ============================================================
/* ------------------------------------------------------------
 * 名字冲突处理（仅 Windows 需要）
 * Windows SDK 的 wingdi.h 里已经有一个 GDI 同名函数：
 *     WINGDIAPI WINBOOL WINAPI LineDDA(int,int,int,int, LINEDDAPROC, LPARAM);
 * 而 <GL/freeglut.h> 会间接 #include <windows.h>，
 * 直接定义 void LineDDA(...) 会报 conflicting types for 'LineDDA'。
 * 这里只在 _WIN32 下改名，Linux 评测机上名字仍是 LineDDA，与模板完全一致。
 * ------------------------------------------------------------ */
#if defined(_WIN32)
#  define LineDDA LineDDA_local
#endif

void LineDDA(int x0, int y0, int x1, int y1)
{
 // 请在此添加你的代码
   /********** Begin ********/

   // ① 求增量：k = dy / dx
   //    因为 0<k<1，|dx| 一定大于 |dy|，所以以 x 为主方向，x 每次走 1 个像素
   float dx = (float)(x1 - x0);
   float dy = (float)(y1 - y0);
   float k  = dy / dx;          // 直线斜率

   // ② 设直线颜色：黄色 (1.0, 1.0, 0.0)
   //    颜色是状态量，设一次后本次 glBegin/glEnd 内的所有顶点都用它
   glColor3f(1.0f, 1.0f, 0.0f);

   // ③ 线粗 1：用点来画线，点的直径就是线的粗细
   glPointSize(1.0f);

   // ④ 逐点绘制
   float y = (float)y0;         // 当前浮点 y 值，保留小数才能累积出斜率
   glBegin(GL_POINTS);
       for (int x = x0; x <= x1; x++) {
           // 浮点 y 四舍五入成整数行号：+0.5 后取整（坐标为正，直接截断即可）
           // 这就是取「离像素中心最近的那一行」，保证线看起来是直的
           glVertex2i(x, (int)(y + 0.5f));

           // 关键一步：y 累加斜率 k，而不是每点重算 y = k*x + b
           // 累加只做一次加法，比每点重算乘法快，这是 DDA 的精髓
           y += k;
       }
   glEnd();

   /********** End **********/
}

void myDisplay(void)
{
   // 请在此添加你的代码
   /********** Begin ********/

   // 清屏成黑色背景（Init 里只是设了清屏色，真正擦屏要靠 glClear）
   glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
   glClear(GL_COLOR_BUFFER_BIT);

   // 调用 DDA 画线：从 (13,20) 到 (180,140)
   LineDDA(13, 20, 180, 140);

   /********** End **********/
 	glFlush();
}
void Init()
{
	glClearColor(0.0, 0.0, 0.0, 0.0);
}
void myReshape(int w, int h)
{
	glViewport(0, 0, (GLsizei)w, (GLsizei)h);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluOrtho2D(0.0, (GLdouble)w, 0.0, (GLdouble)h);
}

int main(int argc, char *argv[])
{
	glutInit(&argc, argv);
	glutInitWindowPosition(100, 100);
    int width = 640;
    int height = 480;
	glutInitWindowSize(width,height);
	glutCreateWindow("Hello Line!");
    Init();
	glutDisplayFunc(myDisplay);
    glutReshapeFunc(myReshape);
    glutMainLoopEvent();

    /*************以下为评测代码，与本次实验内容无关，请勿修改**************/
#ifdef _WIN32
    /* 本机 MinGW 没有 OpenCV 的 C++ 开发包（只装了 Python 版），评测段编不过。
       平台是 Linux，_WIN32 不成立，走的是下面原封不动的评测代码，
       所以这条分支只影响本地预览，不影响判题。 */
    glutMainLoop();
#else
	GLubyte* pPixelData = (GLubyte*)malloc(height * width * 4);//分配内存
    GLint viewport[4] = {0};
    glReadBuffer(GL_FRONT);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glGetIntegerv(GL_VIEWPORT, viewport);
    glReadPixels(viewport[0], viewport[1], viewport[2], viewport[3], GL_RGBA, GL_UNSIGNED_BYTE, pPixelData);

	cv::Mat img;
    std::vector<cv::Mat> imgPlanes;
    img.create(height, width, CV_8UC3);
    cv::split(img, imgPlanes);

    for(int i = 0; i < height; i++) {
        unsigned char* plane0Ptr = imgPlanes[0].ptr<unsigned char>(i);
        unsigned char* plane1Ptr = imgPlanes[1].ptr<unsigned char>(i);
        unsigned char* plane2Ptr = imgPlanes[2].ptr<unsigned char>(i);
        for(int j = 0; j < width; j ++) {
            int k = 4 * (i * width + j);
            plane2Ptr[j] = pPixelData[k];
            plane1Ptr[j] = pPixelData[k+1];
            plane0Ptr[j] = pPixelData[k+2];
        }
    }
    cv::merge(imgPlanes, img);
    cv::flip(img, img ,0);
    cv::imwrite("../img_step4/test.png", img);
#endif
	return 0;
}
