// 提示：写完代码请保存之后再进行评测
#include <GL/freeglut.h>
#include<stdio.h>

// 评测代码所用头文件-开始
#include<opencv2/core/core.hpp>
#include<opencv2/highgui/highgui.hpp>
#include<opencv2/imgproc/imgproc.hpp>
// 评测代码所用头文件-结束

void myDisplay(void)
{
   // 请在此添加你的代码
   /********** Begin **********/

   // ---- 1. 清屏：把整块颜色缓冲区刷成黑色 ----
   // glClearColor(R, G, B, A)：设置“清屏时使用的颜色”，三个通道全 0 即黑色
   // 注意它只设置状态，真正擦画面要靠后面的 glClear
   glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

   // glClear(GL_COLOR_BUFFER_BIT)：用上面设定的颜色清空颜色缓冲区
   glClear(GL_COLOR_BUFFER_BIT);

   // ---- 2. 设置点的大小：直径 3 个像素 ----
   glPointSize(3.0f);

   // ---- 3. 开始绘制：告诉 OpenGL 接下来要画的是“点” ----
   glBegin(GL_POINTS);

       // 第一个点：红色 (1.0, 0.0, 0.0)
       // glColor3f 设置的是当前颜色，属于状态量——再次修改前一直有效
       glColor3f(1.0f, 0.0f, 0.0f);
       // glVertex2f(x, y)：顶点坐标
       // 投影方式由 myReshape 里的 gluOrtho2D(0, w, 0, h) 决定，
       // 正交投影窗口即像素范围，所以坐标可以直接按像素来写
       glVertex2f(13.0f, 20.0f);

       // 第二个点：绿色 (0.0, 1.0, 0.0)
       // 必须重新设色，否则会沿用上面的红色
       glColor3f(0.0f, 1.0f, 0.0f);
       glVertex2f(180.0f, 140.0f);

   // ---- 4. 结束绘制，与 glBegin 成对出现 ----
   glEnd();

   /********** End **********/

 	glFlush();
}

void Init()
{
	glClearColor(0.0, 0.0, 0.0, 0.0);
	glShadeModel(GL_SMOOTH);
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
	glutCreateWindow("Hello Point!");
    Init();
	glutDisplayFunc(myDisplay);
    glutReshapeFunc(myReshape);
    glutMainLoopEvent();

    /*************以下为评测代码，与本次实验内容无关，请勿修改**************/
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
    cv::imwrite("../img_step1/test.png", img);
	return 0;
}
