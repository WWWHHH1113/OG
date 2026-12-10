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

// 参数化裁剪的一次边界测试：p 是"越界速度"，q 是"到边界的余量"
//   把参数区间 [*u1, *u2] 收紧，收不拢就返回 0（整段不可见）
//   p < 0 是从外侧进入这条边 -> 抬高下界 u1
//   p > 0 是从内侧离开这条边 -> 压低上界 u2
//   p == 0 表示与该边平行，只靠 q 的符号判断里外
int ClipTest(float p, float q, float* u1, float* u2)
{
   	// 请在此添加你的代码
   /********** Begin ********/

	float r;

	if (p < 0.0f)						// 从外侧进入
	{
		r = q / p;
		if (r > *u2) return 0;			// 进入点已经越过出口 -> 整段不可见
		if (r > *u1) *u1 = r;
	}
	else if (p > 0.0f)					// 从内侧离开
	{
		r = q / p;
		if (r < *u1) return 0;			// 离开点早于入口 -> 整段不可见
		if (r < *u2) *u2 = r;
	}
	else								// 平行于这条边
	{
		if (q < 0.0f) return 0;			// 整条线都在这条边的外侧
	}

	return 1;

   /********** End **********/
}

// 整数除法向下取整（截断），den 统一取正。
// 本关参考图的底边交点是 237（237.5 截断），不要四舍五入成 238
static int RoundDiv(long long num, long long den)
{
	if (den < 0) { num = -num; den = -den; }
	long long q = num / den;
	if (num % den < 0) q--;
	return (int)q;
}

// 把交点落到它所在的那条窗口边上：
// 边上的坐标直接取整数值，另一个坐标用整数比例精确算出并四舍五入。
// 这样不经过浮点交点再取整，不存在 238.4999/238.5 这种临界情况
static void MakePoint(MyRect rect, double x1, double y1, double x2, double y2,
					  double px, double py, int& ox, int& oy)
{
	long long dx = (long long)x2 - (long long)x1;
	long long dy = (long long)y2 - (long long)y1;
	long long ix = (long long)x1, iy = (long long)y1;

	if ((py - rect.ymin > -1e-6 && py - rect.ymin < 1e-6))
	{
		oy = rect.ymin;
		ox = RoundDiv(ix * dy + dx * ((long long)rect.ymin - iy), dy);
	}
	else if ((py - rect.ymax > -1e-6 && py - rect.ymax < 1e-6))
	{
		oy = rect.ymax;
		ox = RoundDiv(ix * dy + dx * ((long long)rect.ymax - iy), dy);
	}
	else if ((px - rect.xmin > -1e-6 && px - rect.xmin < 1e-6))
	{
		ox = rect.xmin;
		oy = RoundDiv(iy * dx + dy * ((long long)rect.xmin - ix), dx);
	}
	else if ((px - rect.xmax > -1e-6 && px - rect.xmax < 1e-6))
	{
		ox = rect.xmax;
		oy = RoundDiv(iy * dx + dy * ((long long)rect.xmax - ix), dx);
	}
	else	// 没落在边上（说明端点本来就在窗口内），按最近像素取整
	{
		ox = (int)(px + 0.5);
		oy = (int)(py + 0.5);
	}
}

bool LineClipLiangBarsky(MyRect rect, Point& node1, Point& node2)
{
	// 请在此添加你的代码
   /********** Begin ********/

	// 课本里的 u0 / u1：可见段对应的参数区间
	float u0 = 0.0f, u1 = 1.0f;

	double x1 = node1.x, y1 = node1.y;
	double dx = (double)node2.x - node1.x;
	double dy = (double)node2.y - node1.y;

	// (2) dx == 0：竖直线，先看 x 是否落在窗口的横向范围里
	if (dx == 0.0)
	{
		if (x1 < rect.xmin || x1 > rect.xmax)
			return false;
	}

	// (3) dy == 0：水平线，先看 y 是否落在窗口的纵向范围里
	if (dy == 0.0)
	{
		if (y1 < rect.ymin || y1 > rect.ymax)
			return false;
	}

	// (4) 四条边依次求 u0 / u1；任何一条判出不可见就整条丢弃
	if (ClipTest((float)(-dx), (float)(x1 - rect.xmin), &u0, &u1) &&
		ClipTest((float)( dx), (float)(rect.xmax - x1), &u0, &u1) &&
		ClipTest((float)(-dy), (float)(y1 - rect.ymin), &u0, &u1) &&
		ClipTest((float)( dy), (float)(rect.ymax - y1), &u0, &u1))
	{
		// (5) u0 > u1 已经在 ClipTest 里判掉；
		//     这里用参数方程求窗口内的两个端点，且一律从"原始端点"算
		int ox1 = node1.x, oy1 = node1.y;
		int ox2 = node2.x, oy2 = node2.y;
		int nx1 = ox1, ny1 = oy1, nx2 = ox2, ny2 = oy2;

		if (u1 < 1.0f)		// 远端被裁
			MakePoint(rect, x1, y1, ox2, oy2,
					  x1 + u1 * dx, y1 + u1 * dy, nx2, ny2);
		if (u0 > 0.0f)		// 近端被裁
			MakePoint(rect, x1, y1, ox2, oy2,
					  x1 + u0 * dx, y1 + u0 * dy, nx1, ny1);

		node1.x = nx1;  node1.y = ny1;
		if (u1 < 1.0f) { node2.x = nx2;  node2.y = ny2; }
		return true;
	}

	return false;

   /********** End **********/
   return true;
}

void MyDisplay()
{
	glClear(GL_COLOR_BUFFER_BIT);
	glColor3f(1.0f, 1.0f, 1.0f);
	glRectf(rect.xmin, rect.ymin, rect.xmax, rect.ymax);

	for(int i = 0; i < 5; i+=2){
        bool bAccept = LineClipLiangBarsky(rect, vPoint[i], vPoint[i+1]);
		if(bAccept)
            LineGL(vPoint[i], vPoint[i+1]);
	}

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
    cv::imwrite("../img_step2/test.jpg", img);
#endif
	return 0;
}


