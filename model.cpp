#include "model.h"
#include <fstream>
#include <sstream>
using namespace std;
// 通用文件读写操作核心流程（C++ 版）
// 一、基础前提：头文件与核心类
// 必备头文件：#include <fstream>（文件流）、#include <string>（字符串处理）、#include <sstream>（字符串流，可选）；
// 核心类：
// 读文件：std::ifstream（输入文件流）；
// 写文件：std::ofstream（输出文件流）；
// 读写文件：std::fstream（双向文件流）。
// 二、通用读文件流程（文本文件为主）
// 步骤	操作	关键说明
// 1. 初始化流对象	std::ifstream in;	定义输入文件流对象
// 2. 打开文件	in.open(文件名, 打开模式);	常用模式：std::ifstream::in（只读，默认）；
// 文件路径支持绝对路径（如D:/model.obj）或相对路径（如obj/model.obj）
// 3. 校验打开状态	`if (in.fail()		!in.is_open())`	失败场景：文件不存在、权限不足、路径错误；
// 失败处理：输出错误日志 + 终止操作，避免后续崩溃
// 4. 读取文件内容	两种核心方式：
// ① 逐行读取：std::string line; while (std::getline(in, line)) { ... }
// ② 逐词读取：std::string word; while (in >> word) { ... }	逐行读取：适合按行解析的格式（如 OBJ、CSV）；
// 逐词读取：适合空格分隔的简单数据（如纯数字文件）；
// 进阶：结合std::istringstream拆分每行数据
// 5. 数据处理	按文件格式解析（如拆分字符串、类型转换）	例：OBJ 文件按指令（v/f）分类解析，文本转数字用std::stoi/std::stof等
// 6. 关闭文件	in.close();	可选（对象析构时自动关闭），但显式关闭更规范，避免资源泄漏
// 三、通用写文件流程（文本文件为主）
// 步骤	操作	关键说明
// 1. 初始化流对象	std::ofstream out;	定义输出文件流对象
// 2. 打开文件	out.open(文件名, 打开模式);	常用模式：
// std::ofstream::out（覆盖写，默认）；
// std::ofstream::app（追加写）；
// std::ofstream::trunc（清空后写，默认包含）
// 3. 校验打开状态	`if (out.fail()		!out.is_open())`	失败场景：路径不存在、权限不足；
// 失败处理：输出错误日志 + 终止操作
// 4. 写入文件内容	直接用<<写入：
// out << "数据1: " << 123 << std::endl;	支持字符串、数字、换行符（std::endl）等；
// 进阶：格式化输出（如std::setprecision控制小数位数）
// 5. 刷新缓冲区	out.flush();	可选，强制将内存缓冲区数据写入文件，避免数据丢失
// 6. 关闭文件	out.close();	必选（尤其大文件），析构前未关闭可能导致最后一批数据未写入
// 四、二进制文件读写（补充）
// 打开模式：读加std::ios::binary，写加std::ios::binary；
// 读操作：in.read((char*)&数据, 数据字节数);；
// 写操作：out.write((char*)&数据, 数据字节数);；
// 适用场景：图片（TGA）、音频、自定义二进制格式（如模型二进制文件）。
// 核心关键点回顾
// 打开校验是必选项：无论读写，必须检查文件是否成功打开，否则会导致程序崩溃或数据错误；
// 模式匹配需求：读文件用ifstream+in模式，写文件用ofstream+out/app模式，二进制加binary；
// 资源管理：显式关闭文件（尤其写文件），避免缓冲区数据丢失；
// 格式适配：文本文件用getline/>>，二进制文件用read/write；
// 容错处理：路径错误、权限不足、格式非法等场景需输出错误日志，而非直接崩溃。
// 通用流程简化口诀
// 读文件：定义流→打开→校验→读取→处理→关闭；写文件：定义流→打开→校验→写入→刷新→关闭；二进制：加 binary 模式 + read/write 替代 >>/<<。
model::model(string filename)
{
    ifstream in;
    in.open(filename, ifstream::in);
    if (in.fail())
    {
        cerr << "open file error" << endl;
        return;
    }
    string line;
    while (getline(in, line))
    {   istringstream sline(line.c_str());
        //ifstream sline(line.c_str());
        char trash;
        if (!line.compare(0, 2, "v "))
        { // 返回0表示等于
            sline>>trash;
            vec3 n;
            sline >> n[0] >> n[1] >> n[2];
            verts.push_back(n);
        }

        else if (!line.compare(0, 2, "vt"))
        {
            vec2 uv;
            sline >> trash >> trash;
            sline >> uv[0] >> uv[1];
            tex.push_back({uv.x, 1 - uv.y});
        }
        else if (!line.compare(0, 2, "vn"))
        {
            sline >> trash >> trash;
            vec4 n;
            sline >> n[0] >> n[1] >> n[2];
            norms.push_back(normalized(n) );
        }
        else if (!line.compare(0, 2, "f "))
        {
            sline >> trash;
           int f, t, n,cnt=0;

            while (sline >> f >> trash >> t >> trash >> n){
                             //>> 运算符会自动跳过所有空白字符（空格、制表符、换行符）
                // f 3/3/1 2/2/1 1/1/1  第1个面，面的三个顶点是3，2，1；纹理坐标是3，2，1；法线是1，1，1
                // f 4/4/1 3/3/1 1/1/1  第二个面
                facet_vrt.push_back(f - 1); // obj文件的索引是从1开始的，所以这里要减1
                facet_tex.push_back(t - 1);
                facet_nrm.push_back(n - 1);
                cnt++;}

    
            if(3!=cnt){
               cout<<"Error: the obj file is supposed to be triangulated"<<endl;
                return; 
            }
        }
        
    }
    std::cerr << "# v# " << nverts() << " f# "  << nfacets() << std::endl;
    auto load_texture = [&filename](const std::string suffix, TGAImage &img) {//捕获列表 []：拿「外部已有的、固定的」变量，一次捕获，多次使用；参数列表 ()：接「调用时临时的、可变的」变量，每次调用可传不同值；

        size_t dot = filename.find_last_of(".");
        if (dot==std::string::npos) return;
        std::string texfile = filename.substr(0,dot) + suffix;
        std::cerr << "texture file " << texfile << " loading " << (img.read_tga_file(texfile.c_str()) ? "ok" : "failed") << std::endl;//把硬盘里纹理文件的所有像素数据、宽高信息、格式信息，全部搬运到内存的 img 容器中，之后 img 就从「空容器」变成「装满纹理数据的容器」。
    };
    load_texture("_diffuse.tga",    diffusemap );
    load_texture("_nm_tangent.tga", normalmap);
    load_texture("_spec.tga",       specularmap);

}
    int model::nverts()
    {
        return verts.size();
    }
    int model::nfacets()
    {
        return facet_vrt.size() / 3;
    }
    vec3 model::vert(int i) const
    { // 获取顶点
        return verts[i];
    }
    vector<int> model::facet(int idx) const
    { // 获取面
        return {facet_vrt[3 * idx], facet_vrt[3 * idx + 1], facet_vrt[3 * idx + 2]};
    }
vec3 model::vert(const int iface, const int nthvert) const {
    return verts[facet_vrt[iface*3+nthvert]];
}

vec4   model::normal(const int iface, const int nthvert) const {
    return norms[facet_nrm[iface*3+nthvert]];
}

vec4 model::normal(const vec2 &uv) const {
    TGAColor c = normalmap.get(uv[0]*normalmap.width(), uv[1]*normalmap.height());//rgb
    return normalized(vec4{(double)c[2],(double)c[1],(double)c[0],0.}*2./255. - vec4{1,1,1,0.});//转到[-1,1]区间
}

vec2 model::uv(const int iface, const int nthvert) const {
    return tex[facet_tex[iface*3+nthvert]];
}

const TGAImage& model::diffuse()  const { return diffusemap;  }
const TGAImage& model ::specular() const { return specularmap; }


// #include <fstream>
// #include <sstream>
// #include "model.h"

// Model::Model(const std::string filename) {
//     std::ifstream in;
//     in.open(filename, std::ifstream::in);
//     if (in.fail()) return;
//     std::string line;
//     while (!in.eof()) {
//         std::getline(in, line);
//         std::istringstream iss(line.c_str());
//         char trash;
//         if (!line.compare(0, 2, "v ")) {
//             iss >> trash;
//             vec4 v = {0,0,0,1};
//             for (int i : {0,1,2}) iss >> v[i];
//             verts.push_back(v);
//         } else if (!line.compare(0, 3, "vn ")) {
//             iss >> trash >> trash;
//             vec4 n;
//             for (int i : {0,1,2}) iss >> n[i];
//             norms.push_back(normalized(n));
//         } else if (!line.compare(0, 3, "vt ")) {
//             iss >> trash >> trash;
//             vec2 uv;
//             for (int i : {0,1}) iss >> uv[i];
//             tex.push_back({uv.x, 1-uv.y});
//         } else if (!line.compare(0, 2, "f ")) {
//             int f,t,n, cnt = 0;
//             iss >> trash;
//             while (iss >> f >> trash >> t >> trash >> n) {
//                 facet_vrt.push_back(--f);
//                 facet_tex.push_back(--t);
//                 facet_nrm.push_back(--n);
//                 cnt++;
//             }
//             if (3!=cnt) {
//                 std::cerr << "Error: the obj file is supposed to be triangulated" << std::endl;
//                 return;
//             }
//         }
//     }
//     std::cerr << "# v# " << nverts() << " f# "  << nfaces() << std::endl;
//     auto load_texture = [&filename](const std::string suffix, TGAImage &img) {
//         size_t dot = filename.find_last_of(".");
//         if (dot==std::string::npos) return;
//         std::string texfile = filename.substr(0,dot) + suffix;
//         std::cerr << "texture file " << texfile << " loading " << (img.read_tga_file(texfile.c_str()) ? "ok" : "failed") << std::endl;
//     };
//     load_texture("_diffuse.tga",    diffusemap );
//     load_texture("_nm_tangent.tga", normalmap);
//     load_texture("_spec.tga",       specularmap);
// }

// int Model::nverts() const { return verts.size(); }
// int Model::nfaces() const { return facet_vrt.size()/3; }

// vec4 Model::vert(const int i) const {
//     return verts[i];
// }

// vec4 Model::vert(const int iface, const int nthvert) const {
//     return verts[facet_vrt[iface*3+nthvert]];
// }

// vec4 Model::normal(const int iface, const int nthvert) const {
//     return norms[facet_nrm[iface*3+nthvert]];
// }

// vec4 Model::normal(const vec2 &uv) const {
//     TGAColor c = normalmap.get(uv[0]*normalmap.width(), uv[1]*normalmap.height());
//     return normalized(vec4{(double)c[2],(double)c[1],(double)c[0],0}*2./255. - vec4{1,1,1,0});
// }

// vec2 Model::uv(const int iface, const int nthvert) const {
//     return tex[facet_tex[iface*3+nthvert]];
// }

// const TGAImage& Model::diffuse()  const { return diffusemap;  }
// const TGAImage& Model::specular() const { return specularmap; }