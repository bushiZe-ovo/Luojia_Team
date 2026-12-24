// AI 参考实现：将相邻坐标合并为行走说明，再试算一次封路的影响。
#include "app.h"
#include "route.h"
#include "tasks.h"
#include <iostream>
using namespace std;

// 只处理寻路算法给出的合法路径，y 轴向下。
static string direction(Point a, Point b) {
    if (b.x>a.x) return "右";
    if (b.x<a.x) return "左";
    if (b.y>a.y) return "下";
    return "上";
}

vector<Segment> splitRoute(const vector<Point>& path) {
    vector<Segment> parts;
    for (int i=1; i<int(path.size()); ++i) {
        string dir = direction(path[i-1],path[i]);
        if (parts.empty() || parts.back().direction!=dir) {
            parts.push_back({dir,1,path[i]});
        } else {
            ++parts.back().length;
            parts.back().end = path[i];
        }
    }
    return parts;
}

static void describe(const Map& m, const Result& r) {
    cout << position(m,m.start) << " → " << position(m,m.goal) << '\n';
    if (r.path.empty()) {
        cout << "终点不可达。\n";
        return;
    }
    if (r.steps()==0) {
        cout << "已在终点，0 步，0 次转向。\n";
        return;
    }
    vector<Segment> parts = splitRoute(r.path);
    cout << "最短 " << r.steps() << " 步，当前路线转向 " << parts.size()-1 << " 次。\n";
    int walked = 0;
    for (const Segment& s : parts) {
        cout << "第 " << walked+1;
        walked += s.length;
        if (s.length>1)
            cout << "~" << walked;
        cout << " 步  向" << s.direction << "走 " << s.length
             << " 步，到 (" << s.end.x << "," << s.end.y << ")\n";
    }
}

// 每次只试封一个中间格，下一次试算前恢复，原地图不变。
vector<int> scanRoute(const Map& m,const Result& route,Method method) {
    vector<int> lengths;
    if (!validPath(m,route)) return lengths;
    Map trial=m;
    for (int i=1;i<route.steps();++i) {
        Point p=route.path[i];
        trial.change(p,true);
        lengths.push_back(search(trial,method).steps());
        trial.change(p,false);
    }
    return lengths;
}

static void showScan(const Map& m,const Result& before,Method method) {
    vector<int> lengths=scanRoute(m,before,method);
    int equal=0,detour=0,cut=0;
    int longest=-1;
    cout << "\n逐格试封当前路线。每次只封一格，原地图保持不变。\n";
    // 把结果相同的连续步骤合并为一行，便于现场查看。
    for (int i=0;i<int(lengths.size());) {
        int end=i;
        while (end+1<int(lengths.size()) && lengths[end+1]==lengths[i]) ++end;
        int count=end-i+1;
        Point p=before.path[i+1];
        cout << "第 " << i+1;
        if (end!=i) cout << "~" << end+1;
        cout << " 步  从 (" << p.x << ',' << p.y << ") 起  ";
        if (lengths[i]<0) {
            cut+=count;
            cout << "不可达";
        } else if (lengths[i]==before.steps()) {
            equal+=count;
            cout << "仍为 " << lengths[i] << " 步";
        } else {
            detour+=count;
            cout << "绕行至 " << lengths[i] << " 步，多走 "
                 << lengths[i]-before.steps() << " 步";
            if (longest==-1 || lengths[i]>lengths[longest]) longest=i;
        }
        cout << '\n';
        i=end+1;
    }
    cout << "等长 " << equal << " 格  绕行 " << detour << " 格  断路 " << cut << " 格\n";
    if (longest>=0)
        cout << "可尝试封闭第 " << longest+1 << " 步，查看增加 "
             << lengths[longest]-before.steps() << " 步的路线。\n";
}

void routeMenu(Map& m, Method method) {
    Result before = search(m,method);
    cout << "\n" << names[method] << " 路线说明（上北下南，左西右东）\n";
    describe(m,before);
    if (before.steps()<2) {
        cout << "没有可试封的中间格。\n";
        return;
    }

    vector<Task> tasks;
    if (m.campus)
        loadBook(tasks,m.campus);
    // 路径下标 0 为起点，最后一个下标为终点。
    cout << "保持起终点不变，试算出发前封闭某一步的影响。\n";
    while (true) {
        int n = number("试封第几步（-1 扫描整条路线，0 返回）：",-1,before.steps()-1);
        if (n==-1) {
            showScan(m,before,method);
            continue;
        }
        if (!n) return;
        Map test = m;
        Point p = before.path[n];
        test.change(p,true);
        cout << "试封 (" << p.x << "," << p.y << ") 后\n";
        Result after = search(test,method);
        describe(test,after);
        if (after.path.empty()) {
            cout << "封闭该格会切断本次任务的所有通路。\n";
        } else {
            int extra = after.steps()-before.steps();
            if (extra==0)
                cout << "存在另一条等长最短路，不增加步数。\n";
            else
                cout << "比原路线多走 " << extra << " 步。\n";
        }
        if (!tasks.empty())
            compareRoads(m,test,tasks,method,cout);
        cout << "1 应用封路  2 换一格试算  0 取消并返回\n";
        int choice = number("请选择：",0,2);
        if (choice==0) return;
        if (choice==1) {
            m.change(p,true);
            cout << "已封路。按 1 查看结果，按 3 可恢复该格。\n";
            return;
        }
    }
}
