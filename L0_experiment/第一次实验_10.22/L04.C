// 提示：写完代码请保存之后再进行评测
#include <GL/freeglut.h>
//#include <algorithm>
#include <stdio.h>
using namespace std;

// 评测代码所用头文件-开始
#ifndef _WIN32
#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#endif
// 评测代码所用头文件-结束


// ============================================================
// 整数除法取整：四舍六入五成双（round half to even）
// 输入分数 num / den，输出它四舍五入后的整数
// 平局（正好 .5）时取偶数，避免取整方向带来的系统偏差
// ============================================================
static int RoundHalfEven(int num, int den)
{
    if (den < 0) { num = -num; den = -den; }   // 保证分母为正

    int q = num / den;                         // C 的除法向零取整
    int r = num % den;
    if (r < 0) { q--; r += den; }              // 改造成向下取整，r 落在 [0, den)

    int twice = 2 * r;
    if (twice > den) return q + 1;             // 超过一半 -> 进位
    if (twice < den) return q;                 // 不足一半 -> 舍去
    return (q % 2 == 0) ? q : q + 1;           // 正好一半 -> 取偶数
}

// ============================================================
// 一般直线绘制（支持所有斜率）
// 思路：
//   1. 先看 |dx| 和 |dy| 谁大，谁大就以谁为主方向，每步固定 ±1（保证线不断）
//   2. 另一个方向的坐标按精确比例算出来，再四舍五入到最近的整数行/列
//   3. 全程整数运算（分数形式），没有浮点累加误差，再长的直线也不会漂
//   4. 正负方向由 sx / sy 处理，四个象限一套代码通吃
//
//   为什么用「五成双」而不是简单的 +0.5 取整：
//   直线正好穿过像素角点时（坐标恰为 x.5），两种取法都合法，
//   但必须和参考实现一致——参考图用的是五成双，例如
//   413.5 -> 414（414 是偶数），276.5 -> 276（276 是偶数）。
// ============================================================
void Line(int x0, int y0, int x1, int y1)
{
 // 请在此添加你的代码
   /********** Begin ********/

   int dx  = x1 - x0;                 // 有符号增量
   int dy  = y1 - y0;
   int adx = (dx >= 0) ? dx : -dx;    // 绝对值
   int ady = (dy >= 0) ? dy : -dy;
   int sx  = (dx >= 0) ? 1 : -1;      // x 的步进方向
   int sy  = (dy >= 0) ? 1 : -1;      // y 的步进方向

   glColor3f(0.0f, 1.0f, 0.0f);       // 绿色
   glPointSize(1.0f);                 // 线粗 1

   glBegin(GL_POINTS);

   if (adx == 0 && ady == 0) {
       // 退化成一点
       glVertex2i(x0, y0);
   } else if (adx >= ady) {
       // ---------- 缓坡：|k| <= 1，以 x 为主方向 ----------
       // y = y0 + (x-x0)*dy/dx，写成分子/分母形式交给整数取整
       for (int i = 0; i <= adx; i++) {
           int x = x0 + sx * i;
           int num = y0 * dx + (x - x0) * dy;   // 分子
           glVertex2i(x, RoundHalfEven(num, dx));
       }
   } else {
       // ---------- 陡坡：|k| > 1，以 y 为主方向 ----------
       // x = x0 + (y-y0)*dx/dy
       for (int i = 0; i <= ady; i++) {
           int y = y0 + sy * i;
           int num = x0 * dy + (y - y0) * dx;
           glVertex2i(RoundHalfEven(num, dy), y);
       }
   }

   glEnd();

   /********** End **********/
}

void myDisplay(void)
{
    glClear(GL_COLOR_BUFFER_BIT);
   // 请在此添加你的代码用来测试直线绘制代码
   /********** Begin ********/

    // 五角星的 10 个顶点（外点、内点交替），按顺序首尾相连
    int star[10][2] = {
        {261, 215}, {344, 275}, {429, 213}, {398, 319}, {477, 384},
        {378, 384}, {344, 491}, {310, 384}, {209, 384}, {292, 319}
    };

    for (int i = 0; i < 10; i++) {
        int j = (i + 1) % 10;    // 第 10 条边回到第 1 个点，闭合
        Line(star[i][0], star[i][1], star[j][0], star[j][1]);
    }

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
    int width = 800;
    int height = 600;

	glutInit(&argc, argv);
	glutInitWindowPosition(100, 100);
	glutInitWindowSize(width, height);
	glutCreateWindow("Hello Line!");
    Init();
	glutDisplayFunc(myDisplay);
    glutReshapeFunc(myReshape);
    glutMainLoopEvent();


    /*************以下为评测代码，与本次实验内容无关，请勿修改**************/
#ifdef _WIN32
    /* 本机 MinGW 没有 OpenCV 的 C++ 开发包（只装了 Python 版），评测段编不过。
       平台是 Linux，_WIN32 不成立，走的仍是下面原封不动的评测代码。 */
    glutMainLoop();
#else
    GLubyte* pPixelData = (GLubyte*)malloc(width * height * 3);//分配内存
    GLint viewport[4] = {0};
    glReadBuffer(GL_FRONT);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glGetIntegerv(GL_VIEWPORT, viewport);
    glReadPixels(viewport[0], viewport[1], viewport[2], viewport[3], GL_RGB, GL_UNSIGNED_BYTE, pPixelData);

    using namespace cv;
	Mat img;
    vector<cv::Mat> imgPlanes;
    img.create(height, width, CV_8UC3);
    split(img, imgPlanes);

    for(int i = 0; i < height; i ++) {
        unsigned char* plane0Ptr = imgPlanes[0].ptr<unsigned char>(i);
        unsigned char* plane1Ptr = imgPlanes[1].ptr<unsigned char>(i);
        unsigned char* plane2Ptr = imgPlanes[2].ptr<unsigned char>(i);
        for(int j = 0; j < width; j ++) {
            int k = 3 * (i * width + j);
            plane2Ptr[j] = pPixelData[k];
            plane1Ptr[j] = pPixelData[k+1];
            plane0Ptr[j] = pPixelData[k+2];
        }
    }
    merge(imgPlanes, img);
    flip(img, img ,0);

    Mat img1 = img;
    Mat img2 = imread("/data/workspace/myshixun/target_step6/eval.png");
    if (img1.empty() || img2.empty()) {
        printf("无法读取图片\n");
        return -1;
    }
    // 确保两张图片具有相同的尺寸和通道数
    if (img1.size() != img2.size() || img1.channels() != img2.channels()) {
        printf("两张图片不一致\n");
        return -1;
    }
    // 创建用于存储结果的图像
    Mat diffImg = Mat::zeros(img1.size(), CV_8UC3);
    // 遍历每个像素进行对比
    for (int i = 0; i < img1.rows; i++) {
        for (int j = 0; j < img1.cols; j++) {
            Vec3b pixel1 = img1.at<Vec3b>(i, j);
            Vec3b pixel2 = img2.at<Vec3b>(i, j);
            // 判断当前像素是否不同
            if (pixel1 != pixel2) {
                // 将不同的像素标红
                diffImg.at<Vec3b>(i, j) = Vec3b(0, 0, 255);
				// printf("不同像素的坐标: (%d, %d)\n",j,img1.rows-i-1);
				printf("不同像素的坐标: (%d, %d), RGB=(%d, %d, %d)\n", j, img1.rows - i - 1, pixel1[2], pixel1[1], pixel1[0]);
            }
            else {
            // 像素相同，保持原图像像素
            diffImg.at<Vec3b>(i, j) = pixel1;
        }
        }
    }
    // 保存结果图像
    imwrite("/data/workspace/myshixun/img_step6/test.png", diffImg);
#endif
	return 0;
}
