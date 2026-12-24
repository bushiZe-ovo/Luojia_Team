// Windows 绘图和交互集中在此文件，算法本身不依赖图形库。
#include "canvas.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include "delivery.h"
#include "app.h"
#include "robot.h"
using namespace std;
using namespace Gdiplus;
using namespace drawing;

namespace {
using Point = ::Point;
const int W=1280, H=824;
struct View {
    Map& original;
    Map current;
    Method method;
    Fleet* fleet=nullptr;
    Fleet* initial=nullptr;
    Result r;
    int cell, left, top;
    int explored=0, step=0, ticks=0;
    bool paused=false, grid=false, fast=false;
    string note="按 D 在前方模拟封路";
    Point hover{-1,-1};

    View(Map& m, Method algo) : original(m),current(m),method(algo) {
        cell = min({960/m.width,690/m.height,92});
        left = 24+(960-cell*m.width)/2;
        top = 90+(690-cell*m.height)/2;
        grid = !m.campus;
    }

    int x(int col) const { return left+col*cell+cell/2; }
    int y(int row) const { return top+row*cell+cell/2; }
    int count() const { return int(r.visited.size()); }
    bool finished() const { return fleet ? fleet->finished() : explored==count() && step>=r.steps(); }
    Point robot() const { return r.path.empty() ? current.start : r.path[step]; }

    void plan() {
        r = search(current,method);
        explored = step = ticks = 0;
        paused = false;
        report(current,method,r);
    }

    void restart() {
        if (fleet) {
            *fleet=*initial;
            current=fleet->map;
            paused=false;
            ticks=0;
            return;
        }
        current = original;
        note = "从原起点重新出发";
        plan();
    }

    void change(Point p, bool block) {
        if (fleet) {
            if (!fleet->road(p,block)) fleet->message="无法更改该格";
            current=fleet->map;
            return;
        }
        if (p==robot() || !original.change(p,block)) {
            note = "请选择可编辑的道路格";
            return;
        }
        Point now = finished() && !r.path.empty() ? original.start : robot();
        current = original;
        current.start = now;
        note = block ? "已封路，路线已更新" : "已撤障，路线已更新";
        plan();
    }

    void detour() {
        if (fleet) {
            fleet->blockAhead();
            current=fleet->map;
            return;
        }
        if (r.steps()<2) {
            note = "没有可封闭的中间路段";
            return;
        }
        if (step+1>=r.steps()) restart();
        if (r.steps()<2) return;
        int index = min(step+4,r.steps()-1);
        change(r.path[index],true);
    }

    void tick() {
        if (paused || finished()) return;
        if (fleet) {
            if (fast || ++ticks>=4) {
                fleet->step();
                ticks=0;
            }
            return;
        }
        if (explored<count()) {
            int batch = max(1,count()/50);
            explored = min(count(),explored+batch*(fast ? 4 : 1));
        } else {
            int delay = r.steps()>100 ? 1 : 4;
            if (++ticks>=delay || fast) {
                step = min(r.steps(),step+max(1,r.steps()/180));
                ticks = 0;
            }
        }
    }
};

// 只画示意景观。实际能否通过由 Map 的字符网格决定。
void campus(Canvas& c,const View& v) {
    c.box(24,90,960,690,0xE2EDDF,16);
    auto area = [&](int a,int b,int w,int h,int color) {
        c.box(v.x(a)-4,v.y(b)-4,w*15-7,h*15-7,color,4);
    };
    // 操场、运动场、广场与星湖
    for (int col : {11,42}) {
        int row = col==11 ? 5 : 13;
        int height = col==11 ? 7 : 19;
        area(col,row,9,height,0xB7DCC0);
        int x = v.x(col)+9, y = v.y(row)+10;
        c.box(x,y,109,height*15-35,white,13);
        c.box(x+2,y+2,105,height*15-39,0xB7DCC0,11);
        c.line(x,y+(height*15-35)/2,x+108,y+(height*15-35)/2,white,2);
    }
    c.text(v.x(46),v.y(23),"信息学部操场",14,0x487763,true,true);
    c.dot(v.x(25),v.y(8),42,white);
    c.dot(v.x(25),v.y(8),37,0xD1E6C9);
    area(7,6,3,5,0xA9D6EB);
    c.box(v.x(24),v.y(23)+2,146,107,0xA0D2E5,42);
    c.box(v.x(25),v.y(24),137,82,0xA0D2E5,34);
    c.text(v.x(29),v.y(26)+7,"星  湖",20,0x226686,true,true);
    // 以矩形概括建筑轮廓
    int blocks[][4] = {
        {12,1,7,3},{21,1,8,3},{34,1,11,3},{47,1,7,3},
        {31,5,8,3},{31,9,8,3},{40,6,11,5},{52,5,5,3},
        {3,14,4,3},{3,18,4,3},{11,13,9,4},{21,13,9,4},
        {31,14,8,3},{21,18,9,3},{31,18,6,3},{52,16,8,5},
        {3,23,4,4},{3,29,6,3},{11,23,9,5},{11,28,9,4},
        {36,23,5,9},{52,23,8,8},{3,34,6,5},{13,34,7,3},
        {21,34,7,3},{30,34,10,3},{42,34,9,3},{52,34,8,3},
        {12,39,7,3},{21,39,5,3},{28,39,7,3},{36,39,5,3},
        {52,39,3,3},{56,39,5,4}
    };
    for (auto& b : blocks) {
        int x=v.x(b[0])-4, y=v.y(b[1])-4, w=b[2]*15-7, h=b[3]*15-7;
        c.box(x,y+3,w,h,0xC1CDC5,4);
        c.box(x,y,w,h,0xF6E9D4,4);
    }
    for (int col : {53,55,57})
        area(col,6,2,5,0xB0D6BB);
    for (int i=0; i<10; ++i) {
        int x=v.x(43)+i*10;
        c.dot(x,v.y(40)+(i%2)*10,6,0xA6CEAF);
        c.dot(x-620,v.y(6)+i%3*14,7,0xA6CEAF);
    }
}

// 文理学部与工学部用各自的景观和道路。道路始终盖在装饰上层。
void landscape(Canvas& c,const View& v) {
    c.box(24,90,960,690,0xE2EDDF,16);
    auto park = [&](int a,int b,int cols,int rows,int color,int radius) {
        c.box(v.x(a)-3,v.y(b)-3,cols*15-7,rows*15-7,color,radius);
    };
    if (v.current.campus==2) {
        park(32,24,19,10,0xB4D9BB,46);
        park(34,25,15,8,0xA0CDAA,42);
        park(36,26,11,6,0x90C4A3,32);
        c.text(v.x(41),v.y(29),"珞  珈  山",19,0x1C654D,true,true);
        park(46,2,14,5,0xA7D8E8,30);
        c.text(v.x(52),v.y(4),"月 湖",15,0x226686,true,true);
        park(18,22,4,6,0xAAD9E7,25);
        park(23,6,8,6,0xF3DAD6,15);
        for (int col=14;col<=28;col+=2) {
            c.dot(v.x(col),v.y(11),6,0xDB91A2);
            c.dot(v.x(col)+5,v.y(11)+3,4,0xFFD8DF);
        }
        park(32,13,4,8,0xB1DABA,10);
        park(5,13,8,8,0xB1DABA,19);
    } else {
        c.box(25,90,957,51,0xBEDFEC,16);
        c.text(v.x(32),v.y(1),"东     湖",16,0x226686,true,true);
        park(52,13,8,7,0xACD9B8,26);
        park(52,21,8,7,0xB5DCC2,10);
        park(52,29,8,7,0xB5DCC2,10);
        park(21,21,9,7,0xC5DFBB,12);
        park(4,21,8,3,0xD6E6CB,8);
    }
    for (int y=6;y<42;y+=4) {
        for (int x=3;x<61;x+=6) {
            if (v.current.campus==2 && x>=30 && x<=48 && y>=23 && y<34) continue;
            if (v.current.campus==3 && x>=51 && y>=12 && y<36) continue;
            if (v.current.open({x,y})) continue;
            c.dot(v.x(x),v.y(y),5,0xB8D9B8);
            c.dot(v.x(x)+8,v.y(y)+4,4,0xA8CFAD);
        }
    }
    for (const Place& place : v.current.places) {
        int x=v.x(place.center.x),y=v.y(place.center.y);
        if (place.name.find("操场")!=string::npos ||
            place.name.find("球场")!=string::npos) continue;
        int width=min(129,int(place.name.size()/3)*14+18);
        c.box(x-width/2,y-12,width,31,0xBED0C4,6);
        c.box(x-width/2,y-15,width,31,0xF8EEDC,6);
    }
}

void streetNames(Canvas& c,const View& v) {
    auto street=[&](int x,int y,string name) {
        if (v.fleet)
            for (const Robot& r : v.fleet->bots)
                for (Point p : r.route)
                    if (p.y==y && abs(p.x-x)<3) return;
        c.text(v.x(x),v.y(y),name,12,gray,false,true);
    };
    if (v.current.campus==2) {
        street(17,5,"樱 园 西 路");
        street(8,12,"桂 园 路");
        street(55,21,"侧 船 山 路");
        street(26,29,"学 府 路");
        street(43,34,"环 山 北 路");
        street(39,41,"环 山 南 路");
    } else if (v.current.campus==3) {
        street(25,5,"松 园 北 路");
        street(7,20,"松 园 中 路");
        street(18,28,"弘 毅 大 道");
        street(24,36,"松 园 南 路");
        street(35,41,"沿 湖 路");
    } else {
        street(26,4,"求 是 大 道");
        street(46,12,"毕 昇 路");
        street(16,21,"星 湖 路");
        street(47,32,"星 湖 南 路");
        street(46,37,"陕 西 路");
        street(35,42,"北 京 路");
    }
}

void drawRoads(Canvas& c,const View& v) {
    const Map& m=v.current;
    c.box(24,90,960,690,0xE4ECEA,16);
    if (m.campus==1) campus(c,v);
    if (m.campus>1) landscape(c,v);
    for (int y=0; y<m.height; ++y)
        for (int x=0; x<m.width; ++x) {
            if (m.cells[y][x]=='#') continue;
            c.box(v.left+x*v.cell,v.top+y*v.cell,v.cell,v.cell,white);
        }
    if (m.campus) {
        for (const auto& place : m.places) {
            int x=v.x(place.center.x),y=v.y(place.center.y);
            c.text(x,y,place.name,13,ink,true,true);
            c.dot(v.x(place.gate.x),v.y(place.gate.y),3,0x819993);
        }
        streetNames(c,v);
    }
    if (v.grid) {
        for (int i=0;i<=m.width;++i)
            c.line(v.left+i*v.cell,v.top,v.left+i*v.cell,v.top+m.height*v.cell,0xCCDCD6);
        for (int j=0;j<=m.height;++j)
            c.line(v.left,v.top+j*v.cell,v.left+m.width*v.cell,v.top+j*v.cell,0xCCDCD6);
    }
    for (int j=0;j<m.height;++j)
        for (int i=0;i<m.width;++i)
            if (m.cells[j][i]=='X') {
                int x=v.x(i),y=v.y(j),s=v.cell/2;
                c.box(x-s,y-s,2*s,2*s,0xD76332,3);
                c.line(x-s/2,y-s/2,x+s/2,y+s/2,white,2);
                c.line(x-s/2,y+s/2,x+s/2,y-s/2,white,2);
            }
}

void route(Canvas& c,const View& v) {
    for (int i=0; i<v.explored; ++i) {
        Point p = v.r.visited[i];
        int s=v.cell/2-2;
        c.box(v.x(p.x)-s,v.y(p.y)-s,2*s,2*s,0xB5D5FB,3);
    }
    if (v.explored==v.count()) {
        for (int i=1; i<=v.r.steps(); ++i) {
            Point a=v.r.path[i-1], b=v.r.path[i];
            c.line(v.x(a.x),v.y(a.y),v.x(b.x),v.y(b.y),i<=v.step ? green : blue,6);
        }
    }
    for (Point p : {v.current.start,v.current.goal}) {
        int x=v.x(p.x),y=v.y(p.y);
        bool goal=p==v.current.goal;
        c.dot(x,y,14,white);
        c.dot(x,y,12,goal ? red : green);
        c.text(x,y-1,goal ? "终" : "起",13,white,true,true);
    }
    Point p=v.robot();
    int x=v.x(p.x), y=v.y(p.y)-22;
    c.line(x,y+7,x,y+12,ink,3);
    c.box(x-15,y-11,30,22,ink,7);
    c.box(x-12,y-8,24,16,white,5);
    c.dot(x-5,y,3,green);
    c.dot(x+5,y,3,green);
    if (v.current.inside(v.hover)) {
        int u=v.x(v.hover.x), w=v.y(v.hover.y);
        c.dot(u,w,4,0xE79620);
    }
}

const int palette[]={0x007F63,0x245BDB,0xC45517,0x834BC0,0xAD3860};

// 相邻的车辆可能只相隔 15 像素。车号标签优先放上方，拥挤时换一侧。
Point labelCenter(Point pos,const vector<Point>& cars,const vector<Point>& labels) {
    const Point offsets[]={
        {0,-26},{0,26},{32,0},{-32,0},
        {36,-30},{-36,-30},{36,30},{-36,30},
        {0,-56},{0,56},{65,0},{-65,0}
    };
    for (Point offset : offsets) {
        Point p{pos.x+offset.x,pos.y+offset.y};
        if (p.x<44 || p.x>964 || p.y<105 || p.y>765) continue;
        bool clear=true;
        for (Point car : cars)
            if (abs(car.x-p.x)<28 && abs(car.y-p.y)<23) clear=false;
        for (Point old : labels)
            if (abs(old.x-p.x)<40 && abs(old.y-p.y)<29) clear=false;
        if (clear) return p;
    }
    return {pos.x,pos.y-26};
}

void vehicles(Canvas& c,const View& v,const Fleet& f) {
    vector<Point> cars,labels;
    for (const Robot& r : f.bots)
        cars.push_back({v.x(r.pos.x),v.y(r.pos.y)});
    for (int i=0;i<int(cars.size());++i) {
        Point p=cars[i];
        Point label=labelCenter(p,cars,labels);
        labels.push_back(label);
        c.line(p.x,p.y,label.x,label.y,palette[i],3);
    }
    for (int i=0;i<int(cars.size());++i) {
        Point p=cars[i],label=labels[i];
        c.dot(p.x,p.y,8,white);
        c.dot(p.x,p.y,5,palette[i]);
        c.box(label.x-19,label.y-13,38,27,white,9);
        c.box(label.x-17,label.y-11,34,23,palette[i],7);
        c.text(label.x,label.y,"R"+to_string(i+1),14,white,true,true);
    }
}

// 路线仅显示当前一段。取件或送达中间站后再显示下一段。
void fleetRoutes(Canvas& c,const View& v,const Fleet& f) {
    for (int i=0;i<int(f.bots.size());++i) {
        const auto& path=f.bots[i].route;
        int color=palette[i];
        for (int k=1;k<int(path.size());++k) {
            Point a=path[k-1],b=path[k];
            int shift=(i-2)*2;
            int dx=a.x==b.x ? shift : 0;
            int dy=a.y==b.y ? shift : 0;
            c.line(v.x(a.x)+dx,v.y(a.y)+dy,v.x(b.x)+dx,v.y(b.y)+dy,color,4);
        }
        if (!path.empty()) {
            Point end=path.back();
            c.dot(v.x(end.x),v.y(end.y),9,white);
            c.dot(v.x(end.x),v.y(end.y),7,color);
            c.dot(v.x(end.x),v.y(end.y),3,white);
        }
    }
    vehicles(c,v,f);
    if (v.current.inside(v.hover))
        c.dot(v.x(v.hover.x),v.y(v.hover.y),5,0xE49625);
}

void fleetPanel(Canvas& c,const View& v,const Fleet& f) {
    int completed=f.completed();
    int n=int(f.bots.size());
    string state=v.paused ? "已暂停" : "运行中";
    if (f.finished()) state="已结束";
    c.box(1002,90,254,155,0x104C41,16);
    c.text(1020,116,"配送进度",16,0xDDF3E8,true);
    c.text(1209,116,state,15,0xCDFA97,true,true);
    c.text(1020,157,to_string(completed)+" / "+to_string(f.jobs.size()),30,white,true);
    c.text(1187,162,"第 "+to_string(f.clock)+" 轮",15,white,false,true);
    c.box(1022,188,214,6,0x42796A,3);
    int w=214*completed/int(f.jobs.size());
    if (w>0) c.box(1022,188,max(6,w),6,0xCCF69B,3);
    int waiting=0,failed=0,cancelled=0;
    for (const Job& j : f.jobs) {
        if (j.state==PENDING) ++waiting;
        if (j.state==FAILED) ++failed;
        if (j.state==CANCELED) ++cancelled;
    }
    c.text(1020,217,"待派 "+to_string(waiting)+"    失败 "+to_string(failed)
        +"    取消 "+to_string(cancelled),14,0xDCF3E7);
    int spacing=n<=3 ? 104 : (n==4 ? 90 : 76);
    int top=256;
    for (int i=0;i<n;++i) {
        const Robot& r=f.bots[i];
        int y=top+i*spacing,color=palette[i];
        c.box(1002,y,254,spacing-7,white,12);
        c.box(1016,y+11,41,24,color,7);
        c.text(1036,y+22,"R"+to_string(i+1),15,white,true,true);
        c.text(1065,y+22,r.status,15,ink,true);
        c.text(1208,y+22,to_string(r.power*100/fullPower)+"%",14,gray,true,true);
        c.box(1185,y+35,46,4,0xE1EDEB);
        c.box(1185,y+35,max(1,r.power*46/fullPower),4,color);
        if (r.job>=0) {
            const Job& j=f.jobs[r.job];
            string dest=position(f.map,j.target(f.map));
            c.text(1018,y+52,"#"+to_string(j.task.id)+"   →   "+dest,15,ink);
            if (n<=3) {
                string s="行走 "+to_string(r.moved)+" 步    等待 "+to_string(r.waits)+" 轮";
                if (j.stops.size()>1)
                    s="第 "+to_string(j.next+1)+" / "+to_string(j.stops.size())+" 站";
                c.text(1018,y+77,s,14,gray);
            }
        } else {
            c.text(1018,y+52,"已送 "+to_string(r.delivered)+" 单    移动 "+to_string(r.moved)+" 步",14,gray);
        }
    }
    if (n==1 && f.jobs.size()==1 && f.jobs[0].stops.size()>1) {
        const Job& j=f.jobs[0];
        c.text(1012,389,"送达顺序",16,ink,true);
        for (int i=0;i<int(j.stops.size());++i) {
            string name=f.map.places[j.stops[i]-1].name;
            int color=i<j.next ? green : gray;
            c.text(1015,421+29*i,to_string(i+1)+"   "+name,14,color);
            if (i<j.next) c.text(1194,421+29*i,"已到",13,green);
        }
    }
    int base=n<=3 ? 606 : 646;
    c.box(1002,base,254,780-base,white,13);
    c.text(1018,base+22,"D   前方封路      S   保存快照",14,green,true);
    c.text(1018,base+51,"空格  暂停 / 继续     N   单步",14,ink);
    c.text(1018,base+80,"F   调速     G   网格     R   重跑",14,ink);
    c.text(1018,base+109,"Esc  返回      左键封路 / 右键恢复",13,gray);
    if (n<=3) c.text(1018,base+144,"遇阻 "+to_string(f.conflicts)+" 次    "+
                             (v.fast ? "加速演示" : "常速演示"),14,gray);
    c.text(24,799,"地图模拟  /  "+campusNames[f.map.campus],15,gray);
    if (v.current.inside(v.hover))
        c.text(285,799,"坐标 ("+to_string(v.hover.x)+", "+to_string(v.hover.y)+")",15,gray);
    c.text(527,799,f.message,15,green,true);
    c.text(895,799,"P 保存图片",14,gray);
}

void paintFleet(Canvas& c,const View& v,const Fleet& f) {
    c.text(528,42,"车队调度",17,green,true);
    for (int i=0;i<int(f.bots.size());++i) {
        c.dot(656+i*65,44,6,palette[i]);
        c.text(668+i*65,42,"R"+to_string(i+1),15,gray,true);
    }
    c.box(1002,22,254,44,0xE3EEE9,12);
    string mode=f.jobs.size()==1 && f.jobs[0].stops.size()>1 ? "多目的地" : policies[f.policy];
    c.text(1129,43,names[f.method]+"   /   "+mode,16,green,true,true);
    drawRoads(c,v);
    fleetRoutes(c,v,f);
    fleetPanel(c,v,f);
}

void paint(Graphics& g,const View& v) {
    Canvas c{g};
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    c.box(0,0,W,H,0xF5F8F6);
    c.box(24,20,49,49,green,14);
    c.line(38,54,38,37,white,3);
    c.line(38,37,58,37,white,3);
    c.dot(38,54,5,white);
    c.dot(58,37,5,0xC5F87F);
    c.text(85,41,"珞珈智行",25,ink,true);
    c.line(220,32,220,58,0xCDDAD5);
    c.text(240,43,v.current.campus ? "武汉大学 · "+campusNames[v.current.campus] : "自定义实验地图",18,gray);
    if (v.fleet) {
        paintFleet(c,v,*v.fleet);
        return;
    }
    int a=560;
    for (auto item : {pair<int,string>{0xB5D5FB,"已搜索"},{blue,"待行驶"},{green,"已走过"},{0xD76332,"封路"}}) {
        c.dot(a,44,6,item.first);
        c.text(a+12,43,item.second,15,gray);
        a+=108;
    }
    c.box(1002,22,254,44,0xE3EEE9,12);
    c.text(1129,43,names[v.method]+"   /   四方向寻路",16,green,true,true);

    drawRoads(c,v);
    route(c,v);
    string state;
    if (v.finished()) state = v.r.path.empty() ? "终点不可达" : "已到达";
    else if (v.paused) state="已暂停";
    else if (v.explored<v.count()) state="搜索中";
    else state="配送中";
    c.box(1002,90,254,287,0x104C41,16);
    c.text(1021,119,"配送任务",16,0xDDF3E8);
    c.text(1021,159,state,26,0xD5FAA1,true);
    c.line(1033,209,1033,257,0x86B4A3,2);
    c.dot(1033,209,6,0xCEFA96);
    c.dot(1033,257,6,0xFFA584);
    c.text(1050,208,position(v.current,v.current.start),17,white,true);
    c.text(1050,256,position(v.current,v.current.goal),17,white,true);
    c.box(1026,301,206,6,0x437569,3);
    int pct = v.r.steps()>0 ? 206*v.step/v.r.steps() : (v.r.steps()==0 ? 206 : 0);
    if (pct>=6) c.box(1026,301,pct,6,0xC7F687,3);
    c.text(1022,339,"本段已走  "+to_string(v.step)+" 步",15,white);
    c.text(1192,339,v.fast ? "加速" : "常速",14,0xD5FAA1);
    c.box(1002,391,254,116,white,14);
    c.text(1021,420,"最短步数",15,gray);
    c.text(1142,420,"搜索节点",15,gray);
    c.text(1020,465,v.r.steps()<0 ? "—" : to_string(v.r.steps()),30,ink,true);
    c.text(1141,465,to_string(v.explored),30,ink,true);
    c.line(1128,411,1128,486,0xE4ECE7);
    c.box(1002,521,254,259,white,14);
    c.text(1021,549,"演示操作",17,ink,true);
    string keys[]={"D","空格","G","F","R","Esc"};
    string labels[]={"前方封路","暂停 / 继续","显示 / 隐藏网格","切换速度","从起点重跑","返回控制台"};
    for (int i=0;i<6;++i) {
        int y=586+33*i;
        c.box(1023,y-12,46,25,0xE4F0EB,6);
        c.text(1046,y,keys[i],14,green,true,true);
        c.text(1081,y,labels[i],15,gray);
    }
    c.text(24,801,v.current.campus ? "校园示意图  ·  64 × 46" : "自定义网格  ·  "+to_string(v.current.width)+" × "+to_string(v.current.height),14,gray);
    c.text(295,801,"左键封路  右键恢复  P 保存图片",14,gray);
    if (v.current.inside(v.hover))
        c.text(525,801,"坐标  ("+to_string(v.hover.x)+", "+to_string(v.hover.y)+")",14,gray);
    c.text(741,801,v.note,15,green,true);
}

// 绘制原始分辨率的画面，不受投影仪或窗口缩放影响。
bool saveFrame(const View& v,const filesystem::path& output) {
    Bitmap image(W,H,PixelFormat32bppARGB);
    if (image.GetLastStatus()!=Ok) return false;
    {
        Graphics g(&image);
        paint(g,v);
    }
    return savePng(image,output.c_str());
}

void capture(View& v) {
    // 按顺序编号，连续截取前后画面不会覆盖。
    static int index=1;
    error_code ec;
    filesystem::create_directories("preview",ec);
    string name;
    filesystem::path output;
    if (!ec) {
        do {
            name="frame-"+to_string(index++)+".png";
            output=filesystem::path("preview")/name;
        } while (filesystem::exists(output,ec) && !ec);
    }
    bool ok=!ec && saveFrame(v,output);
    string note=ok ? "已保存 preview/"+name : "导出失败，请检查目录";
    if (v.fleet) v.fleet->message=note;
    else v.note=note;
}

// 只用随项目提供的任务文件来复现 README 画面，不读取个人存档。
bool sampleFleet(int campus,const wchar_t* file,int rounds) {
    Map m(1,1);
    if (!loadCampus(m,campus)) return false;
    string book=campus==1 ? "tasks" : "tasks"+to_string(campus);
    ifstream input("data/"+book+".txt");
    vector<Task> tasks;
    if (!readTasks(input,tasks,campus)) return false;
    Fleet sim(m,ASTAR,SCORE);
    if (!sim.setup(tasks,3,100)) return false;
    View view(sim.map,ASTAR);
    view.fleet=&sim;
    for (int i=0;i<rounds;++i) sim.step();
    if (!saveFrame(view,file)) return false;
    if (campus==1) {
        view.detour();
        if (view.current.cells==m.cells) return false;
        if (!saveFrame(view,L"preview/closure.png")) return false;
    }
    sim.run();
    return sim.completed()==int(tasks.size());
}

bool sampleTour() {
    Map m(1,1);
    if (!loadCampus(m,1)) return false;
    Comparison plan=planTour(m,1,{2,7,12,14},ASTAR);
    if (!plan.error.empty()) return false;
    const Tour& t=plan.exact;
    Fleet sim(m,ASTAR,FIFO);
    if (!sim.setup({{1,1,t.order.back(),3}},1,100)) return false;
    sim.jobs[0].stops.assign(t.order.begin()+1,t.order.end());
    View view(sim.map,ASTAR);
    view.fleet=&sim;
    for (int i=0;i<t.legs.front()+2;++i) sim.step();
    if (sim.jobs[0].next!=1) return false;
    return saveFrame(view,L"preview/tour.png");
}

bool sampleRoute() {
    Map m(1,1);
    if (!loadCampus(m,1)) return false;
    View view(m,ASTAR);
    // 不调用 plan，避免将生成演示图的路线计入用户的历史记录。
    view.r=search(view.current,view.method);
    if (!validPath(m,view.r) || view.r.steps()<6) return false;
    view.explored=view.count();
    view.step=3;
    if (!saveFrame(view,L"preview/delivery.png")) return false;
    Point block=view.r.path[6];
    view.current.start=view.robot();
    if (!view.current.change(block,true)) return false;
    view.r=search(view.current,view.method);
    if (!validPath(view.current,view.r)) return false;
    view.step=0;
    view.explored=view.count();
    view.note="已封路，路线已更新";
    return saveFrame(view,L"preview/detour.png");
}

View* active = nullptr;
float scale=1;
int offsetX=0,offsetY=0;

LRESULT CALLBACK windowProc(HWND hwnd,UINT msg,WPARAM key,LPARAM param) {
    View& v=*active;
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT info;
        HDC dc=BeginPaint(hwnd,&info);
        RECT rect;
        GetClientRect(hwnd,&rect);
        int w=rect.right,h=rect.bottom;
        if (w>0 && h>0) {
            scale=min(float(w)/W,float(h)/H);
            offsetX=int((w-W*scale)/2);
            offsetY=int((h-H*scale)/2);
            // 双缓冲。先画完整帧，最后一次性显示。
            Bitmap frame(W,H,PixelFormat32bppPARGB);
            {
                Graphics g(&frame);
                paint(g,v);
            }
            Graphics screen(dc);
            SolidBrush bg(rgb(0xF5F8F6));
            screen.FillRectangle(&bg,0,0,w,offsetY);
            screen.FillRectangle(&bg,0,0,offsetX,h);
            screen.FillRectangle(&bg,w-offsetX-1,0,offsetX+1,h);
            screen.FillRectangle(&bg,0,h-offsetY-1,w,offsetY+1);
            screen.DrawImage(&frame,offsetX,offsetY,int(W*scale),int(H*scale));
        }
        EndPaint(hwnd,&info);
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_TIMER:
        if (v.paused || v.finished() || IsIconic(hwnd)) return 0;
        v.tick();
        break;
    case WM_KEYDOWN:
        if (param & (1L<<30)) return 0;
        if (key==VK_ESCAPE) { DestroyWindow(hwnd); return 0; }
        if (key=='P') capture(v);
        if (key==VK_SPACE) v.paused=!v.paused;
        if (key=='G') v.grid=!v.grid;
        if (key=='R') v.restart();
        if (key=='F') v.fast=!v.fast;
        if (key=='D') v.detour();
        if (key=='S' && v.fleet) {
            v.fleet->message=v.fleet->save("fleet.txt") ? "快照已保存 · 菜单 20 恢复" : "保存失败";
        }
        if (key=='N' && v.fleet) {
            v.paused=true;
            v.fleet->step();
        }
        break;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN: {
        int u=int((int(LOWORD(param))-offsetX)/scale)-v.left;
        int w=int((int(HIWORD(param))-offsetY)/scale)-v.top;
        Point p = u<0 || w<0 ? Point{-1,-1} : Point{u/v.cell,w/v.cell};
        if (msg==WM_MOUSEMOVE && p==v.hover) return 0;
        v.hover=p;
        if (msg!=WM_MOUSEMOVE && v.current.inside(p))
            v.change(p,msg==WM_LBUTTONDOWN);
        break;
    }
    case WM_DESTROY:
        KillTimer(hwnd,1);
        PostQuitMessage(0);
        return 0;
    default: return DefWindowProcW(hwnd,msg,key,param);
    }
    InvalidateRect(hwnd,nullptr,FALSE);
    return 0;
}
} // namespace

static void openWindow(View& view) {
    active=&view;
    GdiplusStartupInput input;
    ULONG_PTR token;
    if (GdiplusStartup(&token,&input,nullptr)!=Ok) {
        MessageBoxW(nullptr,L"无法启动图形库，请查看控制台结果。",L"提示",MB_OK);
        return;
    }
    WNDCLASSW wc{};
    wc.lpfnWndProc=windowProc;
    wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpszClassName=L"LuojiaRoute";
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    RegisterClassW(&wc);
    RECT area{};
    SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    int w=min(W+16,int(area.right-area.left)-30);
    int h=min(H+39,int(area.bottom-area.top)-30);
    HWND hwnd=CreateWindowW(wc.lpszClassName,L"珞珈智行   /   校园配送机器人",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,w,h,nullptr,nullptr,wc.hInstance,nullptr);
    if (hwnd) {
        ShowWindow(hwnd,SW_SHOW);
        SetTimer(hwnd,1,40,nullptr);
        MSG msg;
        while (GetMessageW(&msg,nullptr,0,0)>0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    } else {
        MessageBoxW(nullptr,L"无法打开地图，请查看控制台结果。",L"提示",MB_OK);
    }
    UnregisterClassW(wc.lpszClassName,wc.hInstance);
    GdiplusShutdown(token);
    active=nullptr;
}


void showMap(Map& m,Method method) {
    View view(m,method);
    view.plan();
    openWindow(view);
}

void showFleet(Fleet& sim) {
    Fleet initial=sim;
    View view(sim.map,sim.method);
    view.fleet=&sim;
    view.initial=&initial;
    if (!sim.clock) sim.step();
    openWindow(view);
}

bool exportPreviews() {
    error_code ec;
    filesystem::create_directories("preview",ec);
    if (ec) return false;
    GdiplusStartupInput input;
    ULONG_PTR token;
    if (GdiplusStartup(&token,&input,nullptr)!=Ok) return false;
    bool ok=sampleRoute() &&
            sampleFleet(1,L"preview/fleet.png",9) &&
            sampleFleet(2,L"preview/humanities.png",9) &&
            sampleFleet(3,L"preview/engineering.png",16) &&
            sampleTour();
    GdiplusShutdown(token);
    return ok;
}
