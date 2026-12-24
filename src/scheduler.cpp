// AI 参考实现。派单只比较当前已创建、尚未分配的任务。
#include "robot.h"
#include "delivery.h"
#include <algorithm>
#include <iomanip>
#include <sstream>
using namespace std;

int tripCost(const Map& m,const Job& j,Method method) {
    Point from=m.places[j.task.from-1].gate;
    int total=0;
    for (int id : j.stops) {
        Point to=m.places[id-1].gate;
        int d=pathBetween(m,from,to,method).steps();
        if (d<0) return -1;
        total+=d;
        from=to;
    }
    return total;
}

struct Pairing {
    int robot=-1;
    int job=-1;
    int pickup=0;
    int release=0;
    double score=0;
};

static double rating(int priority,int distance,int power) {
    double p=(priority-1)*50.0;
    double d=100.0/(1.0+distance/20.0);
    double e=100.0*power/fullPower;
    return 0.5*p+0.3*d+0.2*e;
}

static bool better(const Pairing& a,const Pairing& b,Policy rule) {
    if (b.job<0) return true;
    if (rule==NEAREST && a.pickup!=b.pickup)
        return a.pickup<b.pickup;
    if (rule==SCORE && a.score!=b.score)
        return a.score>b.score;
    // 时间相同时按任务簿行序，最后按车号打破平局。
    if (a.release!=b.release) return a.release<b.release;
    if (a.job!=b.job) return a.job<b.job;
    return a.robot<b.robot;
}

// 在副本上执行同一套派单逻辑，既不改变时钟，也不提前锁定订单。
void Fleet::preview(ostream& out) const {
    Fleet copy=*this;
    out << "\n第 " << clock << " 轮派单预览  /  " << policies[policy] << '\n';
    if (finished()) {
        out << "所有订单均已结束。\n";
        return;
    }
    if (policy==FIFO)
        out << "可行配对按创建轮、任务簿行序、车号依次选择。\n";
    else if (policy==NEAREST)
        out << "优先选择离取件点道路距离最短的配对。\n";
    else
        out << "按优先级 50%、距离 30%、电量 20% 打分，先选最高分。\n";
    out << "电量以能量单位计，满电 " << fullPower << "，每移动一格消耗 1。\n";
    ostringstream decisions;
    decisions << fixed << setprecision(2);
    copy.dispatch(&decisions);
    out << decisions.str();
}

void Fleet::dispatch(ostream* log) {
    vector<int> idle;
    for (int i=0;i<int(bots.size());++i)
        if (bots[i].job<0) idle.push_back(i);
    if (idle.empty()) {
        if (log) *log << "所有机器人都在执行订单。\n";
        return;
    }

    vector<Pairing> choices;
    for (int k=0;k<int(jobs.size());++k) {
        Job& j=jobs[k];
        if (j.state!=PENDING) continue;
        if (j.task.release>clock) {
            if (log) *log << "订单 " << j.task.id << " 将在第 " << j.task.release
                          << " 轮创建。\n";
            continue;
        }
        if (log) *log << "订单 " << j.task.id << "  优先级 " << j.task.priority
                      << "  创建轮 " << j.task.release << '\n';
        int delivery=tripCost(map,j,method);
        if (delivery<0) {
            if (log) *log << "  取送地点不通，订单将失败。\n";
            fail(k,"取送地点不通");
            continue;
        }
        Point gate=map.places[j.task.from-1].gate;
        bool reachable=false;
        for (int i : idle) {
            const Robot& r=bots[i];
            int pickup=pathBetween(map,r.pos,gate,method).steps();
            if (log) *log << "  R" << i+1;
            if (pickup<0) {
                if (log) *log << " 无法到达取件点\n";
                continue;
            }
            reachable=true;
            // 单次配送需有完整电量预算。长途联送可在中途补电。
            int needed=pickup+delivery;
            if (j.stops.size()>1) needed=min(needed,fullPower);
            if (log) *log << "  取件 " << pickup << " 步  配送 " << delivery
                          << " 步  电量 " << r.power << "  需要 " << needed;
            if (r.power<needed) {
                if (log) *log << "  电量不足\n";
                continue;
            }
            double score=rating(j.task.priority,pickup,r.power);
            if (log) {
                if (policy==SCORE) *log << "  得分 " << score;
                *log << "  可接单\n";
            }
            choices.push_back({i,k,pickup,j.task.release,score});
        }
        if (!reachable && idle.size()==bots.size())
            fail(k,"无车可达取件点");
    }

    // 每选一次就把该车和该订单排除，直到再没有可行配对。
    if (log && choices.empty()) *log << "本轮没有可派出的订单。\n";
    vector<bool> used(bots.size());
    for (int round=0;round<int(idle.size());++round) {
        Pairing best;
        for (const Pairing& c : choices) {
            if (used[c.robot] || jobs[c.job].state!=PENDING) continue;
            if (better(c,best,policy)) best=c;
        }
        if (best.job<0) break;
        Robot& r=bots[best.robot];
        Job& j=jobs[best.job];
        if (log) {
            *log << "第 " << round+1 << " 个配对  R" << best.robot+1
                 << " → 订单 " << j.task.id;
            if (policy==FIFO) *log << "  创建轮 " << best.release;
            if (policy==NEAREST) *log << "  距取件点 " << best.pickup << " 步";
            if (policy==SCORE) *log << "  得分 " << best.score;
            *log << '\n';
        }
        used[best.robot]=true;
        r.job=best.job;
        j.owner=best.robot;
        j.state=PICKUP;
        j.assigned=clock;
        message="R"+to_string(best.robot+1)+" 接单 "+to_string(j.task.id);
        arrive(best.robot);
    }
}
