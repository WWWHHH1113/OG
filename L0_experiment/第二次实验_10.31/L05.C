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

struct Vec3f
{
    float x, y, z;
};

//CrossProduct
Vec3f CrossProduct3D(const Vec3f& v1, const Vec3f& v2)
{
    Vec3f v3;
    v3.x = v1.y * v2.z - v1.z * v2.y;
    v3.y = v1.z * v2.x - v1.x * v2.z;
    v3.z = v1.x * v2.y - v1.y * v2.x;
    return v3;
}
//Determine the point p coordinates are in the triangle abc
Vec3f Barycentre(Vec2i p, Vec2i a, Vec2i b, Vec2i c)
{
    // Please add your code here
    /********** Begin ********/

    // 思路：三个权重 = 三个子三角形面积 / 整个三角形面积
    //   S(a,b,c) = 0.5 * cross(b-a, c-a)
    //   alpha = S(p,b,c) / S(a,b,c)
    //   beta  = S(a,p,c) / S(a,b,c)
    //   gamma = S(a,b,p) / S(a,b,c)
    // 用叉积而不是点积解方程：叉积的每个乘数都 <= 175*300，float 能精确表示，
    // 所以落在边上的点分子恰为 0（而不是 -1e-7 之类），边界像素不会被漏掉。

    Vec3f v0 = { (float)(b.x - a.x), (float)(b.y - a.y), 0.0f };   // b - a
    Vec3f v1 = { (float)(c.x - a.x), (float)(c.y - a.y), 0.0f };   // c - a
    float denom = CrossProduct3D(v0, v1).z;                        // 2 * S(a,b,c)

    Vec3f vab = { (float)(b.x - p.x), (float)(b.y - p.y), 0.0f };  // b - p
    Vec3f vac = { (float)(c.x - p.x), (float)(c.y - p.y), 0.0f };  // c - p
    float numAlpha = CrossProduct3D(vab, vac).z;                   // 2 * S(p,b,c)

    Vec3f vpa = { (float)(p.x - a.x), (float)(p.y - a.y), 0.0f };  // p - a
    float numBeta  = CrossProduct3D(vpa, v1).z;                    // 2 * S(a,p,c)
    float numGamma = CrossProduct3D(v0, vpa).z;                    // 2 * S(a,b,p)

    Vec3f bary;
    if (denom == 0.0f) {
        // 三角形退化成一条线或一个点，三个权重都取负值，让调用方判定为「不在三角形内」
        bary.x = -1.0f;
        bary.y = -1.0f;
        bary.z = -1.0f;
        return bary;
    }

    bary.x = numAlpha / denom;   // alpha —— a 的权重
    bary.y = numBeta  / denom;   // beta  —— b 的权重
    bary.z = numGamma / denom;   // gamma —— c 的权重

    return bary;

    /********** End ********/
}
// Please draw point to make a triangle in bounding box using BarycentricCoordinates
void TriangleBarycentricCoordinates(Vec2i t0, Vec2i t1, Vec2i t2)
{
    // Please add your code here
    /********** Begin ********/

    // 1. 包围盒：三个顶点坐标的最小/最大值勾出遍历范围
    int minX = min(t0.x, min(t1.x, t2.x));
    int maxX = max(t0.x, max(t1.x, t2.x));
    int minY = min(t0.y, min(t1.y, t2.y));
    int maxY = max(t0.y, max(t1.y, t2.y));

    glColor3f(0.0f, 1.0f, 0.0f);   // 绿色
    glPointSize(1.0f);             // 线粗 1

    glBegin(GL_POINTS);
    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            Vec2i p = { x, y };
            Vec3f bary = Barycentre(p, t0, t1, t2);
            // 三个重心坐标都非负 => p 在三角形内部或边界上
            if (bary.x >= 0.0f && bary.y >= 0.0f && bary.z >= 0.0f) {
                glVertex2i(x, y);
            }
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

    TriangleBarycentricCoordinates(t0, t1, t2);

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
    Mat img2 = imread("/data/workspace/myshixun/target_step1/eval.png");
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
    imwrite("/data/workspace/myshixun/img_step1/test.png", diffImg);
#endif
	return 0;
}
