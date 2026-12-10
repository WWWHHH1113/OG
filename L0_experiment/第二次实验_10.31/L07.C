// 提示：写完代码请保存之后再进行评测
#include <GL/freeglut.h>
#include<stdio.h>
#include <algorithm>

// 评测代码所用头文件-开始
#ifndef _WIN32
#include<opencv2/core/core.hpp>
#include<opencv2/highgui/highgui.hpp>
#include<opencv2/imgproc/imgproc.hpp>
#endif
// 评测代码所用头文件-结束

using namespace std;
struct Vec2i
{
    int x, y;
};

void TriangleScanLine(Vec2i t0, Vec2i t1, Vec2i t2) {
    // Please add your code here
    /********** Begin ********/

    // 退化三角形（三个 y 相同，高度为 0）无法分上下两部分，直接返回
    if (t0.y == t1.y && t0.y == t2.y) return;

    // 1. 按 y 从小到大排序，保证 t0 最低、t2 最高
    if (t0.y > t1.y) std::swap(t0, t1);
    if (t0.y > t2.y) std::swap(t0, t2);
    if (t1.y > t2.y) std::swap(t1, t2);

    int total_height = t2.y - t0.y;

    glColor3f(0.0f, 1.0f, 0.0f);   // 绿色
    glPointSize(1.0f);             // 线粗 1

    glBegin(GL_POINTS);

    // ---------- 下半部分：t0 -> t1 这段高度 ----------
    // 一条边是 t0->t2（贯穿整个三角形），另一条边是 t0->t1
    for (int y = t0.y; y <= t1.y; y++) {
        int segment_height = t1.y - t0.y + 1;           // +1：避免 y=t1.y 时 beta 恰好为 1 造成除零
        float alpha = (float)(y - t0.y) / total_height; // 边 t0t2 上的插值比例
        float beta  = (float)(y - t0.y) / segment_height;// 边 t0t1 上的插值比例

        Vec2i A, B;
        A.y = B.y = y;
        A.x = t0.x + (t2.x - t0.x) * alpha;             // 赋值给 int 即截断取整
        B.x = t0.x + (t1.x - t0.x) * beta;

        if (A.x > B.x) std::swap(A.x, B.x);             // 保证 A 在左、B 在右

        for (int x = A.x; x <= B.x; x++) {
            glVertex2i(x, y);
        }
    }

    // ---------- 上半部分：t1 -> t2 这段高度 ----------
    // 一条边仍是 t0->t2，另一条边换成 t1->t2
    for (int y = t1.y; y <= t2.y; y++) {
        int segment_height = t2.y - t1.y + 1;
        float alpha = (float)(y - t0.y) / total_height; // 边 t0t2
        float beta  = (float)(y - t1.y) / segment_height;// 边 t1t2

        Vec2i A, B;
        A.y = B.y = y;
        A.x = t0.x + (t2.x - t0.x) * alpha;
        B.x = t1.x + (t2.x - t1.x) * beta;

        if (A.x > B.x) std::swap(A.x, B.x);

        for (int x = A.x; x <= B.x; x++) {
            glVertex2i(x, y);
        }
    }

    glEnd();

    /********** End **********/
}

void MyDisplay(void)
{
    glClear(GL_COLOR_BUFFER_BIT);
   // 请在此添加你的代码
   /********** Begin ********/

    // 三角形的三个顶点
    Vec2i t0 = { 225, 50 };
    Vec2i t1 = { 400, 200 };
    Vec2i t2 = { 300, 350 };

    TriangleScanLine(t0, t1, t2);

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
	glutCreateWindow("Hello Point!");
    Init();
	glutDisplayFunc(MyDisplay);
    glutReshapeFunc(MyReshape);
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
    Mat img2 = imread("/data/workspace/myshixun/target_step3/eval.png");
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
    imwrite("/data/workspace/myshixun/img_step3/test.png", diffImg);
#endif
	return 0;
}
