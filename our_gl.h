#include "tgaimage.h"
#include "geometry.h"

void lookat(vec3 camera,vec3 center,vec3 up);
void line(int ax, int ay, int bx, int by, TGAImage &image, TGAColor color);
void persp(double f);
void viewport(int x,int y,int w,int h);
void init_zbuffer(int width,int height);
double sign_area(int ax, int ay, int bx, int by, int cx, int cy);

struct IShader{
    static TGAColor sample2D(const TGAImage &img, const vec2 &uvf) {
        return img.get(uvf[0] * img.width(), uvf[1] * img.height());
    }
    virtual std::pair<bool,TGAColor> fragment(const vec3 bar) = 0;//返回值: std::pair<bool,TGAColor> //函数名：fragment//接受一个 vec3 参数（重心坐标）(alpha,beta,gamma )
//片段着色器
};
typedef vec4 Triangle[3];   //创建一个名为 Triangle 的新类型，它表示 vec4 类型的、长度为 3 的数组。
void rasterize_triangle(Triangle& clip, IShader &shader,TGAImage &image);