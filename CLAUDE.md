# 项目协作说明

本项目采用面向嵌入式软件项目的多 Agent 协作方式。默认由 `pm-agent` 统筹任务、状态、阶段推进、变更登记和人工门控。

## 目录职责

- `.claude/agents/`：Claude Code 可识别的 Agent 启动定义文件。
- `.claude/settings.json`：Claude Code 默认配置与权限配置。
- `Doc/agents/`：各 Agent 的未来 skills 和 templates 预留区。
- `Doc/input/`：人类提供的需求、PCB、datasheet、协议、测试材料和备注。
- `Doc/output/`：Agent 输出的项目文档、分析结果、计划、测试和审核记录。
- `Workspace/`：真实代码工程区，修改代码前必须确认任务、影响范围和审核状态。
- `Reference/`：参考工程区，默认只读，用于对照行为、协议和历史实现。

## 文档规则

- `Doc/output/` 下所有面向人类阅读的文档必须使用中文命名。
- 跨阶段推进必须经过 `review-agent` 审核，并由 Human Gate 人工确认。
- 不要一次性读取所有 skills。只在任务明确需要时读取对应 Agent 的专属路径。
- 现阶段 `Doc/agents/<agent>/skills/` 只作为未来 Skill 包容器。如果目录为空，不能假设对应 Skill 能力已经存在。
- Agent 应优先读取项目说明、当前阶段输出文档和任务相关输入资料，再决定是否需要调用其他 Agent。

## 默认协作流程

1. `pm-agent` 接收任务并判断阶段。
2. `pm-agent` 将任务分发给需求、硬件、架构、计划、编码、测试或审核 Agent。
3. 负责 Agent 在允许范围内读取资料并输出到 `Doc/output/` 对应目录。
4. 关键阶段切换前由 `review-agent` 审核。
5. 需要人工确认的事项必须进入 Human Gate，不能自动越过。
