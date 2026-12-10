#pragma once
#include <vector>
#include "geometry.h"
struct Model {
    std::vector<Vec3f> verts_;
    std::vector<std::vector<int> > faces_;
    Model(const char*) {
        float s[2] = {-1.f, 1.f};
        for (int i = 0; i < 2; i++)
            for (int j = 0; j < 2; j++)
                for (int k = 0; k < 2; k++)
                    verts_.push_back(Vec3f(s[i], s[j], s[k]));
        int f[6][4] = {{0,1,3,2},{4,6,7,5},{0,4,5,1},{2,3,7,6},{0,2,6,4},{1,5,7,3}};
        for (int i = 0; i < 6; i++) {
            std::vector<int> face;
            for (int j = 0; j < 4; j++) face.push_back(f[i][j]);
            faces_.push_back(face);
        }
    }
    int nverts() const { return (int)verts_.size(); }
    int nfaces() const { return (int)faces_.size(); }
    Vec3f vert(int i) const { return verts_[i]; }
    std::vector<int> face(int i) const { return faces_[i]; }
};
