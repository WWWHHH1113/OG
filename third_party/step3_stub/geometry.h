#pragma once
#include <cmath>
template <typename T> struct Vec3 {
    T x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(T xx, T yy, T zz) : x(xx), y(yy), z(zz) {}
    template <typename U> Vec3(const Vec3<U>& v) : x((T)v.x), y((T)v.y), z((T)v.z) {}
    T& operator[](int i) { return i == 0 ? x : (i == 1 ? y : z); }
    const T& operator[](int i) const { return i == 0 ? x : (i == 1 ? y : z); }
};
typedef Vec3<float> Vec3f;
typedef Vec3<int> Vec3i;
struct Matrix {
    float m[4][4];
    static Matrix identity(int n) {
        Matrix r;
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                r.m[i][j] = (i == j) ? 1.f : 0.f;
        return r;
    }
    float* operator[](int i) { return m[i]; }
    const float* operator[](int i) const { return m[i]; }
};
inline Vec3f operator*(const Matrix& A, const Vec3f& v) {
    Vec3f r;
    for (int i = 0; i < 3; i++)
        r[i] = A.m[i][0] * v.x + A.m[i][1] * v.y + A.m[i][2] * v.z + A.m[i][3];
    return r;
}
inline Matrix operator*(const Matrix& A, const Matrix& B) {
    Matrix r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) {
            r.m[i][j] = 0.f;
            for (int k = 0; k < 4; k++) r.m[i][j] += A.m[i][k] * B.m[k][j];
        }
    return r;
}
