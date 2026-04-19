#include <cmath>
#include "tgaimage.h"
#include <iostream>
#include <tuple>
#include "geometry.h"
#include "model.h"
#include "our_gl.h"
#include <random>
#include <algorithm>
////z深度的范围是-1，1.相机没有限制。但是可能经过mvp变换超过此范围的溢出变小
// constexpr TGAColor white   = {255, 255, 255, 255}; // attention, BGRA order
// constexpr TGAColor green   = {  0, 255,   0, 255};
// constexpr TGAColor red     = {  0,   0, 255, 255};
// constexpr TGAColor blue    = {255, 128,  64, 255};//TGAColor是个类型
// constexpr TGAColor yellow  = {  0, 200, 255, 255};//constexpr：C++11 关键字，表示 “编译期常量”，这些颜色值在编译时就确定，运行时不可修改；
TGAColor white = {255, 255, 255, 255}; // attention, BGRA order
TGAColor green = {0, 255, 0, 255};
TGAColor red = {0, 0, 255, 255};
TGAColor blue = {255, 128, 64, 255};  // TGAColor是个类型
TGAColor yellow = {0, 200, 255, 255}; // constexpr：C++11 关键字，表示 “编译期常量”，这些颜色值在编译时就确定，运行时不可修改；
constexpr vec3 light{1, 1, 1};        // light source
constexpr int width = 800;
constexpr int height = 800; // 屏幕大小

constexpr int shadoww = 8000; // shadow map buffer size
constexpr int shadowh = 8000;

constexpr vec3 camera{-1, 0, 2}; // camera position
constexpr vec3 center{0, 0, 0};  // camera direction
constexpr vec3 up{0, 1, 0};      // camera up vector
// 三、不加 constexpr 会怎样？（无功能问题，仅丢失优化）
// 对于你这段代码的简单场景，不加 constexpr 只有两个小影响：
// 运行期分配内存：white 等变量会在程序运行时占用栈内存（虽然占用极小，几乎可忽略）；
// 无编译期校验：如果不小心写了修改颜色值的代码（比如 white.r = 0;），编译器不会报错（除非加了 const），运行时可能导致颜色错误；
// 无性能损失：因为颜色值是固定字面量，现代编译器会自动优化，实际运行效率和加 constexpr 几乎无区别。

extern mat<4, 4> mv, p, vp; // our_gl.cpp的全局变量
extern vector<double> zbuffer;

struct RandomShader : IShader
{
    model &m; // 引用加载的3D模型数据避免复制整个模型数据
    TGAColor color = {};
    vec3 tri[3];                              //// 相机坐标系下的三角形顶点
    RandomShader(model &model) : m(model) {}; // 构造函数初始化引用成员
    virtual vec4 vertex(int iface, int nthvert)
    {
        vec3 v = m.vert(iface, nthvert);
        vec4 gl_Position = mv * vec4{v.x, v.y, v.z, 1.}; // 模拟opengl的gl_Position(经过mv变换)
        tri[nthvert] = gl_Position.xyz();                // 保存相机坐标系下的三角形顶点
        return p * gl_Position;                          // 返回裁剪坐标
        /// 物体坐标系 → 世界坐标系 → 相机坐标系 → 裁剪坐标系 → NDC → 屏幕坐标系
        //       ↓           ↓           ↓           ↓         ↓         ↓
        //   模型变换     视图变换     投影变换     透视除法   视口变换
    }
    virtual std::pair<bool, TGAColor> fragment(const vec3 bar)
    {

        return {false, color}; // 没测试默认不丢弃
    }
};
struct BlackShader : IShader
{
    model &m;                                // 引用加载的3D模型数据避免复制整个模型数据
                                             //// 相机坐标系下的三角形顶点
    BlackShader(model &model) : m(model) {}; // 构造函数初始化引用成员
    virtual vec4 vertex(int iface, int nthvert)
    {
        vec3 v = m.vert(iface, nthvert);
        vec4 gl_Position = mv * vec4{v.x, v.y, v.z, 1.}; // 模拟opengl的gl_Position(经过mv变换)

        return p * gl_Position; // 返回裁剪坐标
        /// 物体坐标系 → 世界坐标系 → 相机坐标系 → 裁剪坐标系 → NDC → 屏幕坐标系
        //       ↓           ↓           ↓           ↓         ↓         ↓
        //   模型变换     视图变换     投影变换     透视除法   视口变换
    }
    virtual std::pair<bool, TGAColor> fragment(const vec3 bar)
    {

        return {false, {255, 255, 255, 255}}; // 没测试默认不丢弃
    }
};
struct ToonShader : IShader
{
    model &m;                                // 引用加载的3D模型数据避免复制整个模型数据
                                             //// 相机坐标系下的三角形顶点
    vec4 l;
    TGAColor color;  
    vec4 vary_nrm[3];                     
    ToonShader(vec3 light,TGAColor c,model &model) : m(model) {
        l=normalized(mv * vec4{light.x, light.y, light.z, 0.0});
color=c;
    }; // 构造函数初始化引用成员
    virtual vec4 vertex(int iface, int nthvert)
    {
        vec3 v = m.vert(iface, nthvert);
        vary_nrm[nthvert]=mv.invert_transpose()*m.normal(iface,nthvert);
        vec4 gl_Position = mv * vec4{v.x, v.y, v.z, 1.}; // 模拟opengl的gl_Position(经过mv变换)

        return p * gl_Position; // 返回裁剪坐标
        /// 物体坐标系 → 世界坐标系 → 相机坐标系 → 裁剪坐标系 → NDC → 屏幕坐标系
        //       ↓           ↓           ↓           ↓         ↓         ↓
        //   模型变换     视图变换     投影变换     透视除法   视口变换
    }
    virtual std::pair<bool, TGAColor> fragment(const vec3 bar)
    {
vec4 n=bar.x*vary_nrm[0]+bar.y*vary_nrm[1]+bar.z*vary_nrm[2];
double amibent=0.15;
double diffuse=max(0.,l*n);//cross(l,n)越大代表收光线直照
double intensity=amibent+diffuse;
if(intensity>0.33){
if(intensity>0.66){
intensity=1;
}else{
    intensity=0.66;
}
}else{
    intensity=0.33;
}
TGAColor  gl_FragColor;
     for (int channel : {0,1,2})
            gl_FragColor[channel] = std::min<int>(255, color[channel]*intensity);
        return {false,gl_FragColor}; // 没测试默认不丢弃
    }
};
struct BlingPhoneShader : IShader // 对每一个三角形应用此着色器
{
    model &m; // 引用加载的3D模型数据避免复制整个模型数据
    // TGAColor color = {};
    vec4 l ; // 光源方向
    vec4 tri[3];        //// 相机坐标系下的三角形顶点
    vec4 varing_nrm[3]; // mv变换后的三点法线
    vec2 UV[3];         // 三点法线贴图的uv坐标
    BlingPhoneShader(vec3 light, model &model) : m(model)
    {
        //         1. 法线（Normal）需要逆转置
        // 原因：法线必须保持与表面垂直

        // 2. 光线方向（Light Direction）直接用矩阵变换
        // 原因：光线方向是自由空间中的方向，不附着于表面

        // 不需要保持与任何表面的特殊几何关系

        // 只需保持正确的方向性
        l = normalized(mv * vec4{light.x, light.y, light.z, 0.0});
    }; // 构造函数初始化引用成员
    virtual vec4 vertex(int iface, int nthvert)
    {
        vec3 v = m.vert(iface, nthvert);
        vec4 nrm = m.normal(iface, nthvert); // 插值法线暂时不用，用法线纹理
        UV[nthvert] = m.uv(iface, nthvert);
        varing_nrm[nthvert] = mv.invert_transpose() * nrm; // 法线向量w=0,向量第4维都是0
        vec4 gl_Position = mv * vec4{v.x, v.y, v.z, 1.};   // 模拟opengl的gl_Position(经过mv变换)
        tri[nthvert] = gl_Position;                        // 保存相机坐标系下的三角形顶点
        return p * gl_Position;                            // 返回裁剪坐标
    }
    virtual std::pair<bool, TGAColor> fragment(const vec3 bar)
    {
        TGAColor gl_FragColor = {255, 255, 255, 255}; // 黑白
                                                      // vec3 n=normalized(cross(tri[2]-tri[0],tri[2]-tri[1]));//法线,叉乘出法线

        // // 三点变换后的法线插值出法线
        vec4 n1 = normalized(bar.x * varing_nrm[0] + bar.y * varing_nrm[1] + bar.z * varing_nrm[2]);

        // //全局法线贴图插值坐标找法线
        vec2 uv = UV[0] * bar.x + UV[1] * bar.y + UV[2] * bar.z;    // 找到插值uv坐标
        gl_FragColor = sample2D(m.diffuse(), uv);                   // 漫反射贴图采样
        vec4 n2 = normalized(mv.invert_transpose() * m.normal(uv)); // 法线纹理获取法线(这里是切空间)

        // //切空间法线贴图插值法线
        mat<2, 4> E = {tri[2] - tri[1], tri[2] - tri[0]};
        mat<2, 2> U = {UV[2] - UV[1], UV[2] - UV[0]};
        mat<2, 4> TB = U.invert() * E;

        mat<4, 4> D = {TB[0], TB[1], n1, {0, 0, 0, 1}}; // 切空间                                    /////////////////////////////////////
        vec4 T_n = D.invert_transpose() * n2;           // 切空间法线/////////////////////////////////////不懂原理
        vec4 r = normalized(T_n * (T_n * l) * 2 - l);   // 反射向量
        float ambient = 0.4;
        float diffuse = std::max(0.0, T_n * l);

        //         model.specular()：高光贴图（Specular Map）

        // 通常是单通道（灰度）贴图

        // 白色（255）表示高光强，黑色（0）表示无高光

        // 值在0~1之间
        float specular = (1 + 3.0 * sample2D(m.specular(), uv)[0] / 255.) * std::pow(std::max(r.z, 0.0), 35); // camera在z轴正方向,16控制
                                                                                                              // // 最终高光 = (基础强度 + 贴图增强) × 角度衰减
                                                                                                              //    ↓                    ↓
                                                                                                              // "强度控制"          "形状控制"
                                                                                                              // 这种幂律衰减是一种数学技巧，为大指数提供狭窄、紧密的高光（抛光金属、光面塑料）
                                                                                                              // . 对于较小的
                                                                                                              // 它对应于宽广、柔和的高光（哑光或磨损的表面）。
                                                                                                              // gl_FragColor =gl_FragColor * (amibient + 0.4 * diffuse + 0.5 * specular); // 表示明暗程度
        for (int channel : {0, 1, 2})
            gl_FragColor[channel] = std::min<int>(255, gl_FragColor[channel] * (ambient + diffuse + specular));
        return {false, gl_FragColor}; // 没测试默认不丢弃
    }
};
void drop_zbuffer(string filename, vector<double> &zbuffer, int width, int height)
{
    double minz = +1000.;
    double maxz = -1000.;
    double z;
    TGAImage depthimage(width, height, TGAImage::GRAYSCALE, {0, 0, 0, 0});
    for (int i = 0; i < width; i++)
    {
        for (int j = 0; j < height; j++)
        {
            z = zbuffer[i + j * width];
            if (z < -100.)
            {
                continue;
            } // 太远了不考虑
            minz = min(minz, z);
            maxz = max(maxz, z);
        }
    }

    for (int i = 0; i < width; i++)
    { // 归一化
        for (int j = 0; j < height; j++)
        {
            z = zbuffer[i + j * width];
            if (z < -100.)
            {
                continue;
            } // 太远了不涂色
            z = (z - minz) / (maxz - minz) * 255;
            depthimage.set(i, j, {z, 255, 255, 255});
        }
    }

    depthimage.write_tga_file(filename);
}

// void drop_zbuffer(std::string filename, std::vector<double> &zbuffer, int width, int height) {
//     TGAImage zimg(width, height, TGAImage::GRAYSCALE, {0,0,0,0});
//     double minz = +1000;
//     double maxz = -1000;
//     for (int x=0; x<width; x++) {
//         for (int y=0; y<height; y++) {
//             double z = zbuffer[x+y*width];
//             if (z<-100) continue;
//             minz = std::min(z, minz);
//             maxz = std::max(z, maxz);
//         }
//     }
//     for (int x=0; x<width; x++) {
//         for (int y=0; y<height; y++) {
//             double z = zbuffer[x+y*width];
//             if (z<-100) continue;
//             z = (z - minz)/(maxz-minz) * 255;
//             zimg.set(x, y, {z, 255, 255, 255});
//         }
//     }
//     zimg.write_tga_file(filename);
// }
void drop_mask(string filename, vector<bool> &mask, int width, int height)
{
    TGAImage mask_photo(width, height, TGAImage::GRAYSCALE);
    for (int i = 0; i < width; i++)
    {
        for (int j = 0; j < height; j++)
        {

            if (!mask[i + j * width])
            {
                continue;
            } // 太远了不涂色
            mask_photo.set(i, j, {255});
        }
    }
    cout << "drop mask" << endl;
    mask_photo.write_tga_file(filename);
}
using namespace std;
int main(int argc, char **argv)
{
    for (int i = 0; i < argc; i++)
    {
        cout << argv[i] << endl;
    }
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " obj/model.obj" << std::endl;
        return 1; // return 0代表「正常结束」，return 非0数字（1/2/3）代表「出错结束」，操作系统能识别这个状态。
    }

    TGAImage framebuffer(width, height, TGAImage::RGB,{177, 195, 209, 255}); // 长宽，格式
                                                        // TGAImage zbuffer(width, height, TGAImage::GRAYSCALE); // 长宽，格式
    // 加载模型

    lookat(camera, center, up); // moel变换结合到view矩阵里了
    persp(norm(camera - center));
    viewport(width / 16, height / 16, width * 7 / 8, height * 7 / 8);
    init_zbuffer(width, height);
    for (int num = 1; num < argc; num++)
    { // 多模型合成为一张图
        model m = model(argv[num]);
//  BlackShader shader(m);
// BlingPhoneShader shader(light,m);
ToonShader shader(light,{213,213,46,255},m);
        for (int i = 0; i < m.nfacets(); i++)
        {
            Triangle clip; // 即将被裁剪的三个点
           // BlingPhoneShader shader(light, m);
          
            for (int j = 0; j < 3; j++)
            {
                clip[j] = shader.vertex(i, j);
            }
            // TGAColor rnd;
            // for (int c = 0; c < 3; c++)
            //     rnd[c] = rand() % 255;
            // shader.color = rnd; // 每个面随机颜色
            // vec4 v1 = vp*(p*((mv*(m.vert(i, 0),1))));//vec3扩展成4维
            // vec4 v2 = vp*(p*((mv*(m.vert(i, 1),1))));
            // vec4 v3 = vp*(p*((mv*(m.vert(i, 2),1))));

            //   line(x1,y1,x2,y2,framebuffer,red);
            //   line(x2,y2,x3,y3,framebuffer,red);
            //   line(x3,y3,x1,y1,framebuffer,red);

            rasterize_triangle(clip, shader, framebuffer);
            // rasterize_triangle(x1, y1, z1, x2, y2, z2, x3, y3, z3, framebuffer, zbuffer);
        }
    }
    // for (int i = 0; i < m.nverts(); i++)
    // {
    //     vec3 v = m.vert(i);
    //     auto [ax, ay, az] = project(v);
    //     framebuffer.set(ax, ay, white);
    // }

    framebuffer.write_tga_file("framebuffer.tga");
    // zbuffer.write_tga_file("zbuffer.tga");
    drop_zbuffer("depth.tga", zbuffer, width, height);



    ///post-process toon
    double threshold=0.15;
    TGAImage framebuffer_toon=framebuffer;
 for (int i = 1; i < width-1; i++)
            {
                for (int j = 1; j < height-1; j++)
                {
//卷积
int Gx[3][3]={{-1,0,1},{-2,0,2},{-1,0,1}};//Gx：检测垂直边缘（水平方向的亮度变化）
int Gy[3][3]={{-1,-2,-1},{0,0,0},{1,2,1}};
vec2 sum={0.,0.};//gx,gy卷积结果
for(int a=-1;a<2;a++){
    for(int b=-1;b<2;b++){
       sum=sum+vec2{Gx[a+1][b+1]* zbuffer[i+a+(j+b)*width],Gy[a+1][b+1]* zbuffer[i+a+(j+b)*width]};
    }
}
if(norm(sum)>threshold){//是边界
framebuffer_toon.set(i,j,{0,0,0,255});
}
                  
                }
            }

framebuffer_toon.write_tga_file("framebuffer_toon.tga");         






//         // ssao
//         int nsample = 100;
//     double ao_radius = 0.1; // 采样范围

//     std::random_device rd;  // C++中的真随机数设备
//     std::mt19937 gen(rd()); // 创建一个叫 gen 的梅森旋转随机数引擎,用 rd() 的结果作为种子初始化这个引擎
//     uniform_real_distribution<double>dist(-ao_radius,ao_radius);

//     auto smoothstep=[](double edge0, double egde1, double x)
//     {
//         double t = std::clamp((x - edge0) / (egde1 - edge0),0.,1.);
//         return t * t * (3 - 2 * t);
//     };
// // #pragma omp parallel for
// //     for (int x = 0; x < width; x++)
// //     {
// //         for (int y = 0; y < height; y++)
// //         {
// //             double z = zbuffer[x + y * width];
// //             if (z < -100)
// //                 continue; // 背景不考虑

// //             vec4 fragment = vp.invert() * vec4{x, y, z, 1.0};
// //               double voter = 0.;
// //                 double vote = 0.;
// //             for (int n = 0; n < nsample; n++)
// //             {
              
// //                 vec4 p = vp * (fragment +vec4 {dist(gen), dist(gen), dist(gen), 0.});
           
// //             if (p.x < 0 || p.x >= width || p.y < 0 || p.y > height)
// //                 continue;
// //             double d = zbuffer[(int)p.x + (int)p.y * width];
// //             if (d > z + 5 * ao_radius)
// //                 continue;
// //             voter++;
// //                if (p.z < d)
// //                 vote++;
// //              }
         
// //             double ssao = smoothstep(0, 1, 1 - vote / voter * 0.4); // 0.4：阈值调节系数
// //             TGAColor color = framebuffer.get(x, y);
// //             framebuffer.set(x, y, {color[0] * ssao, color[1] * ssao, color[2] * ssao, color[3]});
            
// //             cout  << color[3];
// //         }
// //     }
// //    framebuffer.write_tga_file("framebuffer_ssao.tga");
//         //阴影
//         mat<4, 4> M_inverse = (vp * p * mv).invert();

//         // two-pass
//         vector<double> camera_zbuffer = zbuffer;
//          // std::vector<bool> mask(width*height, false);
//         std::vector<bool> mask(width*height, false);

//         {
//             // light pass即shadowmap
//             TGAImage shadowbuffer(shadoww, shadowh, TGAImage::RGB,{177, 195, 209, 255}); // 长宽，格式
//                                                                  // TGAImage zbuffer(width, height, TGAImage::GRAYSCALE); // 长宽，格式
//             // 加载模型

//             lookat(light, center, up); // moel变换结合到view矩阵里了
//             persp(norm(camera - center));
//             viewport(shadoww / 16, shadowh / 16, shadoww * 7 / 8, shadowh * 7 / 8);
//             init_zbuffer(shadoww, shadowh);
//             for (int num = 1; num < argc; num++)
//             { // 多模型合成为一张图
//                 model m = model(argv[num]);
//      BlackShader shader(m);
//                 for (int i = 0; i < m.nfacets(); i++)
//                 {
//                     Triangle clip; // 即将被裁剪的三个点

//                     for (int j = 0; j < 3; j++)
//                     {
//                         clip[j] = shader.vertex(i, j);
//                     }

//                     rasterize_triangle(clip, shader, shadowbuffer);
//                 }
//             }
//             shadowbuffer.write_tga_file("shadowmap.tga");              // 这个不重要，为的是生成light方向的zbuffer
//             drop_zbuffer("zbuffer_light.tga", zbuffer, shadoww, shadowh); // zbuffer尺寸不变
//         }

//         mat<4, 4> N = vp * p * mv;

//         {
//             // camera pass即比较生成mask
//             for (int i = 0; i < width; i++)
//             {
//                 for (int j = 0; j < height; j++)
//                 {

//                     // vec4 q = N * M_inverse *vec4{i, j, camera_zbuffer[i + j * width], 1.} ;// 变换到光源坐标系中
//                     //          vec3 p = q.xyz() / q.w;                                    // 齐次
//                     // bool lit = ((zbuffer[(int)p.x + (int)p.y * shadoww] < p.z + 0.03) || p.x < 0 || p.x > shadoww || p.y < 0 || p.y > shadowh || camera_zbuffer[(int)i + (int)j * width] < -100);
//                     // mask[i + j * width] = lit;
//                      vec4 fragment = M_inverse* vec4{i, j, camera_zbuffer[i+j*width], 1.};
//                 vec4 q = N * fragment;
//                 vec3 p = q.xyz()/q.w;
//                 bool lit =  (fragment.z<-100 ||                                   // it's the background or
//                             (p.x<0 || p.x>=shadoww || p.y<0 || p.y>=shadowh) ||   // it is out of bounds of the shadow buffer
//                             (p.z > zbuffer[int(p.x) + int(p.y)*shadoww] - .03));  // it is visible
//                 mask[i+j*width] = lit;//为1表示照亮
//                 }
//             }
//             drop_mask("mask_photo.tga", mask, width, height);

//             // 将阴影加在原图上
//             for (int i = 0; i < width; i++)
//             {
//                 for (int j = 0; j < height; j++)
//                 {
//                     double ssao=1.0;
// double z = camera_zbuffer[i+ j * width];
//             if (z >-100){
                

//             vec4 fragment = vp.invert() * vec4{i, j, z, 1.0};
//               double voter = 0.;
//                 double vote = 0.;
//             for (int n = 0; n < nsample; n++)
//             {
              
//                 vec4 p = vp * (fragment +vec4 {dist(gen), dist(gen), dist(gen), 0.});
           
//             if (p.x < 0 || p.x >= width || p.y < 0 || p.y > height)
//                 continue;
//             double d = camera_zbuffer[(int)p.x + (int)p.y * width];
//             if (d > z + 5 * ao_radius)
//                 continue;
//             voter++;
//                if (p.z < d)
//                 vote++;
//              }
         
//             double ssao = smoothstep(0, 1, 1 - vote / voter * 0.4); // 0.4：阈值调节系数
//             }

//                     // if (mask[i + j * width])
//                     // {
//                     //     continue;
//                     // }
//                     TGAColor a = framebuffer.get(i, j);
//                     vec3 c = {a[0], a[1], a[2]};
//                     vec3 c1 = c;
//                     if (!mask[i + j * width]&&norm(c) > 30) // 本来就暗
//                     {
//                         c1 = normalized(c) * 30;
                            

//                     }
                       
// framebuffer.set(i, j, {c1[0] * ssao, c1[1] * ssao, c1[2] * ssao, 255});
//                     // framebuffer.set(i, j, { c1[0], c1[1], c1[2], 255 });
//                 }
//             }
//             framebuffer.write_tga_file("frambuffer_shadow_ssao.tga");cout<<"override"<<endl;
//         }




    return 0;
}
