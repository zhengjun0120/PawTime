# PawTime · 智能宠物喂养与环境监测系统

Qt 课程设计第 6 题。管理端 PawTime 和模拟器 FeederSim 是两个独立的 Windows 桌面程序，使用 127.0.0.1:46406 双向通信。模拟器实现粮仓、周期采样和命令应答。没有实物设备依赖。

## 直接运行

完整解压 Release 文件夹。双击 FeederSim.exe，再双击 PawTime.exe，或直接运行 PawTime.exe 后点左下角的“打开模拟器”。看到 PT-01 在线后选择宠物并投喂。只启动一个模拟器和一个管理端。退出时分别关闭两个窗口。

- 首次创建两只橘猫，名字分别为耄耋和丑橘，三条计划都暂停。记录和统计从空白开始。已归档宠物不再参与投喂，历史仍可查。
- 点击宠物与计划，在表格中选中一行再编辑。新增计划默认设为下一分钟，保存即启用。管理端需要在计划分钟内运行。模拟器启动后余粮为 1360 g，粮仓容量 2000 g。
- 模拟器的“模拟缺粮”把余量改成 5 g。“恢复正常”重置环境和余粮。输入温湿度后点“更新并上报”。选中“丢弃下次应答”后，设备照常执行下一条指令但不回 ack。大约 3–3.5 秒后会标为待核实。
- 数据在 %LOCALAPPDATA%\PawTime\paw.sqlite。数据库和程序分开保存。用 PAWTIME_HOME 环境变量可指定另一目录。通信日志只在界面保留最近 500 行，可另存。环境样本每秒最多存一条，暂未自动清理。
- 如果显示离线，检查模拟器是否监听，是否手工断开连接，端口 46406 是否占用。端口只绑定本机回环地址。若缺少平台插件或 SQLite 驱动，请重新完整解压，不要单独复制 exe。

## 开发与测试

实测 Windows 11 x64，Qt 6.11.2 MinGW 64-bit、GCC 13.1.0、C++17、Qt Creator 20.0.1、CMake 3.30.5、Ninja 1.12.1。工程需要 Widgets、Network、Sql、Charts、Test 和 QSQLITE 插件。均来自 Qt 安装目录，无需额外的数据库服务。图标由 QPainter 绘制。编译器运行库来自 Qt 配套 MinGW。

用 Qt Creator 打开本目录的 CMakeLists.txt，选择 Desktop Qt 6.11.2 MinGW 64-bit 和 Release，构建全部目标。先运行 FeederSim，再运行 PawTime。也可以从本目录在 PowerShell 中执行以下命令。

```powershell
$qt='D:\Qt\6.11.2\mingw_64'
$env:Path="$qt\bin;D:\Qt\Tools\mingw1310_64\bin;D:\Qt\Tools\Ninja;D:\Qt\Tools\CMake_64\bin;$env:Path"
cmake -S . -B build -G Ninja "-DCMAKE_PREFIX_PATH=$qt" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure
New-Item -Type Directory -Force build\Release
Copy-Item build\PawTime.exe,build\FeederSim.exe build\Release
windeployqt --release --compiler-runtime --no-translations --dir build\Release build\Release\PawTime.exe build\Release\FeederSim.exe
```

## 工程索引

- src/wire.* 处理 UTF-8 JSON 行和字段检查，src/feeder.* 与 src/simulator.cpp 实现设备端。
- src/store.* 管理 SQLite。src/controller.* 处理调度、连接、状态与投喂结果。src/window.* 和几个页面文件组成管理端。
- tests/protocol.cpp 与 tests/integration.cpp 使用 Qt Test，测试自动选择临时端口和临时数据库。
- docs/PROTOCOL.md 为消息格式与状态转换说明。evidence 下有实际运行日志和测试输出。若需检查调度，在 Controller::due、Controller::feed 和 Feeder::execute 处加断点，按 seq 跟到 Controller::finish。
- 开发记录由 Codex 在本次辅助开发中按实际变更提交，保留真实作者与时间。未将自动生成的代码、测试或 Git 提交标注为学生手工完成。
