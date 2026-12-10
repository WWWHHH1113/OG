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

Matrix lookat(Vec3f eye, Vec3f center, Vec3f up) {
	Matrix res = Matrix::identity(4);

	Vec3f z(eye.x - center.x, eye.y - center.y, eye.z - center.z);
	float len = sqrt(z.x * z.x + z.y * z.y + z.z * z.z);
	z = Vec3f(z.x / len, z.y / len, z.z / len);

	Vec3f x(up.y * z.z - up.z * z.y,
	        up.z * z.x - up.x * z.z,
	        up.x * z.y - up.y * z.x);
	len = sqrt(x.x * x.x + x.y * x.y + x.z * x.z);
	x = Vec3f(x.x / len, x.y / len, x.z / len);

	Vec3f y(z.y * x.z - z.z * x.y,
	        z.z * x.x - z.x * x.z,
	        z.x * x.y - z.y * x.x);

	res[0][0] = x.x; res[0][1] = x.y; res[0][2] = x.z;
	res[1][0] = y.x; res[1][1] = y.y; res[1][2] = y.z;
	res[2][0] = z.x; res[2][1] = z.y; res[2][2] = z.z;
	return res;
}

Matrix viewport(int x, int y, int w, int h, int depth) {
	Matrix res = Matrix::identity(4);
	// Please add the code here
	/********** Begin ********/

	// 把 [-1,1]^3 线性映射到 [x, x+w] × [y, y+h] × [0, depth]：
	//   缩放：边长 2 对应 w / h / depth，所以比例是 w/2、h/2、depth/2；
	//   平移：立方体中心 0 要落到每个区间的中点。
	res[0][0] = w / 2.f;
	res[0][3] = x + w / 2.f;
	res[1][1] = h / 2.f;
	res[1][3] = y + h / 2.f;
	res[2][2] = depth / 2.f;
	res[2][3] = depth / 2.f;

	/********** End **********/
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
	const int width = 500;
	const int height = 500;
	const int depth = 255;

	// Please add the code here
	/********** Begin ********/
	Vec3f eye(0, 1.5, 4);
	Vec3f center(0, 0, 0);
	Matrix ModelView = lookat(eye, center, Vec3f(0, 1, 0));

	Matrix Projection = Matrix::projection(eye, center);
	Matrix ViewPort = viewport(width / 4, height / 4, width / 2, height / 2, depth);

	/********** End **********/

	//generate some image
	PNGImage image(width, height, PNGImage::RGBA); //Error when RGB because lodepng_get_raw_size_lct(w, h, colortype, bitdepth) > in.size() in encode
	image.init(black);
	model = new Model("cube.obj");

	for (int i = 0; i < model->nfaces(); i++)
	{
		std::vector<int> face = model->face(i);
		for (int j = 0; j < (int)face.size(); j++)
		{
			Vec3f wp0 = model->vert(face[j]);
			Vec3f wp1 = model->vert(face[(j + 1) % face.size()]);

			Matrix S0 = scale(0.5, 0.5, 0.5);
			Vec3f swp0 = S0 * wp0;
			Vec3f swp1 = S0 * wp1;

			Vec3f sp0 = ViewPort * Projection * ModelView * swp0;
			Vec3f sp1 = ViewPort * Projection * ModelView * swp1;
			line(sp0, sp1, image, red);
		}
	}

	image.flip_vertically(); // i want to have the origin at the left bottom corner of the image
	image.write_png_file("../img_step3/test.png");
	delete model;
	return 0;
}
