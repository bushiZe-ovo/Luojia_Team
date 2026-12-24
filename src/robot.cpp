// AI 参考实现。模拟时间采用离散轮次，所有机器人共用一只时钟。
#include "robot.h"
#include "delivery.h"
#include <algorithm>
using namespace std;

bool Job::active() const {
    return state==PICKUP || state==TRANSIT;
}

bool Job::terminal() const {
    return state==COMPLETE || state==CANCELED || state==FAILED;
}

Point Job::target(const Map& m) const {
    int id=state==PICKUP ? task.from : stops[next];
    return m.places[id-1].gate;
}

Fleet::Fleet(const Map& campus,Method searchMethod,Policy rule)
    : map(campus),method(searchMethod),policy(rule) {}

bool Fleet::setup(const vector<Task>& tasks,int count,int battery) {
    if (!map.campus || map.places.size()!=placeCount || count<1 || count>5 || battery<1 || battery>100 ||
        tasks.empty() || tasks.size()>maxOrders)
        return false;
    vector<Job> orders;
    for (Task t : tasks) {
        if (!taskError({},t).empty()) return false;
        for (const Job& old : orders)
            if (old.task.id==t.id) return false;
        Job j;
        j.task=t;
        j.stops={t.to};
        orders.push_back(j);
    }

    // 各策略使用完全相同的出发位置，入口关闭时顺延。
    vector<Robot> robots;
    for (int id : {1,8,3,12,14,4,5,6,7,9,10,11,13,15,16,2}) {
        Point p=map.places[id-1].gate;
        if (!map.open(p)) continue;
        Robot robot;
        robot.pos=p;
        robot.power=battery*fullPower/100;
        robots.push_back(robot);
        if (int(robots.size())==count) break;
    }
    if (int(robots.size())!=count) return false;
    jobs=orders;
    bots=robots;
    clock=quiet=conflicts=0;
    message="准备出发";
    return true;
}

// 手动设置出发点只允许在首次派单前进行，地点和车号都从 1 开始。
bool Fleet::setStart(int number,int place,int battery) {
    if (clock!=0 || number<1 || number>int(bots.size())) return false;
    if (place<1 || place>int(map.places.size()) || battery<1 || battery>100)
        return false;
    for (const Job& j : jobs)
        if (j.active()) return false;
    Point gate=map.places[place-1].gate;
    if (!map.open(gate)) return false;
    int index=number-1;
    for (int i=0;i<int(bots.size());++i)
        if (i!=index && bots[i].pos==gate) return false;
    bots[index].pos=gate;
    bots[index].power=battery*fullPower/100;
    return true;
}

bool Fleet::finished() const {
    for (const Job& job : jobs)
        if (!job.terminal()) return false;
    return true;
}

int Fleet::completed() const {
    int total=0;
    for (const Job& j : jobs)
        if (j.state==COMPLETE) ++total;
    return total;
}

void Fleet::fail(int index,const string& reason) {
    Job& j=jobs[index];
    if (j.active()) {
        Robot& r=bots[j.owner];
        r.job=-1;
        r.route.clear();
        r.status="空闲";
    }
    j.state=FAILED;
    j.reason=reason;
    j.ended=clock;
    message="订单 "+to_string(j.task.id)+" · "+reason;
}

bool Fleet::cancel(int id) {
    for (Job& j : jobs) {
        if (j.task.id!=id) continue;
        if (j.state!=PENDING && j.state!=PICKUP)
            return false;
        if (j.state==PICKUP) {
            Robot& r=bots[j.owner];
            r.job=-1;
            r.route.clear();
            r.status="空闲";
        }
        j.state=CANCELED;
        j.ended=clock;
        message="已取消订单 "+to_string(id);
        return true;
    }
    return false;
}

void Fleet::arrive(int index) {
    Robot& r=bots[index];
    if (r.job<0) return;
    Job& j=jobs[r.job];
    if (j.state==PICKUP && r.pos==j.target(map)) {
        j.state=TRANSIT;
        j.picked=clock;
        message="R"+to_string(index+1)+" 已取件";
    }
    if (j.state!=TRANSIT || !(r.pos==j.target(map)))
        return;
    ++j.next;
    if (j.next<int(j.stops.size())) {
        message="送达第 "+to_string(j.next)+" 站，继续出发";
        return;
    }
    j.state=COMPLETE;
    j.ended=clock;
    ++r.delivered;
    r.job=-1;
    r.route.clear();
    r.status="空闲";
    message="订单 "+to_string(j.task.id)+" 已送达";
}

bool Fleet::road(Point p,bool close) {
    for (const Robot& r : bots)
        if (r.pos==p) return false;
    if (!map.inside(p)) return false;
    // 车队使用自己的起终点，与单车菜单的起终点相互独立。
    char& cell=map.cells[p.y][p.x];
    if (cell!=(close ? '.' : 'X')) return false;
    cell=close ? 'X' : '.';
    if (!map.open(map.start)) map.start=bots.front().pos;
    if (!map.open(map.goal)) map.goal=bots.front().pos;
    message=close ? "前方施工，已重算" : "恢复道路，已重算";
    quiet=0;
    for (Robot& r : bots) r.route.clear();
    refresh();
    return true;
}

bool Fleet::blockAhead() {
    for (const Robot& r : bots) {
        if (r.job<0) continue;
        for (int i=min(5,int(r.route.size())-2);i>0;--i) {
            Point p=r.route[i];
            bool gate=false;
            for (const Place& place : map.places)
                if (place.gate==p) gate=true;
            if (!gate && road(p,true)) return true;
        }
    }
    message="暂无可封闭的中间格";
    return false;
}
