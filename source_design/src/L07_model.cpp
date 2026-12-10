// ============================================================================
//  L07_model.cpp —— OBJ 解析与程序化建模
// ============================================================================

#include "L07_model.h"

#include <cstdlib>     // std::atoi
#include <fstream>     // 读文件
#include <sstream>     // 逐行拆词

namespace cg {

namespace {

// OBJ 的一个角点：一个面顶点由 "顶点/纹理/法线" 三个下标组成，缺省用 -1 表示。
struct ObjCorner {
    int p = -1;   // 位置下标（0 基）
    int t = -1;   // 纹理下标（0 基）
    int n = -1;   // 法线下标（0 基）
};

// 把 OBJ 的下标转成 0 基：正数是 1 基，负数是相对末尾倒数。
int resolve_index(int raw, int count) {
    if (raw > 0)  return raw - 1;          // 正数：1 基转 0 基
    if (raw < 0)  return count + raw;      // 负数：-1 表示最后一个
    return -1;                             // 0 视为缺省
}

// 解析 "a"、"a/b"、"a//c"、"a/b/c" 四种写法。
ObjCorner parse_corner(const std::string& token) {
    ObjCorner c;                                    // 结果
    int slash = 0;                                  // 已遇到的斜杠数
    std::string buf;                                // 当前数字缓冲
    for (size_t i = 0; i <= token.size(); ++i) {    // 多循环一次以收尾
        char ch = (i < token.size()) ? token[i] : '/';   // 末尾补一个分隔符
        if (ch == '/') {                            // 遇到分隔符
            int v = buf.empty() ? 0 : std::atoi(buf.c_str());  // 空段按 0 处理
            if (slash == 0) c.p = v;                // 第一段是位置
            else if (slash == 1) c.t = v;           // 第二段是纹理
            else c.n = v;                           // 第三段是法线
            ++slash;                                // 进入下一段
            buf.clear();                            // 清空缓冲
        } else {
            buf.push_back(ch);                      // 累积数字
        }
    }
    return c;
}

}  // namespace

Model Model::load_obj(const std::filesystem::path& path) {
    std::ifstream ifs(path);                        // filesystem::path 保证中文路径可读
    if (!ifs.is_open()) return Model{};             // 打不开就返回空模型
    std::stringstream ss;                           // 把整个文件读进来
    ss << ifs.rdbuf();                              // 一次读完，避免逐行 IO
    return from_obj_text(ss.str());                 // 复用文本解析
}

Model Model::from_obj_text(const std::string& text) {
    std::vector<Vec3f> positions;                   // v
    std::vector<Vec3f> normals;                     // vn
    std::vector<Vec2f> uvs;                         // vt
    Model model;                                    // 输出模型

    std::istringstream in(text);                    // 按行解析
    std::string line;                               // 当前行
    while (std::getline(in, line)) {                // 逐行读取
        if (line.empty() || line[0] == '#') continue;   // 空行与注释跳过
        std::istringstream ls(line);                // 拆词
        std::string tag;                            // 行首关键字
        ls >> tag;                                  // 取关键字

        if (tag == "v") {                           // 顶点位置
            float x, y, z;                          // 三个分量
            ls >> x >> y >> z;                      // 读取
            positions.push_back(Vec3f(x, y, z));    // 存入
        } else if (tag == "vn") {                   // 顶点法线
            float x, y, z;                          // 三个分量
            ls >> x >> y >> z;                      // 读取
            normals.push_back(Vec3f(x, y, z));      // 存入
        } else if (tag == "vt") {                   // 纹理坐标
            float u, v;                             // 两个分量
            ls >> u >> v;                           // 读取
            uvs.push_back(Vec2f(u, v));             // 存入
        } else if (tag == "f") {                    // 面
            std::vector<ObjCorner> corners;         // 该面的所有角点
            std::string tok;                        // 角点文本
            while (ls >> tok) {                     // 逐个角点
                ObjCorner c = parse_corner(tok);    // 解析
                c.p = resolve_index(c.p, static_cast<int>(positions.size()));  // 转 0 基
                c.t = resolve_index(c.t, static_cast<int>(uvs.size()));        // 转 0 基
                c.n = resolve_index(c.n, static_cast<int>(normals.size()));    // 转 0 基
                corners.push_back(c);               // 收集
            }

            // 扇形三角化：以第 0 个角点为公共顶点，依次连 (0, i, i+1)
            for (size_t i = 1; i + 1 < corners.size(); ++i) {
                Triangle tri;                       // 新三角形
                const ObjCorner* src[3] = {&corners[0], &corners[i], &corners[i + 1]};
                for (int k = 0; k < 3; ++k) {       // 填三个顶点
                    Vertex& v = tri.v[k];           // 目标顶点
                    if (src[k]->p >= 0) v.pos = positions[src[k]->p];   // 位置
                    if (src[k]->n >= 0) v.normal = normals[src[k]->n];  // 法线
                    if (src[k]->t >= 0) v.uv = uvs[src[k]->t];          // 纹理
                }
                model.tris.push_back(tri);          // 收进模型
            }
        }
    }

    // 若文件未提供法线，用面法线补齐（保证后续光照有可用的 N）
    for (Triangle& tri : model.tris) {
        if (length(tri.v[0].normal) < 1e-6f) {      // 缺法线
            Vec3f fn = normalize(cross(tri.v[1].pos - tri.v[0].pos,
                                       tri.v[2].pos - tri.v[0].pos));  // 叉积求面法线
            tri.v[0].normal = fn;                   // 三个顶点共用
            tri.v[1].normal = fn;
            tri.v[2].normal = fn;
        }
    }
    return model;
}

Model Model::make_cube(float half) {
    Model m;                                        // 结果
    const Vec3f n[6] = {                            // 六个面的法线
        Vec3f( 0,  0,  1), Vec3f( 0,  0, -1),       // 前、后
        Vec3f( 1,  0,  0), Vec3f(-1,  0,  0),       // 右、左
        Vec3f( 0,  1,  0), Vec3f( 0, -1,  0),       // 上、下
    };
    for (int f = 0; f < 6; ++f) {                   // 逐个面
        Vec3f nn = n[f];                            // 当前面法线
        Vec3f u = (std::abs(nn.y) > 0.9f) ? Vec3f(0, 0, 1) : Vec3f(0, 1, 0);  // 任选一个不平行方向
        Vec3f right = normalize(cross(u, nn));      // 面内右方向
        Vec3f up = cross(nn, right);                // 面内上方向
        Vec3f c = nn * half;                        // 面中心
        Vec3f p0 = c - right * half - up * half;    // 四个角点
        Vec3f p1 = c + right * half - up * half;
        Vec3f p2 = c + right * half + up * half;
        Vec3f p3 = c - right * half + up * half;

        auto mk = [&](const Vec3f& p, float tu, float tv) {   // 造一个带法线与 UV 的顶点
            Vertex v; v.pos = p; v.normal = nn; v.uv = Vec2f(tu, tv); return v;
        };
        Vertex a = mk(p0, 0, 1), b = mk(p1, 1, 1), c2 = mk(p2, 1, 0), d = mk(p3, 0, 0);
        m.tris.push_back(Triangle{{a, b, c2}});      // 第一个三角形
        m.tris.push_back(Triangle{{a, c2, d}});      // 第二个三角形
    }
    return m;
}

Model Model::make_plane(float half) {
    Model m;                                        // 结果
    // 四个角点。平面位于 y = 0，法线统一朝上。
    // 取 h 为半边长，则 x、z 都在 [-half, half] 内。
    auto mk = [&](float x, float z, float u, float v) {   // 由平面坐标 + UV 造顶点
        Vertex vt;
        vt.pos = Vec3f(x, 0.0f, z);                 // y 恒为 0：水平地面
        vt.normal = Vec3f(0.0f, 1.0f, 0.0f);        // 法线朝上
        vt.uv = Vec2f(u, v);                        // 纹理坐标
        return vt;
    };
    Vertex p00 = mk(-half, -half, 0.0f, 0.0f);      // 左后
    Vertex p10 = mk( half, -half, 1.0f, 0.0f);      // 右后
    Vertex p11 = mk( half,  half, 1.0f, 1.0f);      // 右前
    Vertex p01 = mk(-half,  half, 0.0f, 1.0f);      // 左前

    // 绕向与立方体/球体保持一致：cross(b-a, c-a) 得到 +y，即朝上、面向观察者。
    // 拆成两个三角形即可；细分越少，单三角形跨越的深度越大，
    // 透视校正与仿射插值的差异才越明显。
    m.tris.push_back(Triangle{{p00, p11, p10}});    // 第一个三角形
    m.tris.push_back(Triangle{{p00, p01, p11}});    // 第二个三角形
    return m;
}

Model Model::make_sphere(float radius, int slices, int stacks) {
    Model m;                                        // 结果
    const float pi = kPi;                           // 圆周率
    for (int i = 0; i < stacks; ++i) {              // 逐条纬带
        float v0 = static_cast<float>(i) / stacks;              // 上边界参数
        float v1 = static_cast<float>(i + 1) / stacks;          // 下边界参数
        float phi0 = (v0 - 0.5f) * pi;                          // 纬度角
        float phi1 = (v1 - 0.5f) * pi;
        for (int j = 0; j < slices; ++j) {          // 逐条经线
            float u0 = static_cast<float>(j) / slices;          // 左边界参数
            float u1 = static_cast<float>(j + 1) / slices;      // 右边界参数
            float th0 = u0 * 2.0f * pi;                         // 经度角
            float th1 = u1 * 2.0f * pi;

            auto at = [&](float phi, float th, float u, float v) {  // 由球面参数得到顶点
                Vec3f dir(std::cos(phi) * std::cos(th),             // x
                          std::sin(phi),                            // y
                          std::cos(phi) * std::sin(th));            // z
                Vertex vt; vt.pos = dir * radius;                   // 位置
                vt.normal = dir;                                    // 球面法线就是方向
                vt.uv = Vec2f(u, v);                                // 纹理坐标
                return vt;
            };

            Vertex a = at(phi0, th0, u0, v0);       // 四角顶点
            Vertex b = at(phi0, th1, u1, v0);
            Vertex c = at(phi1, th1, u1, v1);
            Vertex d = at(phi1, th0, u0, v1);
            // 绕向必须与"法线朝外 + 背面剔除"一致：按 a->c->b 与 a->d->c 连，
            // 从球外看是逆时针。写成 a->b->c 会把内壁当成正面渲染出来。
            m.tris.push_back(Triangle{{a, c, b}});  // 第一个三角形
            m.tris.push_back(Triangle{{a, d, c}});  // 第二个三角形
        }
    }
    return m;
}

}  // namespace cg
