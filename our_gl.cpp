// //原始的main.cpp，现在我们将其封装为图形渲染管线的硬件部分。
// #include <cmath>
// #include "tgaimage.h"
// #include <iostream>
// #include <tuple>
// #include "geometry.h"
// #include "model.h"



// ////z深度的范围是-1，1.相机没有限制。但是可能经过mvp变换超过此范围的溢出变小
// // constexpr TGAColor white   = {255, 255, 255, 255}; // attention, BGRA order
// // constexpr TGAColor green   = {  0, 255,   0, 255};
// // constexpr TGAColor red     = {  0,   0, 255, 255};
// // constexpr TGAColor blue    = {255, 128,  64, 255};//TGAColor是个类型
// // constexpr TGAColor yellow  = {  0, 200, 255, 255};//constexpr：C++11 关键字，表示 “编译期常量”，这些颜色值在编译时就确定，运行时不可修改；
// TGAColor white = {255, 255, 255, 255}; // attention, BGRA order
// TGAColor green = {0, 255, 0, 255};
// TGAColor red = {0, 0, 255, 255};
// TGAColor blue = {255, 128, 64, 255};  // TGAColor是个类型
// TGAColor yellow = {0, 200, 255, 255}; // constexpr：C++11 关键字，表示 “编译期常量”，这些颜色值在编译时就确定，运行时不可修改；

// constexpr int width = 800;
// constexpr int height = 800; // 屏幕大小
//     constexpr vec3    camera{-1,0,2}; // camera position
//     constexpr vec3 center{0,0,0};  // camera direction
//     constexpr vec3     up{0,1,0};  // camera up vector
// // 三、不加 constexpr 会怎样？（无功能问题，仅丢失优化）
// // 对于你这段代码的简单场景，不加 constexpr 只有两个小影响：
// // 运行期分配内存：white 等变量会在程序运行时占用栈内存（虽然占用极小，几乎可忽略）；
// // 无编译期校验：如果不小心写了修改颜色值的代码（比如 white.r = 0;），编译器不会报错（除非加了 const），运行时可能导致颜色错误；
// // 无性能损失：因为颜色值是固定字面量，现代编译器会自动优化，实际运行效率和加 constexpr 几乎无区别。

// using namespace std;
// void line(int ax, int ay, int bx, int by, TGAImage &image, TGAColor color)
// {
//     bool steep = abs(bx - ax) > abs(by - ay) ? 0 : 1;
//     if (steep)
//     {
//         swap(ax, ay);
//         swap(bx, by);
//     }
//     if (ax > bx)
//     {
//         swap(ax, bx);
//         swap(ay, by);
//     }
//     int ierror = 0;
//     int y = ay;
//     for (int x = ax; x <= bx; x++)
//     {
//         if (steep)
//         {
//             image.set(y, x, color);
//         }
//         else
//         {
//             image.set(x, y, color);
//         }

//         ierror += 2 * (by - ay); // 下一个点

//         if (ierror > (bx - ax))
//         { // 直接考虑下一个点的值
//             y += ay > by ? -1 : 1;
//             ierror -= 2 * (bx - ax);
//         }
//     }
// }
// // vec3 rot(vec3 v) {
// //     constexpr double a = M_PI/6;
// //      mat<3,3> Ry = {{{cos(a), 0, sin(a)}, {0,1,0}, {-sin(a), 0, cos(a)}}};//w物体沿y轴逆时针旋转a角度为了达到相机顺时针转a的效果
// //     return Ry*v;
// // }
// // vec3 persp(vec3 v ,double c) {
// //     return v/(1-v.z/c);//透视投影
// // }


// // tuple<int, int, int> project(vec3 v)//视口变换将场景-1，1缩放到屏幕大小。
// // {
// //     return {(v.x + 1) * width / 2, (v.y + 1) * height / 2, (v.z + 1) * 255 / 2}; // z同时代表深度颜色
// // }

// mat<4,4>view(vec3 camera,vec3 center,vec3 up){
//     vec3 xaxis=normalized(camera-center);//z
// vec3 right=normalized(cross(up,xaxis));//x
// vec3 newup=normalized(cross(xaxis,right));//y
// return mat<4,4>{{  {right.x,right.y,right.z,0},
//     {newup.x,newup.y,newup.z,0},

//          {xaxis.x,xaxis.y,xaxis.z,0},
//          {0,0,0,1}}}*mat<4,4>{{{1,0,0,-center.x},{0,1,0,-center.y},{0,0,1,-center.z },{0,0,0,1}}};//视图矩阵 

// }
// mat<4,4> persp(double f){
//   //1-z/c
//     return        {{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,-1/f,1}}};//透视投影矩阵//套3层转换成mat
    
// }
// mat<4,4> viewport(int x,int y,int w,int h){
//     return {{{w/2.0,0,0,x+w/2.0},
//             {0,h/2.0,0,y+h/2.0},
//             {0,0,1,0},//不用颜色
//             {0,0,0,1}}};//视口变换矩阵
// }

// double sign_area(int ax, int ay, int bx, int by, int cx, int cy)
// {
//     return 0.5 * ((bx + ax) * (by - ay) + (cx + bx) * (cy - by) + (ax + cx) * (ay - cy));
// }
// void rasterize_triangle(vec4 clip[3], TGAImage &image, vector<double> &zbuffer, TGAColor color = red)
// {
//     vec4 ndc[3]={clip[0]/clip[0][3],clip[1]/clip[1][3],clip[2]/clip[2][3]};//齐次除法得到ndc坐标
//     mat<4,4> vp= viewport(width/16, height/16, width*7/8, height*7/8);
// vec2 screen[3]={(vp*ndc[0]).xy(),(vp*ndc[1]).xy(),(vp*ndc[2]).xy()};//视口变换得到屏幕坐标，丢掉了z的信息
// mat<3,3> area_mat={{{screen[0].x,screen[0].y,1.0},
//                    {screen[1].x,screen[1].y,1.0},
//                    {screen[2].x,screen[2].y,1.0}}};//从屏幕坐标形成的矩形，其行列式表示总三角形面积
//                 if(area_mat.det()<1)
//                     return;//退化三角形
//     int bbminx = min(min(screen[0].x, screen[1].x), screen[2].x);
//     int bbmaxx = max(max(screen[0].x, screen[1].x), screen[2].x);
//     int bbminy = min(min(screen[0].y, screen[1].y), screen[2].y);
//     int bbmaxy = max(max(screen[0].y, screen[1].y), screen[2].y);
//     // double area = sign_area(screen[0].x, screen[0].y, screen[1].x, screen[1].y, screen[2].x, screen[2].y);
//     // if (area < 1)
//     //     return; // 退化三角形
// #pragma omp parallel for
//     for (int x = max(0, bbminx); x <= min(bbmaxx, image.width()-1); x++)//还要考虑是否超过图片范围
//     {
//         for (int y = max(0, bbminy); y <= min(bbmaxy, image.height()-1); y++)
//         {
//             // float alpha = sign_area(x, y, bx, by, cx, cy) / area;
//             // float beta = sign_area(ax, ay, x, y, cx, cy) / area;
//             // float gamma = sign_area(ax, ay, bx, by, x, y) / area;
//             //求alpha，beta，gamma更高效的方法是利用矩阵
// vec3 abc=area_mat.invert_transpose()*vec3{double(x ),double(y) ,1.0};
             
//             if (abc.x < 0 || abc.y < 0 || abc.z < 0)
//             {
//                 // 在三角形内
//                 continue;
//             }
//             unsigned char depth = static_cast<unsigned char>(abc.x * ndc[0].z + abc.y * ndc[1].z + abc.z * ndc[2].z);
//        //  if (depth <zbuffer.get(x, y)[0])//视口要转回屏幕//灰度图精度太小了，容易被0截断，所以没有等号，同时最好改成浮点
//         if (depth <= zbuffer[x+y*image.width()])//vector是数组
//                 continue; // zbuffer越大，越靠近观察者
//  zbuffer[x+y*image.width()] = depth;
//             //zbuffer.set(x, y, {depth}); // 指定了灰度图，存r
//             // TGAColor lerp_color = red * abc.x + green * abc.y + blue * abc.z;
//             //          TGAColor rnd;
//             // for (int c=0; c<3; c++) rnd[c] = std::rand()%255;
//             image.set(x, y, color);
//         }
//     }
// }






// int main(int argc, char **argv)
// {
//     for (int i = 0; i < argc; i++)
//     {
//         cout << argv[i] << endl;
//     }
//     if (argc != 2)
//     {
//         std::cerr << "Usage: " << argv[0] << " obj/model.obj" << std::endl;
//         return 1; // return 0代表「正常结束」，return 非0数字（1/2/3）代表「出错结束」，操作系统能识别这个状态。
//     }

//     TGAImage framebuffer(width, height, TGAImage::RGB);   // 长宽，格式
//    // TGAImage zbuffer(width, height, TGAImage::GRAYSCALE); // 长宽，格式
//     // 加载模型
//     vector<double> zbuffer(width*height,-numeric_limits<double>::max());
// //灰度图替换为浮点图
//     model m = model(argv[1]);

// mat<4,4> mv=view(camera,center,up);//moel变换结合到view矩阵里了
// mat<4,4> p=persp(norm(camera-center));




//     for (int i = 0; i < m.nfacets(); i++)
//     {
//         vec4 clip[3];//即将被裁剪的三个点
//         for(int j=0;j<3;j++){
//             vec3 v=m.vert(i, j);
//             clip[j] =p*mv*vec4{v.x,v.y,v.z,1.};//vec3扩展成4维
//         }
//         // vec4 v1 = vp*(p*((mv*(m.vert(i, 0),1))));//vec3扩展成4维
//         // vec4 v2 = vp*(p*((mv*(m.vert(i, 1),1))));
//         // vec4 v3 = vp*(p*((mv*(m.vert(i, 2),1))));

//         //   line(x1,y1,x2,y2,framebuffer,red);
//         //   line(x2,y2,x3,y3,framebuffer,red);
//         //   line(x3,y3,x1,y1,framebuffer,red);
//                     TGAColor rnd;
//             for (int c=0; c<3; c++) rnd[c] = std::rand()%255;
// rasterize_triangle(clip, framebuffer, zbuffer,rnd);
//         // rasterize_triangle(x1, y1, z1, x2, y2, z2, x3, y3, z3, framebuffer, zbuffer);
//     }

//     // for (int i = 0; i < m.nverts(); i++)
//     // {
//     //     vec3 v = m.vert(i);
//     //     auto [ax, ay, az] = project(v);
//     //     framebuffer.set(ax, ay, white);
//     // }

//     framebuffer.write_tga_file("framebuffer.tga");
//     // zbuffer.write_tga_file("zbuffer.tga");
//     return 0;
// }

#include <algorithm>
#include "our_gl.h"

#include <cmath>

#include <iostream>
#include <tuple>


mat<4,4> mv,p,vp;//moel变换结合到view矩阵里了
std::vector<double> zbuffer;
void line(int ax, int ay, int bx, int by, TGAImage &image, TGAColor color)
{
    bool steep = abs(bx - ax) > abs(by - ay) ? 0 : 1;
    if (steep)
    {
        std::swap(ax, ay);
        std::swap(bx, by);
    }
    if (ax > bx)
    {
        std::swap(ax, bx);
        std::swap(ay, by);
    }
    int ierror = 0;
    int y = ay;
    for (int x = ax; x <= bx; x++)
    {
        if (steep)
        {
            image.set(y, x, color);
        }
        else
        {
            image.set(x, y, color);
        }

        ierror += 2 * (by - ay); // 下一个点

        if (ierror > (bx - ax))
        { // 直接考虑下一个点的值
            y += ay > by ? -1 : 1;
            ierror -= 2 * (bx - ax);
        }
    }
}

void lookat(vec3 camera,vec3 center,vec3 up){
    vec3 xaxis=normalized(camera-center);//z
vec3 right=normalized(cross(up,xaxis));//x
vec3 newup=normalized(cross(xaxis,right));//y
mv= mat<4,4>{{  {right.x,right.y,right.z,0},
    {newup.x,newup.y,newup.z,0},

         {xaxis.x,xaxis.y,xaxis.z,0},
         {0,0,0,1}}}*mat<4,4>{{{1,0,0,-center.x},{0,1,0,-center.y},{0,0,1,-center.z },{0,0,0,1}}};//视图矩阵 

}
void persp(double f){
  //1-z/c
p= {{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,-1/f,1}}};//透视投影矩阵//套3层转换成mat
    
}
void viewport(int x,int y,int w,int h){
    vp= {{{w/2.0,0,0,x+w/2.0},
            {0,h/2.0,0,y+h/2.0},
            {0,0,1,0},//不用颜色
            {0,0,0,1}}};//视口变换矩阵
}

void init_zbuffer(int width,int height){
    zbuffer=std::vector<double>(width*height,-1000.0);
}   
double sign_area(int ax, int ay, int bx, int by, int cx, int cy)
{
    return 0.5 * ((bx + ax) * (by - ay) + (cx + bx) * (cy - by) + (ax + cx) * (ay - cy));
}

void rasterize_triangle(Triangle& clip, IShader &shader,TGAImage &image)
{
    vec4 ndc[3]={clip[0]/clip[0][3],clip[1]/clip[1][3],clip[2]/clip[2][3]};//齐次除法得到ndc坐标

vec2 screen[3]={(vp*ndc[0]).xy(),(vp*ndc[1]).xy(),(vp*ndc[2]).xy()};//视口变换得到屏幕坐标，丢掉了z的信息
mat<3,3> area_mat={{{screen[0].x,screen[0].y,1.0},
                   {screen[1].x,screen[1].y,1.0},
                   {screen[2].x,screen[2].y,1.0}}};//从屏幕坐标形成的矩形，其行列式表示总三角形面积
                if(area_mat.det()<1)
                    return;//退化三角形
    int bbminx = std::min(std::min(screen[0].x, screen[1].x), screen[2].x);
    int bbmaxx = std::max(std::max(screen[0].x, screen[1].x), screen[2].x);
    int bbminy = std::min(std::min(screen[0].y, screen[1].y), screen[2].y);
    int bbmaxy = std::max(std::max(screen[0].y, screen[1].y), screen[2].y);
    // double area = sign_area(screen[0].x, screen[0].y, screen[1].x, screen[1].y, screen[2].x, screen[2].y);
    // if (area < 1)
    //     return; // 退化三角形
#pragma omp parallel for
    for (int x = std::max(0, bbminx); x <= std::min(bbmaxx, image.width()-1); x++)//还要考虑是否超过图片范围
    {
        for (int y = std::max(0, bbminy); y <= std::min(bbmaxy, image.height()-1); y++)
        {
            // float alpha = sign_area(x, y, bx, by, cx, cy) / area;
            // float beta = sign_area(ax, ay, x, y, cx, cy) / area;
            // float gamma = sign_area(ax, ay, bx, by, x, y) / area;
            //求alpha，beta，gamma更高效的方法是利用矩阵
vec3 abc=area_mat.invert_transpose()*vec3{double(x ),double(y) ,1.0};
             
            if (abc.x < 0 || abc.y < 0 || abc.z < 0)
            {
                // 在三角形内
                continue;
            }
            double depth = abc*vec3 {ndc[0].z ,ndc[1].z , ndc[2].z};
            // double d1000=depth*100000;
            // std::cerr<<"d100"<<d1000;
       //  if (depth <zbuffer.get(x, y)[0])//视口要转回屏幕//灰度图精度太小了，容易被0截断，所以没有等号，同时最好改成浮点
        if (depth <= zbuffer[x+y*image.width()])//vector是数组
                continue; // zbuffer越大，越靠近观察者

 auto[discard,color]=shader.fragment(abc);//Ishader的虚函数，

 if(discard){//丢弃，没有通过所有测试
        continue;
 }
            //zbuffer.set(x, y, {depth}); // 指定了灰度图，存r
            // TGAColor lerp_color = red * abc.x + green * abc.y + blue * abc.z;
            //          TGAColor rnd;
            // for (int c=0; c<3; c++) rnd[c] = std::rand()%255;
             zbuffer[x+y*image.width()] = depth;//不丢弃才更新zbuffer
            image.set(x, y, color);
        }
    }
}
