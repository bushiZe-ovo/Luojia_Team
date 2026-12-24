# 小组协作与发布

[项目首页](README.md) · [成员分工](docs/TEAM.md) · [个人贡献登记](docs/CONTRIBUTIONS.md) · [测试说明](docs/DEMO.md)

## 第一次放到 GitHub

由一位成员负责创建仓库并邀请另外两人。若课程未要求公开，可以先选私有仓库，三位成员都能协作。仓库名建议使用 `Luojia_Team`。初次上传选择空仓库，本地已经包含 README、忽略规则和工作流。

1. 在团队文件夹根目录打开 PowerShell，运行 `git status` 和 `git remote -v`。已带本地提交的版本可直接连接远程。若拿到的是纯源码 ZIP，解压后先执行下面的初始化命令。已有提交时跳过这一步。

```powershell
git init -b main
git add .
git diff --cached --stat
git commit -m "导入课程项目的 AI 参考基线"
```

2. 在新建的 GitHub 仓库页面复制 HTTPS 地址。以下命令仅用于尚未设置 origin 的本地仓库。先看清远程地址和需要发布的文件，再推送。

```powershell
$url = Read-Host "粘贴小组新建的空仓库 HTTPS 地址"
git remote add origin $url
git remote -v
git ls-files
git push -u origin main
```

3. 在 GitHub 仓库里邀请另外两名同学。两位成员各自克隆同一仓库，使用自己的提交身份。不要三人分别上传三份 ZIP。若远端已有提交，先核对其内容，不要强制推送覆盖。
4. 查看首页地图和实验图是否显示，在 Actions 中检查 Windows 编译、测试结果。纯源码包没有 exe，需要先编译。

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
