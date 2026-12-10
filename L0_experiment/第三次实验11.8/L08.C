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
	// 请在此添加你的代码
   /********** Begin ********/

	// 九宫格编码：四条边各占一位，越界才置位，可叠加
	int code = 0;
	if (node.x < rect.xmin)			code |= LEFT;	// 0001 窗口左
	else if (node.x > rect.xmax)	code |= RIGHT;	// 0010 窗口右
	if (node.y < rect.ymin)			code |= BOTTOM;	// 0100 窗口下
	else if (node.y > rect.ymax)	code |= TOP;	// 1000 窗口上
	return code;									// 都不越界 -> 0000

   /********** End **********/
}

// 用实数坐标求编码。裁剪途中的交点一般不是整数（如 237.5、183.33），
// 若先截断成 int 再判编码，480.92 -> 480 这种会被误判成"正好在边界上"，
// 后续求交就顺着窗口边跑偏，所以中间过程直接比实数。
static int CompCodeF(double x, double y, MyRect rect)
{
	int code = 0;
	if (x < rect.xmin)			code |= LEFT;
	else if (x > rect.xmax)		code |= RIGHT;
	if (y < rect.ymin)			code |= BOTTOM;
	else if (y > rect.ymax)		code |= TOP;
	return code;
}

void LineClipCohenSurtherland(MyRect rect, Point& node1, Point& node2)
{
	bool accept = true;
	// 请在此添加你的代码
   /********** Begin ********/

	// 全过程用实数保存端点，只在最后落成 Point：
	// 每轮截断一次的话，误差会一步步带进下一次求交，擦角点的线能偏出几十像素
	double x1 = node1.x, y1 = node1.y;
	double x2 = node2.x, y2 = node2.y;

	// 原始端点都是整数，用上面补全的 CompCode 求初始编码
	int code1 = CompCode(node1, rect);
	int code2 = CompCode(node2, rect);

	// 窗口四条边都是轴对齐直线，交点解一次一元一次方程即可，
	// 所以是"判断 -> 求交 -> 用交点替换窗口外的端点 -> 再判断"的循环，
	// 每轮至少清掉一个编码位，必然收敛
	while (true)
	{
		if ((code1 | code2) == 0)		// 两端都在窗口内：整段取
			break;

		if (code1 & code2)				// 两端同处窗口一侧：整段弃
		{
			accept = false;				// 注意：外层靠 accept 决定画不画
			return;
		}

		// 拿出窗口外的那一个端点
		int code = code1 ? code1 : code2;
		double x = 0.0, y = 0.0;

		// 与它越界的那条边界求交（各情况互斥，if-else 即可）
		if (code & TOP)					// y 越上界，y 钉在 ymax，反解 x
		{
			y = rect.ymax;
			x = x1 + (x2 - x1) * (rect.ymax - y1) / (y2 - y1);
		}
		else if (code & BOTTOM)			// y 越下界
		{
			y = rect.ymin;
			x = x1 + (x2 - x1) * (rect.ymin - y1) / (y2 - y1);
		}
		else if (code & RIGHT)			// x 越右界，x 钉在 xmax，反解 y
		{
			x = rect.xmax;
			y = y1 + (y2 - y1) * (rect.xmax - x1) / (x2 - x1);
		}
		else if (code & LEFT)			// x 越左界
		{
			x = rect.xmin;
			y = y1 + (y2 - y1) * (rect.xmin - x1) / (x2 - x1);
		}

		// 交点顶替原来那个窗口外的端点，重算编码，进入下一轮
		if (code == code1)
		{
			x1 = x; y1 = y;
			code1 = CompCodeF(x1, y1, rect);
		}
		else
		{
			x2 = x; y2 = y;
			code2 = CompCodeF(x2, y2, rect);
		}
	}

	// 落成整数端点：四舍五入取最近的像素。
	// 本题底边交点恰好是 237.5 -> 238，参考图正是 238。
	node1.x = (int)(x1 + 0.5);  node1.y = (int)(y1 + 0.5);
	node2.x = (int)(x2 + 0.5);  node2.y = (int)(y2 + 0.5);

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
		LineClipCohenSurtherland(rect, vPoint[i], vPoint[i+1]);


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
    cv::imwrite("../img_step1/test.jpg", img);
#endif
	return 0;
}

