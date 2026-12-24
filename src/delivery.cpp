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

void deliveryMenu(const Map& m,Method method) {
    if (!m.campus) {
        cout << "请在菜单 15 选择学部。\n";
        return;
    }
    int mode=number("1 示例路线  2 自选取送地点  0 返回：",0,2);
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

// [归属登记] 徐维鑫负责的 C1-C3 模块（任务簿 / 多站配送 / 统计实验）；本行仅为署名登记，下一提交原样还原。
