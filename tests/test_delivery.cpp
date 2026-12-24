#include "team_tests.h"
#include "delivery.h"
#include "experiment.h"
#include <algorithm>
#include <iostream>
#include <sstream>
using namespace std;

// 用 BFS 重新走一遍，检查送达顺序和每段代价。
static bool verifyTour(const Map& m,int from,vector<int> targets,const Tour& t) {
    if (t.order.size()!=targets.size()+1 || t.order.front()!=from)
        return false;
    vector<int> actual(t.order.begin()+1,t.order.end());
    sort(targets.begin(),targets.end());
    sort(actual.begin(),actual.end());
    if (actual!=targets || actual.size()!=t.legs.size()) return false;
    int total=0;
    for (int i=0;i<int(t.legs.size());++i) {
        Point a=m.places[t.order[i]-1].gate;
        Point b=m.places[t.order[i+1]-1].gate;
        int distance=pathBetween(m,a,b,BFS).steps();
        if (distance<0 || distance!=t.legs[i]) return false;
        total+=distance;
    }
    return total==t.distance;
}

static bool verifyExecution(const Map& m,const Tour& t) {
    Fleet f(m,ASTAR,FIFO);
    if (!f.setup({{1,t.order.front(),t.order.back(),1}},1,100))
        return false;
    f.bots[0].pos=m.places[t.order[0]-1].gate;
    f.jobs[0].stops.assign(t.order.begin()+1,t.order.end());
    int reached=0;
    while (!f.finished() && f.clock<2000) {
        f.step();
        if (f.jobs[0].next!=reached) {
            ++reached;
            if (reached!=f.jobs[0].next || reached>=int(t.order.size())) return false;
            if (!(f.bots[0].pos==m.places[t.order[reached]-1].gate)) return false;
        }
    }
    return f.completed()==1 && f.bots[0].moved==t.distance &&
           reached==int(t.legs.size());
}

static bool knownRoute() {
    // 三点在一条直线上，先就近向右会多走。固定从 x=5 出发。
    Map m(13,1);
    m.campus=1;
    for (int x : {5,0,7,12})
        m.places.push_back({to_string(x),{x,0},{x,0}});
    Comparison r=planTour(m,1,{2,3,4},ASTAR);
    // 5→7→12→0 = 19，5→0→7→12 = 17。
    if (!r.error.empty() || r.tried!=6 ||
        r.greedy.distance!=19 || r.exact.distance!=17)
        return false;
    return verifyTour(m,1,{2,3,4},r.exact);
}

static bool invalidRoute() {
    Map m=campusMap();
    for (const vector<int>& to : vector<vector<int>>{
        {},{2},{2,2},{1,3},{2,17},{0,3},{2,3,4,5,6,7,8}
    }) {
        if (planTour(m,1,to,ASTAR).error.empty())
            return false;
    }
    if (!m.change(m.places[7].gate,true)) return false;
    if (planTour(m,1,{2,8},ASTAR).error.empty()) return false;
    Map test(8,1);
    for (int i : {0,1,7})
        test.places.push_back({to_string(i),{i,0},{i,0}});
    test.change({4,0},true);
    return !planTour(test,1,{2,3},BFS).error.empty();
}

static bool checkSummary() {
    Map m=campusMap();
    Fleet f(m,ASTAR,NEAREST);
    if (!f.setup({{7,1,1,1,3,3},{9,3,4,1}},1,100)) return false;
    if (!f.cancel(9)) return false;
    f.run();
    Metrics s=summarize(f);
    if (s.done!=1 || s.cancelled!=1 || s.failed!=0 ||
        s.highDone!=1 || s.highWait!=0 || s.totalMoves!=0 ||
        s.lastArrival!=3 || s.totalWait!=0) return false;
    ostringstream summary;
    f.print(summary);
    return summary.str().find("已送达 1/2")!=string::npos;
}

static bool checkReport() {
    // 实验统一使用默认路况，调用者此前设置的路障不能被清除。
    Map m=campusMap();
    if (!m.change({23,32},true)) return false;
    vector<Trial> rows;
    ostringstream report;
    if (!experiments(m,report,&rows)) return false;
    if (rows.size()!=15 || m.open({23,32})) return false;
    if (report.str().find("三车逐单核对")==string::npos) return false;
    if (report.str().find("分优先级等待")==string::npos) return false;
    if (report.str().find("720 种排列")==string::npos) return false;
    if (report.str().find("等待分布对照")==string::npos) return false;
    bool found[3][6]={};
    for (const Trial& row : rows) {
        if (row.count<1 || row.count>5 || found[row.policy][row.count]) return false;
        found[row.policy][row.count]=true;
        const Metrics& s=row.metrics;
        if (s.done!=20 || s.failed || s.cancelled) return false;
        if (s.lastArrival!=row.rounds || row.rounds<1) return false;
        if (s.totalMoves>row.rounds*row.count) return false;
        if (s.busyTicks>row.rounds*row.count) return false;
        if (s.highDone!=7 || s.highWait>s.totalWait) return false;
    }
    Map other(4,4);
    return !experiments(other,report,&rows) && rows.empty();
}

static bool checkTourSnapshot() {
    Map m=campusMap();
    Comparison c=planTour(m,1,{2,7,12,14},ASTAR);
    if (!c.error.empty() || c.greedy.distance!=116 || c.exact.distance!=86)
        return false;
    Fleet f(m,ASTAR,FIFO);
    if (!f.setup({{1,1,c.exact.order.back(),3}},1,100)) return false;
    f.jobs[0].stops.assign(c.exact.order.begin()+1,c.exact.order.end());
    for (int i=0;i<c.exact.legs[0];++i) f.step();
    if (f.jobs[0].next!=1 || f.jobs[0].state!=TRANSIT) return false;
    stringstream saved;
    f.write(saved);
    Fleet restored(Map(1,1),BFS,SCORE);
    if (!restored.load(saved)) return false;
    if (restored.jobs[0].stops!=f.jobs[0].stops) return false;
    restored.run();
    return restored.completed()==1 && restored.bots[0].moved==86 &&
           restored.jobs[0].next==4;
}

static Map timedLine() {
    // 与 knownRoute 相同的直线示意图：四个地点坐标依次为 5、0、7、12。
    Map m(13,1);
    m.campus=1;
    for (int x : {5,0,7,12})
        m.places.push_back({to_string(x),{x,0},{x,0}});
    return m;
}

static bool checkTimed() {
    Map m=timedLine();
    // 无时间窗时最短顺序 1→2→3→4 会迟到；可行方案是更长的 1→3→4→2。
    vector<StopWindow> windows={{2,0,20},{3,0,8},{4,0,15}};
    TimedTour first=chooseTimedTour(m,1,windows,ASTAR);
    if (!first.error.empty() || first.tour.order!=vector<int>{1,3,4,2})
        return false;
    if (first.arrivals!=vector<int>{0,2,7,19} || first.finish!=19 ||
        first.tour.distance!=19)
        return false;
    Comparison untimed=planTour(m,1,{2,3,4},ASTAR);
    if (untimed.exact.distance!=17) return false;

    // 早到需要等到开放轮次再服务。
    TimedTour wait=chooseTimedTour(m,1,{{3,5,10},{2,0,20}},BFS);
    if (!wait.error.empty() || wait.tour.order!=vector<int>{1,3,2} ||
        wait.arrivals!=vector<int>{0,5,12} || wait.finish!=12)
        return false;

    // 时间窗参数校验：非法输入必须返回非空错误信息。
    if (validateWindows({},1).empty()) return false;
    if (validateWindows({{2,0,5}},1).empty()) return false;
    if (validateWindows({{2,0,5},{2,0,5}},1).empty()) return false;
    if (validateWindows({{2,5,4},{3,0,5}},1).empty()) return false;
    if (validateWindows({{1,0,5},{3,0,5}},1).empty()) return false;
    if (validateWindows({{2,-1,5},{3,0,5}},1).empty()) return false;
    if (chooseTimedTour(m,1,{{17,0,99},{2,0,99}},ASTAR).error.empty())
        return false;

    // 入口封闭、道路不通都要给出明确原因。
    Map closed=m;
    if (!closed.change(closed.places[2].gate,true)) return false;
    if (chooseTimedTour(closed,1,{{2,0,99},{3,0,99}},ASTAR).error.find("入口封闭")==string::npos)
        return false;
    Map broken(8,1);
    broken.campus=1;
    for (int x : {0,1,7})
        broken.places.push_back({to_string(x),{x,0},{x,0}});
    if (!broken.change({4,0},true)) return false;
    if (chooseTimedTour(broken,1,{{2,0,99},{3,0,99}},BFS).error.find("无法抵达")==string::npos)
        return false;

    // 全部顺序都不可行时报告首个冲突站点及其到达、关闭轮次。
    TimedTour none=chooseTimedTour(m,1,{{2,0,0},{3,0,0},{4,0,0}},ASTAR);
    if (none.error.find("不可行")==string::npos || none.conflictPlace<1)
        return false;
    if (none.conflictArrival<=none.conflictClose) return false;
    if (none.finish!=-1) return false;

    // 时间窗足够宽松时，最优完成轮次应与无时间窗的最短步数一致。
    Map campus=campusMap();
    vector<int> all={2,7,12,14,8,3};
    for (int n=2;n<=6;++n) {
        vector<int> ids(all.begin(),all.begin()+n);
        vector<StopWindow> wide;
        for (int id : ids) wide.push_back({id,0,9999});
        TimedTour result=chooseTimedTour(campus,1,wide,ASTAR);
        Comparison plain=planTour(campus,1,ids,ASTAR);
        if (!result.error.empty() || result.finish!=plain.exact.distance)
            return false;
    }
    return true;
}

bool testDelivery() {
    if (!checkReport() || !checkTourSnapshot() || !checkTimed()) return false;
    if (!knownRoute() || !invalidRoute() || !checkSummary()) return false;
    for (int id=1;id<=3;++id) {
        Map m(1,1);
        if (!loadCampus(m,id)) return false;
        vector<int> to;
        int expected=1;
        for (int n=1;n<=6;++n) {
            to.push_back(n+1);
            expected*=n;
            if (n<2) continue;
            Comparison r=planTour(m,1,to,ASTAR);
            if (!r.error.empty() || r.tried!=expected) return false;
            if (!verifyTour(m,1,to,r.greedy) || !verifyTour(m,1,to,r.exact))
                return false;
            if (r.exact.distance>r.greedy.distance || !verifyExecution(m,r.exact))
                return false;
        }
    }
    return true;
}
