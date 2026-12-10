#include <vector>
#include <cmath>
#include <algorithm>
#include <iostream>
#include "model.h"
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

	Model *model = NULL;
	const int width = 800;
	const int height = 800;
	const int depth = 255;


	//generate some image
	PNGImage image(width, height, PNGImage::RGBA); //Error when RGB because lodepng_get_raw_size_lct(w, h, colortype, bitdepth) > in.size() in encode
	image.init(black);
	model = new Model("cube.obj");

	Vec3f eye(0, 0, 4);
	Vec3f center(0, 0, 0);
	Matrix ModelView = Matrix::identity(4);
	Matrix Projection = projection(eye, center);
	Matrix ViewPort = viewport(width / 4, width / 4, width / 2, height / 2, depth);

	for (int i = 0; i < model->nfaces(); i++)
	{
		std::vector<int> face = model->face(i);
		for (int j = 0; j < (int)face.size(); j++)
		{
			Vec3f wp0 = model->vert(face[j]);
			Vec3f wp1 = model->vert(face[(j + 1) % face.size()]);

			Matrix S0 = scale(0.4, 0.4, 0.4);
			Vec3f swp0 = S0 * wp0;
			Vec3f swp1 = S0 * wp1;
            // Please add the code here
            /********** Begin ********/

			// 三个立方体的横向偏移 -1.2 / 0 / +1.2
			float t[3] = { -1.2f, 0.0f, 1.2f };

			// ================= (3) 红色：只靠模型变换产生两点透视 =================
			// 先绕 y 轴逆时针转 45°（此时能看到两个侧面），再沿 y 轴上移 1.2，
			// 然后复制三份、分别沿 x 轴左右移 ±1.2。
			// 矩阵写成 T * R：R 在里层先作用，即「先旋转、后平移」。
			Matrix RY45 = rotation_y(45.0f);
			for (int k = 0; k < 3; k++)
			{
				Matrix M = translation(Vec3f(t[k], 1.2f, 0.0f)) * RY45;
				Vec3f rp0 = ViewPort * Projection * M * swp0;
				Vec3f rp1 = ViewPort * Projection * M * swp1;
				line(rp0, rp1, image, red);
			}

			// ================= (4) 绿色：先模型变换，再观察变换 =================
			// 相机 eye 沿 y 轴转 -45°：(0,0,4) -> (-2.828, 0, 2.828)
			// eye 的 x、y 分量为 0，所以旋转后只剩 rotation_y 第 3 列乘 eye.z。
			Matrix RYE = rotation_y(-45.0f);
			Vec3f eye2(RYE[0][2] * eye.z, RYE[1][2] * eye.z, RYE[2][2] * eye.z);
			Matrix ModelView2 = lookat(eye2, center, Vec3f(0, 1, 0));

			// 链式顺序 ViewPort * Projection * ModelView2 * M —— 顶点先做模型平移，再进相机
			for (int k = 0; k < 3; k++)
			{
				Matrix M = translation(Vec3f(t[k], 0.0f, 0.0f));
				Vec3f gp0 = ViewPort * Projection * ModelView2 * M * swp0;
				Vec3f gp1 = ViewPort * Projection * ModelView2 * M * swp1;
				line(gp0, gp1, image, green);
			}

			// ================= (5) 黄色：先观察变换，再模型变换 =================
			// 与 (4) 唯一的区别是 M 与 ModelView2 互换了位置：
			// ViewPort * Projection * M * ModelView2 —— 顶点先进相机坐标系，
			// 之后的平移作用在「相机坐标」而非世界坐标上，所以结果不同。
			for (int k = 0; k < 3; k++)
			{
				Matrix M = translation(Vec3f(t[k], -1.2f, 0.0f));
				Vec3f yp0 = ViewPort * Projection * M * ModelView2 * swp0;
				Vec3f yp1 = ViewPort * Projection * M * ModelView2 * swp1;
				line(yp0, yp1, image, yellow);
			}

            /********** End ********/
		}
	}

	image.flip_vertically(); // i want to have the origin at the left bottom corner of the image
	image.write_png_file("../img_step2/test.png");
	delete model;
	return 0;
}
