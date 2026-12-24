// AI 参考实现。把菜单 18 的同一批实验结果绘制成图片，课堂演示可直接使用。
#include "canvas.h"
#include "experiment.h"
#include <algorithm>
#include <iomanip>
#include <sstream>
using namespace std;
using namespace drawing;
using namespace Gdiplus;

namespace {
const int colors[]={0x48668B,0x007961,0xC65A26};
const int paper=0xF2F6F5;
const int guide=0xDBE6E3;

string average(int sum,int count) {
    if (!count) return "--";
    ostringstream out;
    out << fixed << setprecision(1) << double(sum)/count;
    return out.str();
}

void heading(Canvas& c,int campus) {
    c.box(0,0,1280,800,paper);
    c.box(0,0,1280,100,ink);
    c.text(43,36,"珞珈智行    /    "+campusNames[campus]+"调度对照",28,white,true);
    c.text(44,72,"固定 20 单     ·     默认路况     ·     A* 寻路     ·     满电出发",16,0xB8D9CD);
    for (int i=0;i<3;++i) {
        int x=745+i*164;
        c.box(x,30,148,40,white,8);
        c.dot(x+18,50,6,colors[i]);
        c.text(x+34,50,policies[i],16,ink,true);
    }
}

void bars(Canvas& c,const vector<Trial>& rows) {
    c.box(36,123,1208,337,white,16);
    c.text(64,155,"车队运行轮数",21,ink,true);
    c.text(255,156,"每组使用相同的订单、创建时间与初始车位",16,gray);
    int maximum=1;
    for (const Trial& row : rows)
        maximum=max(maximum,row.rounds);
    int unit=(maximum+3)/4;
    // 纵轴分四段，间距向上取整到 50 轮。
    unit=((unit+49)/50)*50;
    const int baseline=404;
    for (int i=0;i<=4;++i) {
        int y=baseline-i*49;
        c.line(132,y,1208,y,guide);
        c.text(92,y,to_string(i*unit),14,gray,false,true);
    }
    for (int count=1;count<=5;++count) {
        int center=240+(count-1)*215;
        c.text(center,430,to_string(count)+" 台",17,ink,true,true);
    }
    for (const Trial& row : rows) {
        int x=240+(row.count-1)*215+(int(row.policy)-1)*57;
        int h=row.rounds*49/unit;
        int color=colors[row.policy];
        if (h>0) c.box(x-21,baseline-h,42,h,color);
        string label=to_string(row.rounds);
        if (row.metrics.failed) label+="*";
        c.text(x,baseline-h-14,label,15,color,true,true);
    }
}

void threeCars(Canvas& c,const vector<Trial>& rows) {
    c.box(36,481,1208,249,white,16);
    c.text(64,515,"三台车的派单效果",21,ink,true);
    c.text(286,516,"平均等待只统计已送达订单，从创建到分配计时",16,gray);
    const int columns[]={146,350,533,731,947,1140};
    const string labels[]={"派单策略","送达量","移动步数","平均等待 / 轮","高优先级等待 / 轮","遇阻次数"};
    c.box(58,546,1164,38,paper,6);
    for (int i=0;i<6;++i)
        c.text(columns[i],565,labels[i],16,gray,false,true);
    for (const Trial& row : rows) {
        if (row.count!=3) continue;
        int y=607+44*int(row.policy);
        const Metrics& m=row.metrics;
        string values[]={
            policies[row.policy],
            to_string(m.done)+" / 20",
            to_string(m.totalMoves),
            average(m.totalWait,m.done),
            average(m.highWait,m.highDone),
            to_string(row.conflicts)
        };
        for (int i=0;i<6;++i)
            c.text(columns[i],y,values[i],18,i==0 ? colors[row.policy] : ink,i==0,true);
        if (row.policy!=SCORE) c.line(64,y+22,1216,y+22,guide);
    }
}

bool render(int campus,const vector<Trial>& rows) {
    Bitmap image(1280,800,PixelFormat32bppARGB);
    if (image.GetLastStatus()!=Ok) return false;
    {
        Graphics g(&image);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        Canvas c{g};
        heading(c,campus);
        bars(c,rows);
        threeCars(c,rows);
        c.text(44,765,"移动包含取件前的行驶和让行。带 * 的组存在未送达订单，原因见 experiments.txt。",16,gray);
    }
    return savePng(image,L"experiments.png");
}
}

bool saveChart(int campus,const vector<Trial>& rows) {
    if (rows.size()!=15 || campus<1 || campus>3) return false;
    GdiplusStartupInput input;
    ULONG_PTR token;
    if (GdiplusStartup(&token,&input,nullptr)!=Ok) return false;
    bool saved=render(campus,rows);
    GdiplusShutdown(token);
    return saved;
}
