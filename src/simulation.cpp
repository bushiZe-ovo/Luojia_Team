// AI 参考实现。每一轮读取同一份位置快照，先保留目标格，最后统一移动。
#include "robot.h"
#include "delivery.h"
#include <algorithm>
using namespace std;

void Fleet::refresh() {
    for (Robot& r : bots) {
        if (r.job<0) {
            r.route.clear();
            continue;
        }
        Job& job=jobs[r.job];
        Point goal=job.target(map);
        if (r.route.empty() || !(r.route.back()==goal))
            r.route=pathBetween(map,r.pos,goal,method).path;
        r.status=r.route.empty() ? "道路不通" : phases[job.state];
    }
}

static bool occupied(Point p,const vector<Point>& planned) {
    return find(planned.begin(),planned.end(),p)!=planned.end();
}

static void charge(Robot& r) {
    r.power=min(fullPower,r.power+20);
    ++r.charges;
    r.status="补电";
}

// 被占用时重新计算，其他机器人的当前位置及已经保留的格子暂不可用。
static Point detour(const Map& map,Robot& r,const vector<Point>& locked,Method method) {
    Map trial=map;
    for (Point p : locked) {
        if (!(p==r.pos))
            trial.cells[p.y][p.x]='X';
    }
    Result plan=pathBetween(trial,r.pos,r.route.back(),method);
    if (plan.steps()>0) {
        // 继续执行整条绕行路线，避免下一轮又沿原路折返。
        r.route=plan.path;
        return r.route[1];
    }
    return r.pos;
}

void Fleet::moveAll() {
    int n=int(bots.size());
    vector<Point> next,locked;
    for (const Robot& r : bots) {
        next.push_back(r.pos);
        locked.push_back(r.pos);
    }

    // 轮流获得同一空格的优先权。禁止踏入其他车在本轮开始时占用的格子。
    for (int offset=0;offset<n;++offset) {
        int i=(clock+offset)%n;
        Robot& r=bots[i];
        if (r.job<0) continue;
        ++r.busy;
        if (!r.power) {
            charge(r);
            continue;
        }
        if (r.route.size()<2) {
            ++r.waits;
            continue;
        }
        Point wanted=r.route[1];
        if (occupied(wanted,locked)) {
            ++conflicts;
            // 前车正在离开时等一轮即可。迎面相遇只让一方重选道路，
            // 否则两车可能同时改道，在下一条平行道路上再次相向而行。
            bool wait=false;
            for (int k=0;k<n;++k) {
                const Robot& front=bots[k];
                if (!(front.pos==wanted) || front.job<0 || front.route.size()<2)
                    continue;
                bool facing=front.route[1]==r.pos;
                wait=!facing || (i<k && r.route.size()<=front.route.size()) ||
                     (i>k && r.route.size()<front.route.size());
            }
            // 全队连续两轮原地不动时，允许排队车辆也寻找备用路。
            wanted=(wait && quiet<2) ? r.pos : detour(map,r,locked,method);
            if (wanted==r.pos) {
                ++r.waits;
                r.status="等候避让";
                continue;
            }
        }
        next[i]=wanted;
        locked.push_back(wanted);
    }

    // 空闲机器人挡在通道中时，优先让到未被其他路线使用的相邻道路。
    const Point dirs[]={{1,0},{0,-1},{0,1},{-1,0}};
    for (int i=0;i<n;++i) {
        Robot& r=bots[i];
        if (r.job>=0) continue;
        bool blocking=false;
        for (const Robot& other : bots)
            if (other.route.size()>1 && other.route[1]==r.pos)
                blocking=true;
        if (blocking && r.power>0) {
            int best=100;
            for (Point d : dirs) {
                Point p{r.pos.x+d.x,r.pos.y+d.y};
                if (!map.open(p) || occupied(p,locked)) continue;
                int risk=0;
                for (const Robot& other : bots)
                    if (occupied(p,other.route)) ++risk;
                if (risk<best) {
                    best=risk;
                    next[i]=p;
                }
            }
            if (!(next[i]==r.pos)) {
                locked.push_back(next[i]);
                r.status="让行";
                continue;
            }
        }
        if (r.power<fullPower) charge(r);
        else r.status="空闲";
    }

    for (int i=0;i<n;++i) {
        Robot& r=bots[i];
        if (r.pos==next[i]) continue;
        if (!r.route.empty()) r.route.erase(r.route.begin());
        r.pos=next[i];
        ++r.moved;
        --r.power;
    }
}

void Fleet::step() {
    if (finished()) return;
    int before=completed();
    dispatch();
    if (finished()) return;
    refresh();
    vector<int> remaining;
    for (const Robot& r : bots) remaining.push_back(int(r.route.size()));
    moveAll();
    ++clock;
    bool progressed=false;
    vector<string> states;
    for (int i=0;i<int(bots.size());++i) {
        Robot& r=bots[i];
        if (r.job>=0 && int(r.route.size())<remaining[i])
            progressed=true;
        arrive(i);
        states.push_back(r.status);
    }
    refresh();
    for (int i=0;i<int(bots.size());++i) {
        if (states[i]=="等候避让" || states[i]=="补电")
            bots[i].status=states[i];
    }
    bool serving=false;
    for (const Job& j : jobs)
        if (j.active() || (j.state==PENDING && j.task.release<=clock)) serving=true;
    if (!serving || progressed || completed()!=before) quiet=0;
    else ++quiet;

    // 尚未创建的任务不能误判为死锁。
    if (quiet>=40) {
        for (int i=0;i<int(jobs.size());++i) {
            Job& j=jobs[i];
            if (j.active()) {
                fail(i,bots[j.owner].route.empty() ? "封路未恢复" : "避让超时");
            } else if (j.state==PENDING && j.task.release<clock) {
                fail(i,"未找到可行分配");
            }
        }
        quiet=0;
    }
    if (clock>=maxTicks)
        for (int i=0;i<int(jobs.size());++i)
            if (!jobs[i].terminal()) fail(i,"超过轮次上限");
}

void Fleet::run() {
    while (!finished()) step();
}
