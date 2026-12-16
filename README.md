<p align="center">
  <img src="assets/logo.png" width="88" height="88" alt="Agent Watchdog" />
</p>

<h1 align="center">Agent Watchdog</h1>

<p align="center">
  一个运行在 Windows 11 右下角任务栏里的小工具，用来盯住 Antigravity、Claude Code、独立终端和 Windows Linux 子系统的内存、处理器和磁盘占用，程序卡死前可以一键关闭失控进程。
</p>

<p align="center">
  <a href="https://ygong2501.github.io/agent-watchdog/">设计过程说明</a> ·
  <a href="https://github.com/ygong2501/agent-watchdog/releases/latest">下载 v1.0.0</a>
</p>

---

## 实测数据

| 项目 | 数值 |
| --- | --- |
| 单个程序文件 | `44,544` 字节（`43.5 KB`） |
| 压缩包体积 | `24,318` 字节（`23.8 KB`） |
| 依赖的动态库 | `KERNEL32.dll`、`USER32.dll`、`GDI32.dll`、`SHELL32.dll`、`ADVAPI32.dll` |
| 运行内存 | 私有提交约 `3.08 MB`，任务管理器活动私有工作集约 `2.45 MB` |

## 功能说明

- **进程分组**：调用 `ntdll.dll` 的 `NtQuerySystemInformation` 一次性读取进程表，顺着父进程编号分成 Antigravity、Claude、独立终端、Windows Linux 子系统四组，同一个子进程只计入一组。
- **任务栏直显与告警**：自动把托盘图标置顶在任务栏外层。图标上直接显示 Antigravity 和 Claude 的内存占用（GB）；当全机处理器、总内存或任一组占用触及红线时整格变红，当非虚拟物理硬盘剩余空间低于阈值（默认 `20%`）时整格变橙。
- **左键急停**：左键点图标或按 `Ctrl + Alt + End` 打开急停菜单，按 `1` 到 `4` 直接结束对应一组进程。结束 Antigravity 子工具时会保留编辑器主窗口。
- **右键明细与设置**：右键显示全机负载、各组进程占用和每个盘符剩余空间。非信息类的选项放在 `Preferences (偏好设置)` 子菜单里，修改阈值会保存到注册表 `HKCU\Software\AgentWatchdog`，开机自启开关写入 `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`。
- **防崩溃设计**：纯 C 语言编写并禁用默认 C 运行时（`/NODEFAULTLIB`），不使用加壳工具。每 2 秒刷新一次不做动态堆内存申请，全程使用 64 位整数运算；磁盘检查放在 `64 KB` 栈的后台低优先级线程里，外接硬盘休眠时不会卡住主界面和急停菜单。

## 从源码编译

安装 Windows SDK 和 Visual Studio x64 C 工具链后运行：

```bat
build.bat
```

编译结果输出在 `dist\AgentWatchdog.exe` 和 `dist\AgentWatchdog_v1.0.zip`。可以用以下命令单独检查一次运行状态或核对依赖库：

```bat
dist\AgentWatchdog.exe --snapshot --out snapshot.tsv
dumpbin /imports dist\AgentWatchdog.exe
```
