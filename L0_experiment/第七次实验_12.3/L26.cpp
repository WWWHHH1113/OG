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

    // 绘制视口分隔线
    Vec3f x1(0.f, height / 2, 0.f), x2(width, height / 2, 0.f);
    Vec3f y1(width / 2, 0.f, 0.f), y2(width / 2, height, 0.f);
    line(x1, x2, image, red);
    line(y1, y2, image, green);
    for (int i = 0; i < model->nfaces(); i++)
    {
        std::vector<int> face = model->face(i);
        for (int j = 0; j < (int)face.size(); j++)
        {
            Vec3f wp0 = model->vert(face[j]);
            Vec3f wp1 = model->vert(face[(j + 1) % face.size()]);
            Matrix S0 = scale(0.5, 0.4, 0.3);
            Vec3f swp0 = S0 * wp0;
            Vec3f swp1 = S0 * wp1;
            // Please add the code here
            /********** Begin ********/

            // 四个视口：宽、高各取窗口的一半。
            // 视口坐标里 y 向上，而最后 image.flip_vertically() 会把上下翻过来，
            // 所以从 height/2 起的那两个视口，翻转后显示在图片的上半部分。
            Matrix ViewPort  = viewport(0,        height / 2, width / 2, height / 2, depth); // 第一：左上（白）
            Matrix ViewPort1 = viewport(width / 2, height / 2, width / 2, height / 2, depth); // 第二：右上（绿）
            Matrix ViewPort2 = viewport(0,        0,          width / 2, height / 2, depth); // 第三：左下（红）
            Matrix ViewPort3 = viewport(width / 2, 0,          width / 2, height / 2, depth); // 第四：右下（黄）

            Vec3f p0, p1;

            // ===== (3) 白：沿 Z 轴向 XOY 平面正投影，再视口变换 =====
            Matrix PZ = Matrix::identity(4);
            PZ[2][2] = 0.0f;
            p0 = ViewPort * PZ * swp0;
            p1 = ViewPort * PZ * swp1;
            line(p0, p1, image, white);

            // ===== (4) 绿：沿 X 轴向 YOZ 平面正投影，再绕 Y 顺时针 90°，再视口变换 =====
            Matrix PX = Matrix::identity(4);
            PX[0][0] = 0.0f;
            p0 = ViewPort1 * rotation_y(-90.0f) * PX * swp0;
            p1 = ViewPort1 * rotation_y(-90.0f) * PX * swp1;
            line(p0, p1, image, green);

            // ===== (5) 红：沿 Y 轴向 XOZ 平面正投影，再绕 X 逆时针 90°，再视口变换 =====
            Matrix PY = Matrix::identity(4);
            PY[1][1] = 0.0f;
            p0 = ViewPort2 * rotation_x(90.0f) * PY * swp0;
            p1 = ViewPort2 * rotation_x(90.0f) * PY * swp1;
            line(p0, p1, image, red);

            // ===== (6) 黄：绕 Y 顺时针 45°，再做透视投影，再视口变换 =====
            Matrix ModelView3 = rotation_y(-45.0f);
            Matrix Projection3 = projection(eye, center);
            p0 = ViewPort3 * Projection3 * ModelView3 * swp0;
            p1 = ViewPort3 * Projection3 * ModelView3 * swp1;
            line(p0, p1, image, yellow);

            /************End**********/
        }
    }
    image.flip_vertically(); // i want to have the origin at the left bottom corner of the image
    image.write_png_file("../img_step4/test.png");
    delete model;
    return 0;
}
