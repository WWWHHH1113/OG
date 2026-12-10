#include <vector>
#include <cmath>
#include <algorithm>
#include <iostream>
#include "geometry.h"
#include "pngimage.h"

using namespace std;
const double PI = acos(-1.0);

void line(Vec3i p0, Vec3i p1, PNGImage  &image, PNGColor color)
{
	bool steep = false;
	if (std::abs(p0.x - p1.x) < std::abs(p0.y - p1.y))
	{
		std::swap(p0.x, p0.y);
		std::swap(p1.x, p1.y);
		steep = true;
	}
	if (p0.x > p1.x)
	{
		std::swap(p0.x, p1.x);
		std::swap(p0.y, p1.y);
	}

	int dx = p1.x - p0.x;
	int dy = std::abs(p1.y - p0.y);

	int y = p0.y;
	int d = -dx;
	for (int x = p0.x; x <= p1.x; x++)
	{
		if (steep)
			image.set(y, x, color);
		else
			image.set(x, y, color);

		d = d + 2 * dy;
		if (d > 0)
		{
			y += (p1.y > p0.y ? 1 : -1);
			d = d - 2 * dx;
		}
	}
}

Matrix projection(Vec3f eye, Vec3f center)
{
	Matrix m = Matrix::identity(4);
	m[3][2] = -1.f / (eye - center).norm();
	return m;
}

Matrix viewport(int x, int y, int w, int h, int depth) {
	Matrix m = Matrix::identity(4);
	m[0][3] = x + w / 2.f;
	m[1][3] = y + h / 2.f;
	m[2][3] = depth / 2.f;

	m[0][0] = w / 2.f;
	m[1][1] = h / 2.f;
	m[2][2] = depth / 2.f;
	return m;
}

Matrix lookat(Vec3f eye, Vec3f center, Vec3f up) {
	Vec3f z = (eye - center).normalize();
	Vec3f x = (up^z).normalize();
	Vec3f y = (z^x).normalize();
	Matrix res = Matrix::identity(4);
	for (int i = 0; i < 3; i++) {
		res[0][i] = x[i];
		res[1][i] = y[i];
		res[2][i] = z[i];
		res[i][3] = -center[i];
	}
	return res;
}

Matrix translation(Vec3f v) {
	Matrix Tr = Matrix::identity(4);
	Tr[0][3] = v.x;
	Tr[1][3] = v.y;
	Tr[2][3] = v.z;
	return Tr;
}

Matrix scale(float factorX, float factorY, float factorZ)
{
	Matrix Z = Matrix::identity(4);
	Z[0][0] = factorX;
	Z[1][1] = factorY;
	Z[2][2] = factorZ;
	return Z;
}

Matrix rotation_x(float angle)
{
	angle = angle * PI / 180;
	float sinangle = sin(angle);
	float cosangle = cos(angle);

	Matrix R = Matrix::identity(4);
	R[1][1] = R[2][2] = cosangle;
	R[1][2] = -sinangle;
	R[2][1] = sinangle;
	return R;
}

Matrix rotation_y(float angle)
{
	angle = angle * PI / 180;
	float sinangle = sin(angle);
	float cosangle = cos(angle);

	Matrix R = Matrix::identity(4);
	R[0][0] = R[2][2] = cosangle;
	R[0][2] = sinangle;
	R[2][0] = -sinangle;
	return R;
}

Matrix rotation_z(float angle) {
	angle = angle * PI / 180;
	float sinangle = sin(angle);
	float cosangle = cos(angle);

	Matrix R = Matrix::identity(4);
	R[0][0] = R[1][1] = cosangle;
	R[0][1] = -sinangle;
	R[1][0] = sinangle;
	return R;
}

int main(int argc, char** argv)
{
	const PNGColor white = PNGColor(255, 255, 255, 255);
	const PNGColor black = PNGColor(0, 0, 0, 255);
	const PNGColor red = PNGColor(255, 0, 0, 255);
	const PNGColor green = PNGColor(0, 255, 0, 255);
	const PNGColor blue = PNGColor(0, 0, 255, 255);
	const PNGColor yellow = PNGColor(255, 255, 0, 255);

	const int width = 800;
	const int height = 800;
	const int depth = 255;

	//generate some image
	PNGImage image(width, height, PNGImage::RGBA); //Error when RGB because lodepng_get_raw_size_lct(w, h, colortype, bitdepth) > in.size() in encode
	image.init(black);

	// 请修改下列代码，完成立方体和四面体的顶点与面的信息设置
	/********** Begin **********/

	// ============ 顶点表 ============
	// 立方体：边长 2，中心落在坐标原点，8 个顶点依次记为 v1..v8
	// 每个顶点的 z 只取 ±1，所以按「后面（z=-1）四个 + 前面（z=+1）四个」分组，
	// 同一组内再按 (-x,-y) → (+x,-y) → (+x,+y) → (-x,+y) 逆时针排列，
	// 这样下面每个面直接取连续 4 个下标就是一个四边形环。
	float cubeVerts[8][3] = {
		{ -1, -1, -1 }, {  1, -1, -1 }, {  1,  1, -1 }, { -1,  1, -1 },   // 后面 z = -1（v1..v4）
		{ -1, -1,  1 }, {  1, -1,  1 }, {  1,  1,  1 }, { -1,  1,  1 }    // 前面 z = +1（v5..v8）
	};
	// 立方体 6 个面，每个面由 4 个顶点围成；画的是线框，绕向不影响结果
	int cubeFaces[6][4] = {
		{ 0, 1, 2, 3 },   // 后面
		{ 4, 5, 6, 7 },   // 前面
		{ 0, 1, 5, 4 },   // 下面
		{ 3, 2, 6, 7 },   // 上面
		{ 0, 3, 7, 4 },   // 左面
		{ 1, 5, 6, 2 }    // 右面
	};

	// 四棱锥：0 号是锥顶，1~4 号是底面四个角（底面在 y = -1 平面上）
	float pyramidVerts[5][3] = {
		{  0,  1,  0 },                                                     // 锥顶
		{ -1, -1,  1 }, {  1, -1,  1 }, {  1, -1, -1 }, { -1, -1, -1 }       // 底面四个角
	};
	// 底面是一个四边形；四个侧面都是三角形，都由「锥顶 + 底面上相邻两点」构成
	// —— 底面不拆成两个三角形，否则会在底面上多画出一条对角线
	int pyramidBase[4] = { 1, 2, 3, 4 };
	int pyramidSide[4][3] = {
		{ 0, 1, 2 }, { 0, 2, 3 }, { 0, 3, 4 }, { 0, 4, 1 }
	};

	/********** End **********/

	Vec3f eye(0, 0, 4);
	Vec3f center(0, 0, 0);
	Matrix Projection = projection(eye, center);
	Matrix ViewPort = viewport(width / 4, width / 4, width / 2, height / 2, depth);

	// 显示一个正方形面
	// 本关要求注释掉原来生成黄色四边形的代码，改用下面的实体绘制代码。
	// 原代码内部含有 /***...***/ 形式的块注释，直接再套一层 /* */ 会提前闭合，
	// 因此用预处理分支 #if 0 / #endif 把整段代码屏蔽掉。
#if 0
	for (int i = 0; i < 1; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			int vIdx0 = faces[i][j];
			int vIdx1 = faces[i][(j+1) % 4];
			Vec3f wp0 = Vec3f(vertices[vIdx0][0], vertices[vIdx0][1], vertices[vIdx0][2]);
			Vec3f wp1 = Vec3f(vertices[vIdx1][0], vertices[vIdx1][1], vertices[vIdx1][2]);

			Matrix S0 = scale(0.4, 0.4, 0.4);
			Vec3f swp0 = S0 * wp0;
			Vec3f swp1 = S0 * wp1;

			// 改变模型位置，产生两点透视
			{
				Matrix ModelView = rotation_y(45);
				Vec3f op0 = ViewPort * Projection * ModelView * swp0;
				Vec3f op1 = ViewPort * Projection * ModelView * swp1;

				line(op0, op1, image, yellow);
			}
		}
	}
#endif

	// 参考上面代码，完成显示四棱锥和立方体的代码
	/********** Begin **********/

	// 实体顶点都落在 [-1,1] 范围，先统一缩小到 [-0.4,0.4]：
	// 这样两个实体放进 width/2 × height/2 的视口后才不会顶到边界
	Matrix S0 = scale(0.4f, 0.4f, 0.4f);

	// =====================================================================
	// (1) 四棱锥：模型变换 = 沿 X 轴负方向平移 1 个单位，画成黄色
	//     矩阵连乘顺序与实际作用顺序相反：S0 写在最右边，表示「先缩放、再平移」
	// =====================================================================
	{
		Matrix M   = translation(Vec3f(-1.0f, 0.0f, 0.0f)) * S0;
		// 把「视口 × 投影 × 模型」合成一个矩阵，循环里只需再乘一次顶点
		Matrix MVP = ViewPort * Projection * M;

		// 底面：四边形，首尾相连
		for (int j = 0; j < 4; j++)
		{
			int a = pyramidBase[j];
			int b = pyramidBase[(j + 1) % 4];
			Vec3f p0 = MVP * Vec3f(pyramidVerts[a][0], pyramidVerts[a][1], pyramidVerts[a][2]);
			Vec3f p1 = MVP * Vec3f(pyramidVerts[b][0], pyramidVerts[b][1], pyramidVerts[b][2]);
			line(p0, p1, image, yellow);
		}

		// 四个侧面：三角形，每个面 3 条边
		for (int i = 0; i < 4; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				int a = pyramidSide[i][j];
				int b = pyramidSide[i][(j + 1) % 3];
				Vec3f p0 = MVP * Vec3f(pyramidVerts[a][0], pyramidVerts[a][1], pyramidVerts[a][2]);
				Vec3f p1 = MVP * Vec3f(pyramidVerts[b][0], pyramidVerts[b][1], pyramidVerts[b][2]);
				line(p0, p1, image, yellow);
			}
		}
	}

	// =====================================================================
	// (2) 立方体：先在模型坐标系里绕 Y 轴逆时针旋转 15°，再沿 X 轴正方向平移 1，画成绿色
	//     T * R * S0：顶点先缩放，然后绕 Y 轴转，最后才平移
	//     旋转后能同时看到两个侧面，配合透视投影就形成了两点透视的效果
	// =====================================================================
	{
		Matrix M   = translation(Vec3f(1.0f, 0.0f, 0.0f)) * rotation_y(15.0f) * S0;
		Matrix MVP = ViewPort * Projection * M;

		for (int i = 0; i < 6; i++)
		{
			for (int j = 0; j < 4; j++)
			{
				int a = cubeFaces[i][j];
				int b = cubeFaces[i][(j + 1) % 4];
				Vec3f p0 = MVP * Vec3f(cubeVerts[a][0], cubeVerts[a][1], cubeVerts[a][2]);
				Vec3f p1 = MVP * Vec3f(cubeVerts[b][0], cubeVerts[b][1], cubeVerts[b][2]);
				line(p0, p1, image, green);
			}
		}
	}

	/********** End **********/

	image.flip_vertically(); // i want to have the origin at the left bottom corner of the image
	image.write_png_file("../img_step1/test.png");
	return 0;
}
