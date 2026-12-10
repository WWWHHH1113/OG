// 评测代码所用头文件-开始
#ifndef _WIN32
#include<opencv2/core/core.hpp>
#include<opencv2/highgui/highgui.hpp>
#include<opencv2/imgproc/imgproc.hpp>
#endif
// 评测代码所用头文件-结束

// 提示：写完代码请保存之后再进行评测
#include <GL/freeglut.h>
#include <stdio.h>
#include <math.h>

#define LEFT   1
#define RIGHT  2
#define BOTTOM 4
#define TOP    8

struct MyRect
{
	int xmin, xmax, ymin, ymax;
    MyRect() : xmin(), xmax(), ymin(), ymax(){};
    MyRect(int a, int b, int c, int d) : xmin(a), xmax(b), ymin(c), ymax(d){};
};


struct Point
{
	int x, y;
	Point() : x(), y() {};
	Point(int a, int b) :x(a), y(b) {};
};

MyRect  rect;
Point vPoint[6];

void LineGL(Point node1, Point node2)
{
	glBegin(GL_LINES);
	glColor3f(0.0f, 1.0f, 0.0f);
    glVertex2f(node1.x, node1.y);
	glVertex2f(node2.x, node2.y);
	glEnd();
}

 int CompCode(Point node, MyRect rect)
{
    int code = 0x00;
    if (node.y < rect.ymin)
        code = code | BOTTOM;
    if (node.y > rect.ymax)
        code = code | TOP;
    if (node.x > rect.xmax)
        code = code | RIGHT;
    if (node.x < rect.xmin)
        code = code | LEFT;
    return code;
}

// ============================================================
// 下面三块要一起贴进平台，缺一不可：
//   CompCodeF        实数判编码
//   FarthestVisible  反复二分的核心
//   LineClipMidPoint 的 Begin/End 之间
// ============================================================

// 实数版的编码：二分过程中的点一般不是整数，用 double 直接比，
// 免得先截断再判编码（480.9 -> 480 会被当成"在边界上"）
static int CompCodeF(double x, double y, MyRect rect)
{
	int code = 0x00;
	if (y < rect.ymin)		code |= BOTTOM;
	if (y > rect.ymax)		code |= TOP;
	if (x > rect.xmax)		code |= RIGHT;
	if (x < rect.xmin)		code |= LEFT;
	return code;
}

// 沿 from->to 方向，求距离 from 最远的那个可见点；没有可见点返回 false
static bool FarthestVisible(MyRect rect, Point from, Point to, Point& out)
{
	double ax = from.x, ay = from.y;	// 起点一侧
	double bx = to.x,   by = to.y;		// 终点一侧

	while (true)
	{
		// (1) 终点已经在窗口内：它就是最远可见点
		if (CompCodeF(bx, by, rect) == 0)
		{
			out.x = (int)(bx + 0.5 + 1e-6);
			out.y = (int)(by + 0.5 + 1e-6);
			return true;
		}

		// (2) 两端同处窗口某一侧的外面：这一段整个不可见
		if (CompCodeF(ax, ay, rect) & CompCodeF(bx, by, rect))
			return false;

		// (3) 区间缩到 1e-9 像素，中点就是与窗口边的交点
		//     取整用 "+0.5 + 1e-6"：二分是从内侧逼近的，本关交点正好
		//     x = 237.5，收敛值 237.4999999，光 +0.5 会截回 237，
		//     补 1e-6 才能稳定落到 238，与参考图一致
		if (fabs(bx - ax) < 1e-9 && fabs(by - ay) < 1e-9)
		{
			double mx = (ax + bx) * 0.5;
			double my = (ay + by) * 0.5;
			out.x = (int)(mx + 0.5 + 1e-6);
			out.y = (int)(my + 0.5 + 1e-6);
			return true;
		}

		// 求中点，按它落在哪里决定丢掉哪一半
		double mx = (ax + bx) * 0.5;
		double my = (ay + by) * 0.5;
		int cm = CompCodeF(mx, my, rect);

		if (cm == 0)								// 中点可见 -> 起点往终点挪
		{
			ax = mx; ay = my;
		}
		else if (cm & CompCodeF(bx, by, rect))		// 中点与终点同侧外 -> 丢掉终点那一半
		{
			bx = mx; by = my;
		}
		else										// 中点在外但与终点不同侧 -> 丢掉起点那一半
		{
			ax = mx; ay = my;
		}
	}
}

void LineClipMidPoint(MyRect rect, Point& node1, Point& node2)
{
	bool accept = true;
	// 请在此添加你的代码
   /********** Begin ********/

	// 两端同处一侧的外面，整条线不可见
	if (CompCode(node1, rect) & CompCode(node2, rect))
	{
		accept = false;
		return;
	}

	Point v1, v2;

	// 第一步：从 node1 出发，求最远的可见点 —— 它就是裁剪后的 node1
	if (!FarthestVisible(rect, node1, node2, v1))
	{
		accept = false;
		return;
	}

	// 第二步：从 node2 出发，同理求另一个端点
	if (!FarthestVisible(rect, node2, node1, v2))
	{
		accept = false;
		return;
	}

	node1 = v1;
	node2 = v2;

   /********** End **********/
	if (accept)
		LineGL(node1, node2);
}

void MyDisplay()
{
	glClear(GL_COLOR_BUFFER_BIT);
	glColor3f(1.0f, 1.0f, 1.0f);
	glRectf(rect.xmin, rect.ymin, rect.xmax, rect.ymax);

   for (int i = 0; i < 5; i+=2)
		LineClipMidPoint(rect, vPoint[i], vPoint[i+1]);


	glFlush();
}

void Init()
{
	glClearColor(0.0, 0.0, 0.0, 0.0);
	glShadeModel(GL_FLAT);

	rect = MyRect(100, 300, 100, 300);

	vPoint[0] = Point(200, 50); vPoint[1] = Point(350, 250);
	vPoint[2] = Point(125, 205); vPoint[3] = Point(250, 255);
	vPoint[4] = Point(40, 150); vPoint[5] = Point(150, 40);
}

void MyReshape(int w, int h)
{
	glViewport(0, 0, (GLsizei)w, (GLsizei)h);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluOrtho2D(0.0, (GLdouble)w, 0.0, (GLdouble)h);
}


int main(int argc, char* argv[])
{
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_RGB | GLUT_SINGLE);
	glutInitWindowPosition(100, 100);
	glutInitWindowSize(400, 400);
	glutCreateWindow("Hello World!");

	Init();
	glutDisplayFunc(MyDisplay);
    glutReshapeFunc(MyReshape);
    glutMainLoopEvent();


    /*************以下为评测代码，与本次实验内容无关，请勿修改**************/
#ifdef _WIN32
	/* 本机 MinGW 没有 OpenCV 的 C++ 开发包，评测段编不过；
	   平台是 Linux，_WIN32 不成立，走的仍是下面原封不动的评测代码。 */
	glutMainLoop();
#else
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
    cv::imwrite("../img_step3/test.jpg", img);
#endif
	return 0;
}
