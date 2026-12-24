# 仓库协作

[项目首页](README.md) · [成员分工](docs/TEAM.md) · [个人贡献登记](docs/CONTRIBUTIONS.md) · [测试说明](docs/DEMO.md)

## 获取项目

受邀成员接受 GitHub 邀请后，使用获授权的账号克隆私有仓库。

```powershell
git clone https://github.com/bushiZe-ovo/Luojia_Team.git
cd Luojia_Team
```

仓库包含源码、测试和示例数据。请按[运行说明](README.md)在 Windows 上编译。

## 每次只处理一个可以验收的改动

先在 Issues 里用“开发任务”模板提出工作。对照分工表填写模块编号和实际准备修改的问题。以戴孟哲的地图分支为例，确保当前没有未保存的改动后开始。

```powershell
git switch main
git pull --ff-only
git switch -c feature/map-data
```

完成改动后在项目根目录编译并运行测试。新测试与原测试共用唯一程序入口。若添加单独的测试函数，记得在 `runTests()` 中调用它。

```powershell
.\build.bat
.\Luojia_Team.exe --test
git status --short
```

只暂存这次实际改动的文件。下列示例假设修改了地图实现和头文件。

```powershell
git add src/map.cpp include/map.h
git diff --cached --check
git diff --cached --stat
git commit -m "补充自定义地图的边界校验"
git push -u origin feature/map-data
```

在 GitHub 提交合并请求，说明做了什么，附上复现步骤、实际结果、工具辅助情况和对应 Issue。由分工表中的交叉检查人复测。涉及 `main.cpp`、`app.h` 和 `tests/tests.cpp` 的入口改动先与徐维鑫商量。

## 提交前检查

- [ ] 在默认地图跑过原有样例，新增功能至少有一个成功和一个失败案例。
- [ ] 检查差异中没有学号、账号凭据、本地绝对路径、私人截图或个人运行记录。
- [ ] 数据样例可在新目录复现，生成的 exe、obj、存档和历史未加入 Git。
- [ ] 按任务编号在 [个人贡献表](docs/CONTRIBUTIONS.md) 登记函数、提交、独立行数、AI 参与范围和复测结果。菜单、示例结果或数据格式改变时同步更新文档。
- [ ] 发布演示包时另附编译好的程序、data 文件夹和操作说明。源码仓库与演示包分开维护。

小组尚未选择开源许可证。仓库暂不附加许可条款。共享前由三人共同决定公开范围和授权方式。
