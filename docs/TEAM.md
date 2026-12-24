# 三人手写任务与验收

[返回首页](../README.md) · [填写贡献记录](CONTRIBUTIONS.md) · [开发流程](../CONTRIBUTING.md) · [演示脚本](DEMO.md)

三人 C++ 基础相近，各自负责一个能独立推导、测试和展示的算法问题。下面列出当前 AI 参考版本的模块归属和验收任务。完成情况以个人实际提交为准。组内可以讨论接口，个人编码量要按课程要求单独核对。

| 成员 | 负责问题 | 复核人 | 建议分支 |
|---|---|---|---|
| 戴孟哲 | 道路如何表示，怎样找到最短路？ | 熊瑾圣 | `feature/map-data` |
| 熊瑾圣 | 哪台车接单，如何避免相撞？ | 徐维鑫 | `feature/robot-step` |
| 徐维鑫 | 哪些订单先送，如何衡量配送效果？ | 戴孟哲 | `feature/order-state` |

**先做 A1、B1、C1。** 三人分别在自己的分支实现，联调时暂用其他模块的参考版本。下表列出需要自己设计和编写的函数。可以保留头文件接口，先写边界样例，再独立实现函数体。复用或改写了 AI 代码时，在[贡献表](CONTRIBUTIONS.md)标清范围。

## 工作量怎么安排

原分工文档写明每人独立编码 1500+ 行。以下先按 1500 行估算，只用各人负责的 `src/*.cpp` 作规模参照，排除空行和整行注释。测试另列，头文件、公共入口、绘图和数据没有算入。这里的数字全部来自参考版，**三人目前均无已核验的个人行数**。

| 成员 | 参考实现行数 | 另列的测试行数 | 若独立实现与参考等长，还差 | 建议扩展估算 | 合计规划范围（不含测试） |
|---|---:|---:|---:|---:|---:|
| 戴孟哲 | 522 | 136 | 978 | 1050–1350 | 1572–1872 |
| 熊瑾圣 | 733 | 345 | 767 | 800–1100 | 1533–1833 |
| 徐维鑫 | 691 | 148 | 809 | 850–1150 | 1541–1841 |

每人的前三项对应已有功能，后三项是**可选的新功能设计**，尚未写入程序。先核对课程允许的范围，再按实际差额选做。区间用于安排时间，不能保证达标。功能完成后按实际有效代码复核，避免为凑行数拆行或重复实现。

## A · 戴孟哲负责道路与算法

| 编号与源码 | 建议本人实现的函数 | 验收方法 |
|---|---|---|
| A1 地图 196 行 · [map.cpp](../src/map.cpp) 和 [campus.cpp](../src/campus.cpp) | `Map::inside`、`open`、`change`、`read`、`write`、`load`、`save`，以及 `connected`、`readCampus`、`loadCampus` | 读写后逐格一致。重复封路或更改起终点应失败。读入坏地图后原图不变。 |
| A2 寻路 105 行 · [algorithm.cpp](../src/algorithm.cpp) | `manhattan`、`restore`、`breadthFirst`、`search`、`validPath`，自行处理优先队列排序和前驱回溯 | 菜单 4 的默认路线三种算法均为 26 步。五张课程图依次为 9、14、22、不可达、0 步。 |
| A3 路线 221 行 · [route.cpp](../src/route.cpp) 和 [grid_experiment.cpp](../src/grid_experiment.cpp) | `direction`、`splitRoute`、`scanRoute`、`routeMenu`、`sample`、`measure`、`compareSample`、`gridExperiment` | 菜单 14 输入 -1，逐格试封后原地图保持不变。固定种子实验中 320 张图的三种算法应给出相同步数或一致判定不可达。 |

**本人补测**　[测试文件](../tests/test_map.cpp) 中的 `validCampusPairs`、`mapRoundTrip` 和 `checkScan` 可用来对照。另写一例只有一条通道的地图，逐个封闭中间格，验证每次均断路且恢复后可达。

**接口**　`search(map,method)` 返回实际路径和有效出队节点。空路径表示不可达，起终点相同时路径有一个坐标。调用前需保证两个端点都可通行。`pathBetween` 为指定两个入口的调用者完成检查和地图复制。

| 选做项 | 建议新函数与预计行数 | 可以现场验证的结果 |
|---|---|---|
| A4 道路编辑历史 | `applyRoadEdits`、`undoEdit`、`redoEdit`，350–450 行 | 一批修改含非法格时全部撤回。撤销两次再重做一次，逐格与对应历史版本比较。 |
| A5 校园连通性检查 | `labelRegions`、`findCutRoads`、`reportIsolatedGates`，350–450 行 | 两个区域仅有一处连接时能定位关键路口。增加第二条通道后，该点不再是唯一连接。 |
| A6 带通行代价的寻路 | `readRoadCosts`、`weightedSearch`、`explainCost`，350–450 行 | 直走两步代价为 9+1，绕行四步各为 1，应选总代价 4 的路线。代价全为 1 时与原最短路步数相同。 |

## B · 熊瑾圣负责车队与调度

| 编号与源码 | 建议本人实现的函数 | 验收方法 |
|---|---|---|
| B1 车辆 269 行 · [robot.cpp](../src/robot.cpp) 和 [console.cpp](../src/console.cpp) | `Job::active`、`terminal`、`target`，`Fleet::setup`、`setStart`、`cancel`、`arrive`、`fail`、`road`，以及 `controlFleet`、`fleetMenu` | 重复车位应被拒绝。取消未取件订单后释放车辆，已取件订单不能取消。 |
| B2 派单 142 行 · [scheduler.cpp](../src/scheduler.cpp) | `tripCost`、`rating`、`better`、`Fleet::preview`、`Fleet::dispatch` | 在 `checkDispatch` 的三单样例中，先到先服务、就近、综合评分依次选中 1、2、3 号订单。预览前后车队状态一致。 |
| B3 避让与续跑 322 行 · [simulation.cpp](../src/simulation.cpp) 和 [storage.cpp](../src/storage.cpp) | `charge`、`occupied`、`detour`、`Fleet::refresh`、`moveAll`、`step`、`run`、`write`、`save`、`load`、`readJob`、`readRobot` | 每轮检查无重叠、无对穿、移动至多一格。中途保存后续跑与连续运行结果一致，损坏的快照不覆盖当前状态。 |

**本人补测**　参照[测试文件](../tests/test_robot.cpp) 的 `checkBattery`、`checkCollision` 和 `checkResumeStates`，另写“低电量等待时存档再恢复”的测试，核对补电次数、派单时刻和最终步数。

**接口**　`Fleet::step()` 按派单、规划、预留格子、统一移动、到达处理的顺序工作。`Job.owner` 是车下标，`Robot.job` 是订单下标，两者均从 0 开始，-1 表示未绑定。终端显示的 R1 对应下标 0。

| 选做项 | 建议新函数与预计行数 | 可以现场验证的结果 |
|---|---|---|
| B4 充电站排队 | `selectStation`、`queueForCharge`、`releasePort`，300–400 行 | 两车同时到达单充电口时只服务一台，第一台离开后第二台接替。不可达时给出原因。 |
| B5 长时间等待处理 | `buildWaitGraph`、`findWaitCycle`、`chooseYieldRobot`，250–350 行 | 构造三车循环等待，在有空位时指定一车让行。直线排队不能误判为环。 |
| B6 车队事件回放 | `recordTick`、`replayTicks`、`compareFleetState`，250–350 行 | 保存封路、取消和补电事件，从同一初始状态回放，逐轮核对车位、电量和订单归属。缺失一轮时报告断点。 |

## C · 徐维鑫负责订单、配送与统计

| 编号与源码 | 建议本人实现的函数 | 验收方法 |
|---|---|---|
| C1 任务簿 279 行 · [tasks.cpp](../src/tasks.cpp) | `taskIndex`、`taskError`、`readTasks`、`writeTasks`、`loadBook`、`saveTasks`、`useTask`、`batchPlan`、`compareRoads`、`taskMenu` | 菜单 13 拒绝重复编号，编辑原单时不误判自身。兼容旧格式，跨学部或截断文件不覆盖已有任务。 |
| C2 多站路线 163 行 · [delivery.cpp](../src/delivery.cpp) | `pathBetween`、`distanceTable`、`makeTour`、`nearestOrder`、`planTour`、`deliveryMenu` | 在信息学部选 17 → 1，最近邻 116 步，24 种顺序中最短 86 步。重复目的地、不可达目的地应被拒绝。 |
| C3 统计实验 249 行 · [statistics.cpp](../src/statistics.cpp) 和 [experiment.cpp](../src/experiment.cpp) | `summarize`、`Fleet::print`、`experimentTasks`、`benchmark`、`experimentRow`、`orderComparison`、`experiments`、`experimentMenu` | 菜单 18 对同一批 20 单运行 3 种策略 × 5 种车数。核对 15 组无重复，取消和失败的订单不计入平均等待。 |

**本人补测**　参照[测试文件](../tests/test_delivery.cpp) 的 `knownRoute`、`invalidRoute`、`checkSummary` 和 `checkReport`，另写“所有订单取消”的测试，确认送达数为 0，平均等待显示为 `--`。

**接口**　任务由编号、取送地点、物品、优先级和创建轮组成。`planTour` 返回两种访问顺序、分段步数和合计。`summarize` 只用已送达订单计算平均等待，取消和失败单独列出。

| 选做项 | 建议新函数与预计行数 | 可以现场验证的结果 |
|---|---|---|
| C4 批量导入与合并 | `parseOrderRows`、`previewMerge`、`commitMerge`，300–400 行 | 混合新增、重复和错误行，预览能定位行号。取消合并后原任务簿逐项不变。 |
| C5 限时多站配送 | `validateWindows`、`scheduleStops`、`chooseTimedTour`，300–400 行 | 构造最短顺序会迟到、较长顺序能准时的三站样例。全部不可行时报告首个冲突站点。 |
| C6 等待分布和延迟分析 | `groupWaits`、`waitPercentile`、`compareDelays`，250–350 行 | 同一组已送达订单等待 0、2、4、10 轮，按最近秩定义中位数为 2、P90 为 10。空组显示缺失，取消单不参与。 |

## 共同联调与 AI 辅助范围

- [main.cpp](../src/main.cpp) 和 [tests.cpp](../tests/tests.cpp) 是共用入口。修改菜单或测试注册时由徐维鑫协调，其他人各自维护模块测试。
- [display.cpp](../src/display.cpp)、[canvas.h](../include/canvas.h) 和 [chart.cpp](../src/chart.cpp) 是 AI 提供的 Windows 绘图和交互辅助。三人均能通过命令行核对自己的算法。展示时 A 核对底图，B 核对移动与状态，C 核对报告与图表。

**交接顺序**　A 先稳定地图与 `search`，C 提供 `pathBetween` 和任务数据，B 再核对派单和逐轮状态，最后由 C 统计实验结果。共享头文件有改动时，先通知调用方。A3 负责试封单条路线，C1 负责比较全部订单的影响，B3 负责车队实际移动。

**如何标注来源**　现有代码、测试、数据、绘图和文档均来自 AI 参考版，本次分工文档也由 AI 整理。个人可用 AI 协助理解接口、分析报错或整理展示材料，具体以课程要求为准。保留的参考逻辑和 AI 生成或改写的代码需分别登记。没有 AI 注释的文件也不能据此认定为手写。

完成一项后运行 `.\build.bat` 和 `.\Luojia_Team.exe --test`。涉及实验的改动再运行 `.\Luojia_Team.exe --experiment`。把实际结果、提交和复核结论填入[贡献登记与行数核验](CONTRIBUTIONS.md)。
