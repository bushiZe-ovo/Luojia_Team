// AI 参考实现。快照单独保存正在执行的任务，恢复时不依赖可编辑任务簿。
#include "robot.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <cstdlib>
using namespace std;

void Fleet::write(ostream& out) const {
    out << "FLEET1 " << method << ' ' << policy << ' ' << clock
        << ' ' << quiet << ' ' << conflicts << '\n';
    map.write(out);
    out << bots.size() << ' ' << jobs.size() << '\n';
    for (const Job& j : jobs) {
        const Task& t=j.task;
        out << t.id << ' ' << t.from << ' ' << t.to << ' ' << t.goods
            << ' ' << t.priority << ' ' << t.release << '\n';
        out << j.state << ' ' << j.owner << ' ' << j.assigned << ' ' << j.picked
            << ' ' << j.ended << ' ' << quoted(j.reason) << '\n';
        out << j.next << ' ' << j.stops.size();
        for (int id : j.stops) out << ' ' << id;
        out << '\n';
    }
    for (const Robot& r : bots) {
        out << r.pos.x << ' ' << r.pos.y << ' ' << r.power << ' ' << r.job << ' '
            << r.moved << ' ' << r.busy << ' ' << r.waits << ' ' << r.charges
            << ' ' << r.delivered << ' ' << quoted(r.status) << '\n';
        out << r.route.size();
        for (Point p : r.route) out << ' ' << p.x << ' ' << p.y;
        out << '\n';
    }
}

bool Fleet::save(const string& path) const {
    string tmp=path+".tmp";
    ofstream out(tmp);
    write(out);
    out.close();
    if (!out) return false;
    error_code ec;
    filesystem::rename(tmp,path,ec);
    return !ec;
}

static bool readJob(istream& in,Job& j,int count,int clock) {
    Task& t=j.task;
    if (!(in >> t.id >> t.from >> t.to >> t.goods >> t.priority >> t.release))
        return false;
    if (!taskError({},t).empty()) return false;
    int state,n;
    if (!(in >> state >> j.owner >> j.assigned >> j.picked >> j.ended
             >> quoted(j.reason) >> j.next >> n))
        return false;
    if (state<PENDING || state>FAILED || n<1 || n>6 || j.next<0 || j.next>n)
        return false;
    j.state=Phase(state);
    if (j.owner < -1 || j.owner>=count) return false;
    if (j.active() && (j.owner<0 || j.next>=n)) return false;
    if (j.state==COMPLETE && (j.next!=n || j.picked<0)) return false;
    if (j.state!=COMPLETE && j.next==n) return false;
    if (j.state==PENDING && (j.owner!=-1 || j.picked!=-1)) return false;
    if (j.state==CANCELED && j.picked!=-1) return false;
    if (j.next>0 && j.picked<0) return false;
    if (j.assigned < -1 || j.picked < -1 || j.ended < -1)
        return false;
    if ((j.assigned>=0)!=(j.owner>=0)) return false;
    if (j.owner>=0 && (j.assigned<t.release || j.assigned>clock))
        return false;
    if (j.picked>=0 && (j.owner<0 || j.picked<j.assigned || j.picked>clock))
        return false;
    if ((j.state==TRANSIT && j.picked<0) || (j.state==PICKUP && j.picked>=0))
        return false;
    if (j.terminal()!=(j.ended>=0) || j.ended>clock)
        return false;
    if (j.terminal() && (j.ended<j.picked || j.ended<j.assigned)) return false;
    for (int i=0;i<n;++i) {
        int id;
        if (!(in >> id) || id<1 || id>placeCount) return false;
        for (int old : j.stops)
            if (old==id) return false;
        if (n>1 && id==t.from) return false;
        j.stops.push_back(id);
    }
    return j.stops.back()==t.to;
}

static bool readRobot(istream& in,Fleet& f,int index) {
    Robot r;
    int length;
    if (!(in >> r.pos.x >> r.pos.y >> r.power >> r.job >> r.moved >> r.busy
             >> r.waits >> r.charges >> r.delivered >> quoted(r.status) >> length))
        return false;
    if (!f.map.open(r.pos) || r.power<0 || r.power>fullPower)
        return false;
    if (r.job < -1 || r.job>=int(f.jobs.size()) || length<0 ||
        length>f.map.width*f.map.height)
        return false;
    for (int n : {r.moved,r.busy,r.waits,r.charges})
        if (n<0 || n>f.clock) return false;
    for (const Robot& other : f.bots)
        if (other.pos==r.pos) return false;
    int done=0;
    for (const Job& j : f.jobs)
        if (j.state==COMPLETE && j.owner==index) ++done;
    if (r.delivered!=done) return false;
    if (r.job==-1 && length!=0) return false;
    if (r.job!=-1) {
        const Job& j=f.jobs[r.job];
        if (!j.active() || j.owner!=index) return false;
        for (int i=0;i<length;++i) {
            Point p;
            if (!(in >> p.x >> p.y) || !f.map.open(p)) return false;
            if (i==0 && !(p==r.pos)) return false;
            if (i>0) {
                Point q=r.route.back();
                if (abs(p.x-q.x)+abs(p.y-q.y)!=1) return false;
            }
            r.route.push_back(p);
        }
        if (length && !(r.route.back()==j.target(f.map))) return false;
    }
    f.bots.push_back(r);
    return true;
}

bool Fleet::load(istream& in) {
    Fleet temp(map,ASTAR,FIFO);
    string header;
    int algorithm,rule,n,k;
    if (!(in >> header >> algorithm >> rule >> temp.clock >> temp.quiet >> temp.conflicts))
        return false;
    if (header!="FLEET1" || algorithm<0 || algorithm>2 || rule<0 || rule>2)
        return false;
    if (temp.clock<0 || temp.clock>maxTicks || temp.quiet<0 || temp.quiet>=40 ||
        temp.conflicts<0 || temp.conflicts>temp.clock*5)
        return false;
    temp.method=Method(algorithm);
    temp.policy=Policy(rule);
    if (!temp.map.read(in) || !temp.map.campus) return false;
    if (!(in >> n >> k) || n<1 || n>5 || k<1 || k>maxOrders)
        return false;
    for (int i=0;i<k;++i) {
        Job j;
        if (!readJob(in,j,n,temp.clock)) return false;
        for (const Job& old : temp.jobs)
            if (j.task.id==old.task.id) return false;
        temp.jobs.push_back(j);
    }
    for (int i=0;i<n;++i)
        if (!readRobot(in,temp,i)) return false;
    for (int i=0;i<k;++i) {
        const Job& j=temp.jobs[i];
        if (j.active() && temp.bots[j.owner].job!=i)
            return false;
    }
    if (temp.clock==maxTicks && !temp.finished()) return false;
    string extra;
    if ((in >> extra) || in.bad()) return false;
    temp.message="已恢复第 "+to_string(temp.clock)+" 轮";
    *this=temp;
    return true;
}
