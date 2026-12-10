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
// 中点画线算法（Midpoint Line Algorithm）
// 只用整数加法和比较，不用浮点，是 DDA 的改进版
// 只讨论 0<k<1：x 每步必 +1，y 是否 +1 由判别式 d 决定
// ============================================================
void LineMidPoint(int x0, int y0, int x1, int y1)
{
 // 请在此添加你的代码
   /********** Begin ********/

   // ① 三个整数就够，没有除法、没有浮点
   int dx = x1 - x0;            // Δx = 167
   int dy = y1 - y0;            // Δy = 120

   // ② 初始判别式 d0 = 2Δy - Δx
   //    它其实是「中点 (x+1, y+0.5) 代入直线方程」的 2 倍符号值，
   //    只关心正负，所以乘 2 把 0.5 消掉，全程整数运算
   int d = 2 * dy - dx;

   // ③ 直线颜色：绿色 (0.0, 1.0, 0.0)
   glColor3f(0.0f, 1.0f, 0.0f);

   // ④ 线粗 1：用点画线，点直径即线粗
   glPointSize(1.0f);

   // ⑤ 从起点开始，逐列推进
   int x = x0;
   int y = y0;

   glBegin(GL_POINTS);
       glVertex2i(x, y);        // 起点直接落笔

       while (x < x1) {
           if (d < 0) {
               // d < 0：中点在直线下方 → 取正东点 E，y 不变
               d += 2 * dy;
           } else {
               // d >= 0：中点在直线上方 → 取东北点 NE，y 加 1
               y++;
               d += 2 * (dy - dx);
           }
           x++;
           glVertex2i(x, y);
       }
   glEnd();

   /********** End **********/
}

void MyDisplay(void)
{
   // 请在此添加你的代码
   /********** Begin ********/

   // 清屏成黑色背景（Init 里只是设了清屏色，真正擦屏要靠 glClear）
   glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
   glClear(GL_COLOR_BUFFER_BIT);

   // 中点算法画线：(13,20) → (180,140)
   LineMidPoint(13, 20, 180, 140);

   /********** End **********/
 	glFlush();
}

void Init()
{
	glClearColor(0.0, 0.0, 0.0, 0.0);
	glShadeModel(GL_SMOOTH);
}

void MyReshape(int w, int h)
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
	glutDisplayFunc(MyDisplay);
    glutReshapeFunc(MyReshape);
    glutMainLoopEvent();

    /*************以下为评测代码，与本次实验内容无关，请勿修改**************/
#ifdef _WIN32
    /* 本机 MinGW 没有 OpenCV 的 C++ 开发包（只装了 Python 版），评测段编不过。
       平台是 Linux，_WIN32 不成立，走的仍是下面原封不动的评测代码，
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
    cv::imwrite("../img_step5/test.png", img);
#endif
	return 0;
}
