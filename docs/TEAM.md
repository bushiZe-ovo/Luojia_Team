# 三人分工与验收

[项目首页](../README.md) · [答辩演示](DEMO.md) · [贡献与工具使用记录](CONTRIBUTIONS.md)

| 成员 | 负责模块 | 交叉复核 | 演示入口 |
|---|---|---|---|
| 戴孟哲 | 地图、寻路、试封 | 熊瑾圣 | 菜单 4 比较算法，菜单 14 试封道路 |
| 熊瑾圣 | 车辆状态、派单、冲突避让及续跑 | 徐维鑫 | 菜单 19 配置车队并预览派单 |
| 徐维鑫 | 任务簿、多站配送、统计实验 | 戴孟哲 | 菜单 17 比较配送顺序，菜单 18 导出实验结果 |

下表行数统计对应模块的 C++ 实现，排除空行和整行注释。测试、头文件、绘图和公共入口另计。模块规模不代表个人独立编码量。

## A · 戴孟哲负责道路与算法

| 编号与源码 | 主要函数 | 验收方法 |
|---|---|---|
| A1 地图 196 行 · [map.cpp](../src/map.cpp) 和 [campus.cpp](../src/campus.cpp) | `Map::inside`、`open`、`change`、`read`、`write`、`load`、`save`，以及 `connected`、`readCampus`、`loadCampus` | 读写后逐格一致。重复封路或更改起终点应失败。读入坏地图后原图不变。 |
| A2 寻路 105 行 · [algorithm.cpp](../src/algorithm.cpp) | `manhattan`、`restore`、`breadthFirst`、`search`、`validPath`，自行处理优先队列排序和前驱回溯 | 菜单 4 的默认路线三种算法均为 26 步。五张课程图依次为 9、14、22、不可达、0 步。 |
| A3 路线 221 行 · [route.cpp](../src/route.cpp) 和 [grid_experiment.cpp](../src/grid_experiment.cpp) | `direction`、`splitRoute`、`scanRoute`、`routeMenu`、`sample`、`measure`、`compareSample`、`gridExperiment` | 菜单 14 输入 -1，逐格试封后原地图保持不变。固定种子实验中 320 张图的三种算法应给出相同步数或一致判定不可达。 |

**可补充的边界测试**　[测试文件](../tests/test_map.cpp) 中的 `validCampusPairs`、`mapRoundTrip` 和 `checkScan` 可用来对照。另写一例只有一条通道的地图，逐个封闭中间格，验证每次均断路且恢复后可达。

**接口**　`search(map,method)` 返回实际路径和有效出队节点。空路径表示不可达，起终点相同时路径有一个坐标。调用前需保证两个端点都可通行。`pathBetween` 为指定两个入口的调用者完成检查和地图复制。

## B · 熊瑾圣负责车队与调度

| 编号与源码 | 主要函数 | 验收方法 |
|---|---|---|
| B1 车辆 269 行 · [robot.cpp](../src/robot.cpp) 和 [console.cpp](../src/console.cpp) | `Job::active`、`terminal`、`target`，`Fleet::setup`、`setStart`、`cancel`、`arrive`、`fail`、`road`，以及 `controlFleet`、`fleetMenu` | 重复车位应被拒绝。取消未取件订单后释放车辆，已取件订单不能取消。 |
| B2 派单 142 行 · [scheduler.cpp](../src/scheduler.cpp) | `tripCost`、`rating`、`better`、`Fleet::preview`、`Fleet::dispatch` | 在 `checkDispatch` 的三单样例中，先到先服务、就近、综合评分依次选中 1、2、3 号订单。预览前后车队状态一致。 |
| B3 避让与续跑 322 行 · [simulation.cpp](../src/simulation.cpp) 和 [storage.cpp](../src/storage.cpp) | `charge`、`occupied`、`detour`、`Fleet::refresh`、`moveAll`、`step`、`run`、`write`、`save`、`load`、`readJob`、`readRobot` | 每轮检查无重叠、无对穿、移动至多一格。中途保存后续跑与连续运行结果一致，损坏的快照不覆盖当前状态。 |

**可补充的边界测试**　参照[测试文件](../tests/test_robot.cpp) 的 `checkBattery`、`checkCollision` 和 `checkResumeStates`，另写“低电量等待时存档再恢复”的测试，核对补电次数、派单时刻和最终步数。

**接口**　`Fleet::step()` 按派单、规划、预留格子、统一移动、到达处理的顺序工作。`Job.owner` 是车下标，`Robot.job` 是订单下标，两者均从 0 开始，-1 表示未绑定。终端显示的 R1 对应下标 0。

## C · 徐维鑫负责订单、配送与统计

| 编号与源码 | 主要函数 | 验收方法 |
|---|---|---|
| C1 任务簿 279 行 · [tasks.cpp](../src/tasks.cpp) | `taskIndex`、`taskError`、`readTasks`、`writeTasks`、`loadBook`、`saveTasks`、`useTask`、`batchPlan`、`compareRoads`、`taskMenu` | 菜单 13 拒绝重复编号，编辑原单时不误判自身。兼容旧格式，跨学部或截断文件不覆盖已有任务。 |
| C2 多站路线 163 行 · [delivery.cpp](../src/delivery.cpp) | `pathBetween`、`distanceTable`、`makeTour`、`nearestOrder`、`planTour`、`deliveryMenu` | 在信息学部选 17 → 1，最近邻 116 步，24 种顺序中最短 86 步。重复目的地、不可达目的地应被拒绝。 |
| C3 统计实验 249 行 · [statistics.cpp](../src/statistics.cpp) 和 [experiment.cpp](../src/experiment.cpp) | `summarize`、`Fleet::print`、`experimentTasks`、`benchmark`、`experimentRow`、`orderComparison`、`experiments`、`experimentMenu` | 菜单 18 对同一批 20 单运行 3 种策略 × 5 种车数。核对 15 组无重复，取消和失败的订单不计入平均等待。 |
| C4 批量导入与合并 · [tasks.cpp](../src/tasks.cpp) | `parseOrderRows`、`previewMerge`、`commitMerge`、`printMergePreview` | 菜单 13 → 9 读入每行 6 个整数的文本：预览逐行标出新增、更新、错误及源文件行号；有错误行时拒绝合并，取消合并后原任务簿不变。 |
| C5 限时多站配送 · [delivery.cpp](../src/delivery.cpp) | `validateWindows`、`scheduleStops`、`chooseTimedTour` | 菜单 17 → 3 输入每个送达点的开放 / 关闭轮次：早到等待、迟到不可行；全排列中选完成轮次最早的顺序，全部不可行时报告最短顺序中首个冲突站点。 |
| C6 等待分布与延迟分析 · [experiment.cpp](../src/experiment.cpp) | `groupWaits`、`waitPercentile`、`compareDelays`、`printDelays` | 菜单 18 与 `--experiment` 的「等待分布对照」：等待 0、2、4、10 轮时中位数 2、P90 10；空组显示 `--`，取消和失败订单不参与。 |

**可补充的边界测试**　参照[测试文件](../tests/test_delivery.cpp) 的 `knownRoute`、`invalidRoute`、`checkSummary` 和 `checkReport`，另写“所有订单取消”的测试，确认送达数为 0，平均等待显示为 `--`。C4–C6 的测试在 [test_tasks.cpp](../tests/test_tasks.cpp) 与 [test_delivery.cpp](../tests/test_delivery.cpp) 的 `checkTimed` 中，均由 `--test` 统一执行。

**接口**　任务由编号、取送地点、物品、优先级和创建轮组成。`planTour` 返回两种访问顺序、分段步数和合计。`summarize` 只用已送达订单计算平均等待，取消和失败单独列出。

## 共同联调

戴孟哲的地图模块提供 `search`。徐维鑫的配送模块用 `pathBetween` 计算各站距离，熊瑾圣的调度模块据此选择车辆。车队每轮更新订单状态，统计模块汇总等待时间、移动步数和送达轮次。

- [主菜单](../src/main.cpp)和[测试入口](../tests/tests.cpp)由三人共同维护，徐维鑫协调接口变更。
- [绘图工具](../include/canvas.h)、[配送动画](../src/display.cpp)和[实验图表](../src/chart.cpp)使用 AI 生成的绘图代码。戴孟哲核对底图，熊瑾圣核对车辆状态，徐维鑫核对实验数据。
- 编译后运行 `.\Luojia_Team.exe --test` 检查算法与数据，运行 `.\Luojia_Team.exe --preview` 核对图形，运行 `.\Luojia_Team.exe --experiment` 复现实验。操作步骤见[演示与测试](DEMO.md)。
