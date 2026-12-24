// 逐轮核验移动约束，避免仅凭最终步数判断调度正确。
#include "team_tests.h"
#include "experiment.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdlib>
using namespace std;

static bool safeStep(Fleet& f) {
    vector<Robot> old=f.bots;
    f.step();
    for (int i=0;i<int(f.bots.size());++i) {
        const Robot& r=f.bots[i];
        if (!f.map.open(r.pos) || r.power<0 || r.power>fullPower)
            return false;
        int moved=abs(old[i].pos.x-r.pos.x)+abs(old[i].pos.y-r.pos.y);
        if (moved>1 || moved!=r.moved-old[i].moved)
            return false;
        if (moved && r.power!=old[i].power-1) return false;
        for (int j=0;j<i;++j) {
            const Robot& other=f.bots[j];
            if (r.pos==other.pos) return false;
            if (r.pos==old[j].pos && other.pos==old[i].pos)
                return false;
            if (r.job>=0 && r.job==other.job)
                return false;
        }
        if (r.job>=0 && f.jobs[r.job].owner!=i) return false;
    }
    for (int i=0;i<int(f.jobs.size());++i) {
        const Job& j=f.jobs[i];
        if (j.active() && (j.owner<0 || f.bots[j.owner].job!=i))
            return false;
        if (j.assigned>=0 && j.assigned<j.task.release)
            return false;
        if (j.state==COMPLETE && (j.picked<j.assigned || j.ended<j.picked))
            return false;
    }
    return true;
}

static bool checkDispatch() {
    Map m=campusMap();
    vector<Task> tasks={
        {1,8,2,3,1,0},
        {2,1,2,1,1,0},
        {3,7,2,2,3,0}
    };
    // 单车在三食堂。同一批单分别由先来、距离、优先级决定。
    for (Policy rule : {FIFO,NEAREST,SCORE}) {
        Fleet f(m,ASTAR,rule);
        if (!f.setup(tasks,1,100)) return false;
        f.step();
        if (f.bots[0].job!=int(rule)) return false;
    }
    Fleet f(m,ASTAR,FIFO);
    if (f.setup({},1,100) || f.setup(tasks,6,100) || f.setup(tasks,1,0))
        return false;
    if (f.setup({tasks[0],tasks[0]},1,100)) return false;
    if (!f.setup(tasks,1,100)) return false;
    f.step();
    if (f.jobs[0].state!=PICKUP || !f.cancel(1) || !f.cancel(3))
        return false;
    if (f.bots[0].job!=-1 || f.cancel(3)) return false;
    while (f.jobs[1].state!=TRANSIT && f.clock<20) f.step();
    if (f.cancel(2)) return false;
    f.run();
    return f.completed()==1 && summarize(f).cancelled==2;
}

static bool checkBattery() {
    Map m=campusMap();
    Fleet f(m,ASTAR,FIFO);
    if (!f.setup({{1,1,2,1}},1,1)) return false;
    f.step();
    if (f.jobs[0].state!=PENDING || f.bots[0].charges!=1) return false;
    f.run();
    if (f.completed()!=1 || f.jobs[0].assigned!=2 || f.bots[0].moved!=26)
        return false;
    // 延迟创建的任务在未创建时不能触发避让超时。
    if (!f.setup({{1,1,2,1,1,81}},1,100)) return false;
    f.run();
    return f.completed()==1 && f.jobs[0].assigned==81;
}

static bool checkCollision() {
    Map m=campusMap();
    Fleet f(m,ASTAR,FIFO);
    if (!f.setup({{31,1,2,1},{32,2,1,1}},2,100)) return false;
    f.bots[1].pos=m.places[1].gate;
    // 强制迎面，模拟窄路被两台车相向占用。
    for (int i=0;i<2;++i) {
        f.jobs[i].owner=i;
        f.jobs[i].state=TRANSIT;
        f.jobs[i].picked=f.jobs[i].assigned=0;
        f.bots[i].job=i;
    }
    f.bots[0].pos={28,32};
    f.bots[1].pos={29,32};
    if (!safeStep(f) || f.conflicts==0) return false;
    while (!f.finished() && f.clock<200)
        if (!safeStep(f)) return false;
    if (f.completed()!=2) return false;

    // 在一条没有分支的单行通道内无法相互穿越。
    if (!f.setup({{1,1,2,1},{2,2,1,1}},2,100)) return false;
    f.bots[1].pos=m.places[1].gate;
    Result only=search(m,ASTAR);
    f.map.cells.assign(m.height,string(m.width,'#'));
    for (Point p : only.path)
        f.map.cells[p.y][p.x]='.';
    while (!f.finished() && f.clock<200)
        if (!safeStep(f)) return false;
    return f.finished() && summarize(f).failed==2;
}

static bool checkRoadChange() {
    Map m=campusMap();
    Fleet f(m,ASTAR,FIFO);
    if (!f.setup({{101,1,2,1}},1,100)) return false;
    for (int i=0;i<9;++i)
        if (!safeStep(f)) return false;
    Point here=f.bots.front().pos;
    if (f.road(here,true) || !f.blockAhead()) return false;
    if (!(here==f.bots[0].pos) || f.map.cells==m.cells) return false;
    if (!f.road(m.goal,true)) return false;
    if (!safeStep(f) || !f.bots[0].route.empty()) return false;
    if (!f.road(m.goal,false)) return false;
    f.run();
    return f.completed()==1 && f.bots[0].moved>26;
}

static bool checkSnapshot() {
    Map m=campusMap();
    Fleet before(m,ASTAR,NEAREST);
    if (!before.setup(experimentTasks(),4,68)) return false;
    for (int i=0;i<31;++i) before.step();
    if (!before.blockAhead()) return false;
    stringstream buffer;
    before.write(buffer);
    Fleet after(Map(1,1),BFS,FIFO);
    if (!after.load(buffer)) return false;
    if (before.clock!=after.clock || before.map.cells!=after.map.cells ||
        before.method!=after.method || before.policy!=after.policy) return false;
    ostringstream copy;
    after.write(copy);
    if (buffer.str()!=copy.str()) return false;
    string bad=copy.str();
    for (const string& s : {bad.substr(0,bad.size()/2),bad+"junk",string("FLEET1 9 0")}) {
        istringstream invalid(s);
        if (after.load(invalid)) return false;
        ostringstream check;
        after.write(check);
        if (check.str()!=copy.str()) return false;
    }
    before.run();
    after.run();
    ostringstream left,right;
    before.write(left);
    after.write(right);
    return left.str()==right.str();
}

static bool fullRun(int campus,Policy rule,int count,const vector<Task>& tasks) {
    Map m(1,1);
    if (!loadCampus(m,campus)) return false;
    Fleet f(m,ASTAR,rule);
    if (!f.setup(tasks,count,100)) return false;
    while (!f.finished() && f.clock<2000) {
        if (!safeStep(f)) {
            cout << "位置或任务状态不合法，第 " << f.clock << " 轮\n";
            return false;
        }
    }
    if (f.completed()!=int(tasks.size())) {
        cout << campusNames[campus] << ' ' << policies[rule] << " 车辆 " << count
             << " 完成 " << f.completed() << " / " << tasks.size() << '\n';
        return false;
    }
    int done=0;
    for (const Robot& r : f.bots) done+=r.delivered;
    return done==f.completed();
}

static bool fleetMatrix() {
    int samples=0;
    vector<Task> experiment=experimentTasks();
    for (int id=1;id<=3;++id) {
        string path=id==1 ? "data/tasks.txt" : "data/tasks"+to_string(id)+".txt";
        ifstream in(path);
        vector<Task> tasks;
        if (!readTasks(in,tasks,id)) return false;
        for (Policy rule : {FIFO,NEAREST,SCORE}) {
            for (int n=1;n<=5;++n) {
                if (!fullRun(id,rule,n,tasks)) return false;
                if (!fullRun(id,rule,n,experiment)) return false;
                samples+=2;
            }
        }
    }
    cout << "  " << samples << " 组逐轮检查，无重叠、对穿或重复派单\n";
    return true;
}

static bool checkStart() {
    Map m=campusMap();
    Fleet f(m,ASTAR,SCORE);
    if (!f.setup({{51,4,2,1}},2,100)) return false;
    if (f.setStart(0,4,75) || f.setStart(3,4,75)) return false;
    if (f.setStart(1,0,75) || f.setStart(1,17,75)) return false;
    if (f.setStart(1,4,0) || f.setStart(1,4,101)) return false;
    if (f.setStart(1,8,75)) return false; // 2 号车已占用入口 8
    if (!f.road(m.places[3].gate,true)) return false;
    if (f.setStart(1,4,75)) return false;
    if (!f.road(m.places[3].gate,false)) return false;
    if (!f.setStart(1,4,75)) return false;
    if (f.bots[0].power!=150 || !(f.bots[0].pos==m.places[3].gate)) return false;
    f.step();
    if (f.setStart(1,5,100)) return false;
    f.run();
    return f.completed()==1;
}

static bool checkPreview() {
    Map m=campusMap();
    vector<Task> tasks={{51,1,2,1,1,0},{52,8,3,3,3,0},{53,3,1,1,2,9}};
    for (Policy rule : {FIFO,NEAREST,SCORE}) {
        Fleet sim(m,ASTAR,rule);
        if (!sim.setup(tasks,2,100)) return false;
        ostringstream before,report,after;
        sim.write(before);
        sim.preview(report);
        sim.write(after);
        if (before.str()!=after.str()) return false;
        sim.step();
        for (int i=0;i<2;++i) {
            if (sim.bots[i].job<0) return false;
            int id=sim.jobs[sim.bots[i].job].task.id;
            string match="R"+to_string(i+1)+" → 订单 "+to_string(id);
            if (report.str().find(match)==string::npos) return false;
        }
        ostringstream busy;
        sim.preview(busy);
        if (busy.str().find("都在执行")==string::npos) return false;
    }
    Fleet low(m,ASTAR,NEAREST);
    if (!low.setup(tasks,1,1)) return false;
    ostringstream reason;
    low.preview(reason);
    return reason.str().find("电量不足")!=string::npos &&
           reason.str().find("本轮没有")!=string::npos;
}

// 用正常的写入函数构造内容完整但逻辑矛盾的快照，检查读取的原子性。
static bool rejects(const Fleet& original,const Fleet& damaged) {
    stringstream bad;
    damaged.write(bad);
    Fleet copy=original;
    if (copy.load(bad)) return false;
    ostringstream oldData,newData;
    original.write(oldData);
    copy.write(newData);
    return oldData.str()==newData.str();
}

static bool checkDamagedSnapshots() {
    Fleet f(campusMap(),ASTAR,NEAREST);
    if (!f.setup({{61,1,2,1},{62,8,11,3}},2,100)) return false;
    f.step();
    if (f.jobs[0].state!=TRANSIT || f.bots[0].route.size()<3) return false;
    Fleet bad=f;
    bad.bots[1].pos=bad.bots[0].pos;
    if (!rejects(f,bad)) return false;
    bad=f;
    bad.bots[1].power=fullPower+1;
    if (!rejects(f,bad)) return false;
    bad=f;
    bad.jobs[0].owner=1;
    if (!rejects(f,bad)) return false;
    bad=f;
    bad.jobs[0].picked=bad.clock+1;
    if (!rejects(f,bad)) return false;
    bad=f;
    bad.jobs[0].stops={2,2};
    if (!rejects(f,bad)) return false;
    bad=f;
    bad.jobs[0].next=1;
    if (!rejects(f,bad)) return false;
    bad=f;
    bad.bots[0].route.erase(bad.bots[0].route.begin()+1);
    if (!rejects(f,bad)) return false;
    bad=f;
    bad.bots[0].route.pop_back();
    if (!rejects(f,bad)) return false;
    bad=f;
    bad.bots[0].delivered=1;
    if (!rejects(f,bad)) return false;
    bad=f;
    bad.jobs[1].task.id=bad.jobs[0].task.id;
    return rejects(f,bad);
}

// 验证不同寻路器下，从补电、取件、送件、取消或已完成状态恢复都能继续。
static bool checkResumeStates() {
    for (Method method : {ASTAR,BFS,DIJKSTRA}) {
        Fleet f(campusMap(),method,SCORE);
        if (!f.setup({{1,8,2,1},{2,1,7,3,1,80}},1,1)) return false;
        if (!f.cancel(2)) return false;
        bool charging=false,picking=false,sending=false;
        while (f.clock<100) {
            stringstream stream;
            f.write(stream);
            Fleet resumed(Map(1,1),ASTAR,FIFO);
            if (!resumed.load(stream)) return false;
            if (resumed.method!=method || resumed.policy!=SCORE) return false;
            if (resumed.jobs[1].state!=CANCELED) return false;
            if (f.finished()) {
                if (resumed.completed()!=1 || !resumed.finished()) return false;
                break;
            }
            if (resumed.bots[0].status=="补电") charging=true;
            if (resumed.jobs[0].state==PICKUP) picking=true;
            if (resumed.jobs[0].state==TRANSIT) sending=true;
            if (!safeStep(f) || !safeStep(resumed)) return false;
            ostringstream a,b;
            f.write(a);
            resumed.write(b);
            if (a.str()!=b.str()) return false;
        }
        if (!f.finished() || !charging || !picking || !sending) return false;
    }
    return true;
}

// 达到车队容量时仍可接单。超限后的初始化失败要保留原有订单。
static bool checkCapacity() {
    Fleet f(campusMap(),BFS,FIFO);
    vector<Task> tasks;
    for (int i=0;i<maxOrders;++i) {
        int from=i/placeCount+1;
        int to=i%placeCount+1;
        tasks.push_back({i+1,from,to,1});
    }
    if (!f.setup(tasks,5,100)) return false;
    tasks.push_back({101,9,10,1});
    if (f.setup(tasks,5,100) || f.jobs.size()!=maxOrders) return false;
    // 取消其余任务，第一单取送在同一入口，应由原地的 R1 立即送达。
    for (int id=2;id<=maxOrders;++id)
        if (!f.cancel(id)) return false;
    f.step();
    Metrics stats=summarize(f);
    return f.finished() && stats.done==1 && stats.totalMoves==0 &&
           stats.cancelled==maxOrders-1 && stats.lastArrival==0;
}

bool testFleet() {
    bool ok=true;
    string title[]={"派单与取消","补电和延迟订单","迎面冲突和窄道",
                    "封路与恢复","快照续跑","初始车位和电量","预览和实际派单一致",
                    "车队容量与原地送达","异常快照保护","不同算法和订单状态的逐轮恢复","三学部调度矩阵"};
    bool pass[]={checkDispatch(),checkBattery(),checkCollision(),
                 checkRoadChange(),checkSnapshot(),checkStart(),checkPreview(),
                 checkCapacity(),checkDamagedSnapshots(),checkResumeStates(),fleetMatrix()};
    for (int i=0;i<int(size(pass));++i) {
        cout << (pass[i] ? "[通过] " : "[失败] ") << title[i] << '\n';
        ok=ok && pass[i];
    }
    return ok;
}
