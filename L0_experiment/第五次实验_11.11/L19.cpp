// 第五次实验 · 第四关：三个菱形（三菱标志）
// 单个菱形：长对角线 4.0 沿 +Y、短对角线 2.0，一个顶点落在原点。
// 三个菱形共用原点这个顶点，长对角线互成 120°：红 0°、绿 +120°、蓝 -120°。

// 提示：写完代码请保存之后再进行评测
#include <GL/freeglut.h>
#include<stdio.h>

// 评测代码所用头文件-开始
#include<opencv2/core/core.hpp>
#include<opencv2/highgui/highgui.hpp>
#include<opencv2/imgproc/imgproc.hpp>
// 评测代码所用头文件-结束

void init(void)
{
    glClearColor(0.0, 0.0, 0.0, 0.0);       //设置背景颜色
    glMatrixMode(GL_PROJECTION);
    gluOrtho2D(-5.0, 5.0, -5.0, 5.0);       //设置显示的范围是X:-5.0~5.0, Y:-5.0~5.0
    glMatrixMode(GL_MODELVIEW);
}
void drawDiamond(void)						//绘制一个菱形
{
   // 请在此添加你的代码
   /********** Begin ********/

    // 顶点：原点(0,0) -> (1,2) -> (0,4) -> (-1,2)
    //   长对角线从 (0,0) 到 (0,4)，长度 4.0，沿 +Y 方向；
    //   短对角线从 (-1,2) 到 (1,2)，长度 2.0。
    // GL_POLYGON 要求凸多边形顶点按逆时针给出，下面这个顺序
    // 有向面积为正（逆时针），可以直接画。
    glBegin(GL_POLYGON);
        glVertex2f( 0.0f, 0.0f);
        glVertex2f( 1.0f, 2.0f);
        glVertex2f( 0.0f, 4.0f);
        glVertex2f(-1.0f, 2.0f);
    glEnd();

   /********** End **********/
}

void myDraw(void)                           //二维几何变换
{
   // 请在此添加你的代码
   /********** Begin ********/

    glClear(GL_COLOR_BUFFER_BIT);           // 用 init() 设的黑色刷背景
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // 红色：长对角线沿 +Y，旋转 0°
    // 平移量 (0,0,0) 就是「保留原始图形」，这一块作为基准
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 0.0f);
        glRotatef(0.0f, 0.0f, 0.0f, 1.0f);
        glColor3f(1.0f, 0.0f, 0.0f);
        drawDiamond();
    glPopMatrix();

    // 绿色：绕原点逆时针 120°，长对角线转向左下
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 0.0f);
        glRotatef(120.0f, 0.0f, 0.0f, 1.0f);
        glColor3f(0.0f, 1.0f, 0.0f);
        drawDiamond();
    glPopMatrix();

    // 蓝色：绕原点顺时针 120°（即逆时针 -120°），长对角线转向右下
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 0.0f);
        glRotatef(-120.0f, 0.0f, 0.0f, 1.0f);
        glColor3f(0.0f, 0.0f, 1.0f);
        drawDiamond();
    glPopMatrix();

   /********** End **********/
	glFlush();
}

int main(int argc, char *argv[])
{

	glutInit(&argc, argv);
	glutInitWindowPosition(100, 100);
	glutInitWindowSize(400, 400);
	glutCreateWindow("几何变换示例");

    init();
	glutDisplayFunc(&myDraw);
    glutMainLoopEvent();


    /*************以下为评测代码，与本次实验内容无关，请勿修改**************/
    GLubyte* pPixelData = (GLubyte*)malloc(400 * 400 * 3);//分配内存
    GLint viewport[4] = {0};
    glReadBuffer(GL_FRONT);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glGetIntegerv(GL_VIEWPORT, viewport);
    glReadPixels(viewport[0], viewport[1], viewport[2], viewport[3], GL_RGB, GL_UNSIGNED_BYTE, pPixelData);

	 cv::Mat img;
    std::vector<cv::Mat> imgPlanes;
    img.create(400, 400, CV_8UC3);
    cv::split(img, imgPlanes);

        for(int i = 0; i < 400; i ++) {
            unsigned char* plane0Ptr = imgPlanes[0].ptr<unsigned char>(i);
            unsigned char* plane1Ptr = imgPlanes[1].ptr<unsigned char>(i);
            unsigned char* plane2Ptr = imgPlanes[2].ptr<unsigned char>(i);
            for(int j = 0; j < 400; j ++) {
                int k = 3 * (i * 400 + j);
                plane2Ptr[j] = pPixelData[k];
                plane1Ptr[j] = pPixelData[k+1];
                plane0Ptr[j] = pPixelData[k+2];
            }
        }
        cv::merge(imgPlanes, img);
        cv::flip(img, img ,0);
        cv::namedWindow("openglGrab");
        cv::imshow("openglGrab", img);
        //cv::waitKey();
        cv::imwrite("../img_step4/test.jpg", img);
	return 0;
}
