// AI 参考实现。配送顺序由距离矩阵决定，不按直线距离估算。
#include "delivery.h"
#include "robot.h"
#include "app.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <numeric>
using namespace std;

Result pathBetween(const Map& m, Point from, Point to, Method method) {
    if (!m.open(from) || !m.open(to))
        return {};
    Map trial=m;
    trial.start=from;
    trial.goal=to;
    return search(trial,method);
}

using Matrix=vector<vector<int>>;

static Matrix distanceTable(const Map& m, const vector<int>& ids, Method method) {
    int n=int(ids.size());
    Matrix d(n,vector<int>(n));
    for (int i=0;i<n;++i) {
        for (int j=i+1;j<n;++j) {
            Point a=m.places[ids[i]-1].gate;
            Point b=m.places[ids[j]-1].gate;
            // 四方向无向道路，反向走的代价相同。
            d[i][j]=pathBetween(m,a,b,method).steps();
            d[j][i]=d[i][j];
        }
    }
    return d;
}

static Tour makeTour(const vector<int>& ids,const Matrix& d,const vector<int>& sequence) {
    Tour t;
    int last=0;
    t.order.push_back(ids[0]);
    t.distance=0;
    for (int point : sequence) {
        int steps=d[last][point];
        if (steps<0) return {};
        t.distance+=steps;
        t.legs.push_back(steps);
        t.order.push_back(ids[point]);
        last=point;
    }
    return t;
}

static vector<int> nearestOrder(const Matrix& d) {
    int n=int(d.size());
    vector<bool> used(n);
    vector<int> order;
    int current=0;
    used[current]=true;
    for (int i=1;i<n;++i) {
        int best=-1;
        for (int j=1;j<n;++j) {
            if (used[j]) continue;
            if (best<0 || d[current][j]<d[current][best])
                best=j;
        }
        order.push_back(best);
        used[best]=true;
        current=best;
    }
    return order;
}

Comparison planTour(const Map& m,int from,const vector<int>& to,Method method) {
    Comparison result;
    if (to.size()<2 || to.size()>6) {
        result.error="请选择 2 到 6 个送达点";
        return result;
    }
    vector<int> ids={from};
    ids.insert(ids.end(),to.begin(),to.end());
    vector<bool> used(m.places.size()+1);
    for (int id : ids) {
        if (id<1 || id>int(m.places.size()) || used[id]) {
            result.error="地点编号错误或重复";
            return result;
        }
        used[id]=true;
        if (!m.open(m.places[id-1].gate)) {
            result.error=m.places[id-1].name+"入口封闭";
            return result;
        }
    }
    Matrix d=distanceTable(m,ids,method);
    for (int j=1;j<int(ids.size());++j) {
        if (d[0][j]<0) {
            result.error="无法抵达"+m.places[ids[j]-1].name;
            return result;
        }
    }
    result.greedy=makeTour(ids,d,nearestOrder(d));
    vector<int> order(to.size());
    iota(order.begin(),order.end(),1);
    // 起点固定，从第一个排列开始，不要求最后返回取件点。
    do {
        Tour t=makeTour(ids,d,order);
        ++result.tried;
        if (result.exact.distance<0 || t.distance<result.exact.distance)
            result.exact=t;
    } while (next_permutation(order.begin(),order.end()));
    return result;
}

static void printTour(ostream& out,const Map& m,const Tour& tour) {
    out << m.places[tour.order.front()-1].name;
    for (int i=0;i<int(tour.legs.size());++i) {
        out << " → " << tour.legs[i] << " 步 → "
            << m.places[tour.order[i+1]-1].name;
    }
    out << "\n共 " << tour.distance << " 步\n";
}

static const StopWindow* findWindow(const vector<StopWindow>& windows,int place) {
    for (const StopWindow& w : windows)
        if (w.place==place) return &w;
    return nullptr;
}

string validateWindows(const vector<StopWindow>& windows,int from) {
    if (from<1) return "取件地点编号不存在";
    if (windows.size()<2 || windows.size()>6)
        return "限时配送需要 2 到 6 个送达点";
    vector<int> used;
    for (const StopWindow& w : windows) {
        if (w.place<1) return "送达地点编号不存在";
        if (w.place==from) return "送达点不能与取件点相同";
        if (find(used.begin(),used.end(),w.place)!=used.end())
            return "地点编号错误或重复";
        if (w.open<0 || w.close<w.open)
            return "时间窗不合法：关闭轮次不能早于开放轮次";
        used.push_back(w.place);
    }
    return "";
}

bool scheduleStops(const Tour& tour,const vector<StopWindow>& windows,
                   vector<int>& arrivals,int& finish,int& badPlace,
                   int& badArrival,int& badClose) {
    arrivals.clear();
    finish=-1;
    badPlace=badArrival=badClose=-1;
    if (tour.order.empty() || tour.legs.size()+1!=tour.order.size())
        return false;
    arrivals.push_back(0);
    int time=0;
    for (int i=0;i<int(tour.legs.size());++i) {
        const StopWindow* w=findWindow(windows,tour.order[i+1]);
        if (!w || tour.legs[i]<0) {
            badPlace=tour.order[i+1];
            return false;
        }
        time+=tour.legs[i];
        if (time<w->open) time=w->open;   // 早到等待到开放轮次再服务
        arrivals.push_back(time);
        if (time>w->close) {
            badPlace=w->place;
            badArrival=time;
            badClose=w->close;
            return false;
        }
    }
    finish=time;
    return true;
}

TimedTour chooseTimedTour(const Map& m,int from,const vector<StopWindow>& windows,
                          Method method) {
    TimedTour result;
    result.error=validateWindows(windows,from);
    if (!result.error.empty()) return result;
    int n=int(windows.size());
    vector<int> ids={from};
    for (const StopWindow& w : windows) ids.push_back(w.place);
    for (int id : ids) {
        if (id<1 || id>int(m.places.size())) {
            result.error="地点编号不存在";
            return result;
        }
        if (!m.open(m.places[id-1].gate)) {
            result.error=m.places[id-1].name+"入口封闭";
            return result;
        }
    }
    Matrix d=distanceTable(m,ids,method);
    for (int j=1;j<=n;++j) {
        if (d[0][j]<0) {
            result.error="无法抵达"+m.places[ids[j]-1].name;
            return result;
        }
    }
    vector<int> order(n);
    iota(order.begin(),order.end(),1);
    Tour bestByDistance;
    do {
        Tour t=makeTour(ids,d,order);
        if (t.distance<0) continue;
        if (bestByDistance.distance<0 || t.distance<bestByDistance.distance)
            bestByDistance=t;
        vector<int> arrivals;
        int finish=-1,badPlace=-1,badArrival=-1,badClose=-1;
        if (!scheduleStops(t,windows,arrivals,finish,badPlace,badArrival,badClose))
            continue;
        // 可行顺序中先比完成轮次，再比总步数，保证结果确定。
        if (result.finish<0 || finish<result.finish ||
            (finish==result.finish && t.distance<result.tour.distance)) {
            result.tour=t;
            result.arrivals=arrivals;
            result.finish=finish;
        }
    } while (next_permutation(order.begin(),order.end()));
    if (result.finish>=0)
        return result;
    // 全部顺序均不可行时，用无时间窗的最短顺序定位首个冲突站点。
    result.tour=bestByDistance;
    vector<int> arrivals;
    int finish=-1,badPlace=-1,badArrival=-1,badClose=-1;
    scheduleStops(bestByDistance,windows,arrivals,finish,badPlace,badArrival,badClose);
    result.arrivals=arrivals;
    result.conflictPlace=badPlace;
    result.conflictArrival=badArrival;
    result.conflictClose=badClose;
    if (badPlace>=1) {
        result.error="全部顺序均不可行：最短顺序中站点 "+m.places[badPlace-1].name
            +" 最早到达 "+to_string(badArrival)+" 轮，超过关闭轮次 "+to_string(badClose);
    } else {
        result.error="全部顺序均不可行";
    }
    return result;
}

void deliveryMenu(const Map& m,Method method) {
    if (!m.campus) {
        cout << "请在菜单 15 选择学部。\n";
        return;
    }
    int mode=number("1 示例路线  2 自选取送地点  3 限时配送（时间窗）  0 返回：",0,3);
    if (!mode) return;
    int start=1;
    vector<int> to={2,7,12,14};
    if (m.campus==2) to={6,7,12,14};
    if (m.campus==3) to={5,9,15,14};
    if (mode==2) {
        listPlaces(m);
        start=number("取件地点编号：",1,placeCount);
        int n=number("目的地数量（2~6）：",2,6);
        to.clear();
        while (int(to.size())<n) {
            int id=number("送达地点编号（0 取消）：",0,placeCount);
            if (!id) return;
            if (id==start || find(to.begin(),to.end(),id)!=to.end()) {
                cout << "该地点已经选过。\n";
                continue;
            }
            to.push_back(id);
        }
    }
    if (mode==3) {
        listPlaces(m);
        start=number("取件地点编号：",1,placeCount);
        int n=number("目的地数量（2~6）：",2,6);
        vector<StopWindow> windows;
        while (int(windows.size())<n) {
            int id=number("送达地点编号（0 取消）：",0,placeCount);
            if (!id) return;
            bool repeated=id==start;
            for (const StopWindow& w : windows)
                if (w.place==id) repeated=true;
            if (repeated) {
                cout << "该地点已经选过。\n";
                continue;
            }
            int open=number("开放轮次（0~9999）：",0,9999);
            int close=number("关闭轮次（不早于开放轮次）：",open,9999);
            windows.push_back({id,open,close});
        }
        TimedTour timed=chooseTimedTour(m,start,windows,method);
        if (!timed.error.empty()) {
            cout << timed.error << '\n';
            return;
        }
        cout << "限时配送顺序（" << names[method] << "，早到等待，末站结束）\n"
             << m.places[timed.tour.order[0]-1].name << "  第 0 轮出发\n";
        for (int i=0;i<int(timed.tour.legs.size());++i) {
            cout << "第 " << i+1 << " 站  "
                 << m.places[timed.tour.order[i+1]-1].name
                 << "  行走 " << timed.tour.legs[i] << " 步，第 "
                 << timed.arrivals[i+1] << " 轮到达\n";
        }
        cout << "共 " << timed.tour.distance << " 步，第 " << timed.finish << " 轮完成。\n";
        return;
    }
    Comparison plan=planTour(m,start,to,method);
    if (!plan.error.empty()) {
        cout << plan.error << '\n';
        return;
    }
    ofstream file("tour.txt");
    for (ostream* output : vector<ostream*>{&cout,&file}) {
        ostream& out=*output;
        out << campusNames[m.campus] << "  " << names[method] << "  末站结束，不返回起点\n";
        out << "最近邻    ";
        printTour(out,m,plan.greedy);
        out << "全排列（" << plan.tried << " 种）    ";
        printTour(out,m,plan.exact);
        out << "全排列节省 " << plan.greedy.distance-plan.exact.distance << " 步。\n";
    }
    file.close();
    if (!file) cout << "未能写入 tour.txt。\n";
    int play=number("1 演示最近邻  2 演示全排列最短路线  0 返回：",0,2);
    if (!play) return;
    const Tour& tour=play==1 ? plan.greedy : plan.exact;
    Fleet sim(m,method,FIFO);
    if (!sim.setup({{1,start,tour.order.back(),3}},1,100)) return;
    if (!sim.setStart(1,start,100)) return;
    sim.jobs[0].stops.assign(tour.order.begin()+1,tour.order.end());
    showFleet(sim);
    sim.print(cout);
}
