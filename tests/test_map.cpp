// 三个学部共用同一套坐标、连通性和文件校验。
#include "team_tests.h"
#include "tasks.h"
#include "delivery.h"
#include "route.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace std;

static bool validCampusPairs(const Map& m) {
    int passed=0;
    for (const Place& a : m.places) {
        for (const Place& b : m.places) {
            if (!m.open(a.gate) || !m.open(b.gate))
                return false;
            Map trial=m;
            trial.start=a.gate;
            trial.goal=b.gate;
            int reference=search(trial,BFS).steps();
            if (reference<0) return false;
            for (Method method : {ASTAR,DIJKSTRA}) {
                Result r=search(trial,method);
                if (r.steps()!=reference || !validPath(trial,r))
                    return false;
            }
            ++passed;
        }
    }
    cout << "  " << campusNames[m.campus] << "  " << passed << " 组入口\n";
    return passed==placeCount*placeCount;
}

static bool mapRoundTrip(Map m) {
    Result first=search(m,ASTAR);
    if (first.steps()<2) return false;
    Point mid=first.path[first.path.size()/2];
    if (!m.change(mid,true)) return false;
    stringstream data;
    m.write(data);
    Map other(1,1);
    if (!other.read(data)) return false;
    if (m.cells!=other.cells || m.campus!=other.campus ||
        !(m.start==other.start) || !(m.goal==other.goal))
        return false;
    if (m.places.size()!=other.places.size()) return false;
    for (int i=0;i<placeCount;++i) {
        if (m.places[i].name!=other.places[i].name ||
            !(m.places[i].gate==other.places[i].gate))
            return false;
    }
    return other.change(mid,false) && search(other,ASTAR).steps()==first.steps();
}

static bool taskCampusIsolation(const Map& m) {
    int id=m.campus;
    string path=id==1 ? "data/tasks.txt" : "data/tasks"+to_string(id)+".txt";
    ifstream in(path);
    vector<Task> orders;
    if (!readTasks(in,orders,id) || orders.size()!=6) return false;
    ostringstream out;
    writeTasks(out,orders,id);
    vector<Task> copy;
    istringstream good(out.str());
    if (!readTasks(good,copy,id) || copy.size()!=orders.size()) return false;
    for (size_t i=0;i<copy.size();++i) {
        Task a=orders[i],b=copy[i];
        if (a.id!=b.id || a.from!=b.from || a.to!=b.to || a.goods!=b.goods ||
            a.release!=b.release || a.priority!=b.priority)
            return false;
    }
    // 即使地点编号碰巧相同，也拒绝导入错误的学部。
    istringstream wrong(out.str());
    if (readTasks(wrong,copy,id%3+1)) return false;
    ostringstream log;
    return batchPlan(m,orders,ASTAR,log).reachable==6;
}

static bool campusInvalid() {
    Map previous=campusMap();
    Map m=previous;
    for (const string& data : vector<string>{
        "", "LJC1 2 1 H 2 0 63", "LJC1 1 1 H 46 0 1",
        "LJC1 1 1 V 2 -1 3","LJC1 1 1 H 5 19 0",
        "LJC1 1 1 ? 1 1 2","LJC1 1 1 V 64 0 45",
        "LJC1 1 1 H 1 1 10 A 3 1 3 2 A 4 1 4 2"
    }) {
        istringstream in(data);
        if (readCampus(in,m,1)) return false;
    }
    // 两块互不连通的平行道路。所有入口都合法，只有连通检查能发现问题。
    stringstream islands;
    islands << "LJC1 1 2 H 2 0 20 H 5 0 20\n";
    for (int i=0;i<placeCount;++i)
        islands << "P" << i << ' ' << i << ' ' << (i%2==0 ? 2 : 5) << " 3 4\n";
    if (readCampus(islands,m,1)) return false;

    for (const string& data : vector<string>{
        "LJ1 0 3 2 0 0 2 1 ... ..X",
        "LJ1 0 3 2 0 0 2 1 ### ...",
        "LJ1 1 3 2 0 0 2 1 ... ...",
        "LJ1 0 3 2 0 0 2 1 ...",
        "LJ1 0 65 1 0 0 64 0"
    }) {
        istringstream in(data);
        if (m.read(in)) return false;
    }
    return previous.cells==m.cells && previous.start==m.start &&
           previous.goal==m.goal && previous.campus==m.campus;
}

static bool checkScan() {
    // 三张小地图分别有等长备选、需要绕行和只有唯一通道。
    Map square(3,3);
    Map bridge(5,1);
    Map bypass(4,2);
    bypass.goal={3,0};
    for (Map m : {square,bridge,bypass,campusMap()}) {
        Map original=m;
        Result r=search(m,ASTAR);
        auto lengths=scanRoute(m,r,ASTAR);
        if (int(lengths.size())!=r.steps()-1) return false;
        if (m.cells!=original.cells || !(m.start==original.start) || !(m.goal==original.goal))
            return false;
        for (int i=1;i<r.steps();++i) {
            Map trial=original;
            if (!trial.change(r.path[i],true)) return false;
            if (lengths[i-1]!=search(trial,BFS).steps()) return false;
        }
    }
    if (scanRoute(bridge,search(bridge,BFS),ASTAR)!=vector<int>{-1,-1,-1})
        return false;
    if (scanRoute(bypass,search(bypass,BFS),DIJKSTRA)!=vector<int>{5,5})
        return false;
    Map single(1,1);
    return scanRoute(single,search(single,ASTAR),BFS).empty();
}

bool testCampus() {
    Map m(1,1);
    for (int id=1;id<=3;++id) {
        if (!loadCampus(m,id) || m.campus!=id) return false;
        if (!validCampusPairs(m) || !mapRoundTrip(m) || !taskCampusIsolation(m))
            return false;
    }
    return campusInvalid() && checkScan();
}
