# Paint 协作知识库

更新：2027-01-02（北京时间）。这是面向协作 Agent 的共享上下文，不替代根 README（面向用户的下载与测试指南）。

## 新会话入口

1. 阅读 [CONTEXT](CONTEXT.md)、[STATUS](STATUS.md)、[COLLABORATION](COLLABORATION.md)。
2. 执行具体任务时按需查阅 [ARCHITECTURE](ARCHITECTURE.md)、[DECISIONS](DECISIONS.md)、[ROADMAP](ROADMAP.md)、[TESTS](TESTS.md)、[DEVELOPMENT_MODE](DEVELOPMENT_MODE.md)。
3. 查看 [首次交接](handoffs/2027-01-02-bootstrap.md)；再核对当前工作树的 HEAD、git status 和对应源码。
4. 不需要通读整个仓库或历史聊天。只读取本任务相关文件。先报告基线和计划，再开始执行。
5. 完成后按协作规范更新状态并留下简短交接；不要把全部终端输出或完整聊天写进这里。

| 文件 | 用途 |
|---|---|
| CONTEXT | 项目目的、用户需求和设备约束 |
| STATUS | 当前版本、已实现与未验证事项 |
| ARCHITECTURE | 实际目录、构建、存储及模块边界 |
| DECISIONS | 已定稿设计与禁止回退项 |
| ROADMAP | 接下来按优先级开展的工作 |
| TESTS | 已有证据、测试计划、结果记录格式 |
| COLLABORATION | Orca 多 Agent 工作约定与强制角色分工 |
| DEVELOPMENT_MODE | 阶段式开发、一键自动测试中心与正式发布隔离 |
| handoffs/ | 按日期和任务保存交接 |

事实来源：仓库源码和可核验的提交/测试报告、用户真机反馈。冲突时以实际版本对应的证据为准，并明确标注未知。此目录是公开仓库的一部分，不存放凭据、私人聊天、个人资料或未获授权的本地文件。
