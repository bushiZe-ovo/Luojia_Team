#pragma once
// AI 参考实现。地图和实验图都使用同一组 GDI+ 绘图函数。
#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include <string>

namespace drawing {
using namespace std;
using namespace Gdiplus;
const int green=0x006B56, ink=0x163B39, gray=0x536D6A;
const int blue=0x215DE0, red=0xC4492F, white=0xFFFFFF;

// 两类导出共用 Windows 自带的 PNG 编码器。
inline bool savePng(Bitmap& image,const wchar_t* path) {
    const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
    return image.Save(path,&png)==Ok;
}

inline Color rgb(int c) {
    return Color(255,(c>>16)&255,(c>>8)&255,c&255);
}
inline wstring wide(const string& text) {
    int size = MultiByteToWideChar(CP_UTF8,0,text.c_str(),-1,nullptr,0);
    wstring result(size,L' ');
    MultiByteToWideChar(CP_UTF8,0,text.c_str(),-1,result.data(),size);
    return result;
}

// 画面用固定尺寸排版，调整窗口大小时整体等比例缩放。
struct Canvas {
    Graphics& g;
    FontFamily font{L"Microsoft YaHei"};

    void box(int x,int y,int w,int h,int color,int radius=0) {
        SolidBrush b(rgb(color));
        if (!radius) {
            g.FillRectangle(&b,x,y,w,h);
            return;
        }
        int d = 2*radius;
        GraphicsPath p;
        p.AddArc(x,y,d,d,180,90);
        p.AddArc(x+w-d,y,d,d,270,90);
        p.AddArc(x+w-d,y+h-d,d,d,0,90);
        p.AddArc(x,y+h-d,d,d,90,90);
        p.CloseFigure();
        g.FillPath(&b,&p);
    }

    void dot(int x,int y,int r,int color) {
        SolidBrush b(rgb(color));
        g.FillEllipse(&b,x-r,y-r,r*2,r*2);
    }

    void line(int x,int y,int x2,int y2,int color,int thickness=1) {
        Pen pen(rgb(color),float(thickness));
        pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
        g.DrawLine(&pen,x,y,x2,y2);
    }

    void text(int x,int y,const string& s,int size,int color,bool bold=false,bool center=false) {
        Font f(&font,float(size),bold ? FontStyleBold : FontStyleRegular,UnitPixel);
        SolidBrush b(rgb(color));
        StringFormat fmt;
        fmt.SetLineAlignment(StringAlignmentCenter);
        if (center) fmt.SetAlignment(StringAlignmentCenter);
        g.DrawString(wide(s).c_str(),-1,&f,PointF(float(x),float(y)),&fmt,&b);
    }
};

}
