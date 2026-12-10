#pragma once
#include <vector>
#include <cstdio>
struct PNGColor {
    unsigned char r, g, b, a;
    PNGColor() : r(0), g(0), b(0), a(255) {}
    PNGColor(unsigned char R, unsigned char G, unsigned char B, unsigned char A) : r(R), g(G), b(B), a(A) {}
};
struct PNGImage {
    enum Kind { RGB, RGBA };
    int w, h;
    std::vector<unsigned char> px;
    PNGImage(int W, int H, Kind) : w(W), h(H), px((size_t)W * H * 4, 0) {}
    void init(const PNGColor& c) {
        for (int i = 0; i < w * h; i++) { px[4*i]=c.r; px[4*i+1]=c.g; px[4*i+2]=c.b; px[4*i+3]=c.a; }
    }
    void set(int x, int y, const PNGColor& c) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        int i = y * w + x;
        px[4*i]=c.r; px[4*i+1]=c.g; px[4*i+2]=c.b; px[4*i+3]=c.a;
    }
    void flip_vertically() {
        for (int y = 0; y < h / 2; y++)
            for (int x = 0; x < w; x++)
                for (int k = 0; k < 4; k++) {
                    unsigned char t = px[4*(y*w+x)+k];
                    px[4*(y*w+x)+k] = px[4*((h-1-y)*w+x)+k];
                    px[4*((h-1-y)*w+x)+k] = t;
                }
    }
    void write_png_file(const char* p) {
        FILE* f = fopen(p, "wb");
        if (f) { fwrite(px.data(), 1, px.size(), f); fclose(f); }
    }
};
