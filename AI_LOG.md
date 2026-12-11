# AI usage log — Project 3 · Tideline

**提问人**　贺逸达（按本地 Git 署名起草）
**助手**　OpenAI Codex，GPT-6
**课程阶段**　第 11 周起，阶段 3，允许完整代理协助。

## 1. Key prompts and responses

### 贺逸达 · Entry 1 · 2026-12-11 · Week 11 实验与项目范围

**原始提示**

```text
/goal 帮我提取一下week11 任务P3的要求，然后在wsl的\~/2440099/starter-P3 中完成这项任务
```

**范围确认时的回答**

```text
完成整个 P3 项目
先按本地 Git 署名起草，其他信息留待确认
```

**助手回复节选**

> [...] 我会按你确认的范围完成整个 P3，基于课程提供的规则和代码做一款原创终端落块游戏。`TEAM.md` 先用 Git 署名贺逸达起草，其他成员信息留待确认。当前 `origin` 指向课程模板，我会在本地分支工作，不向模板仓库推送。 [...]

**处理情况**　由助手在 WSL 工程本地实施，成员对代码的采纳和修改情况待本人复核。

## 2. Where the assistant was wrong

对应 Entry 1。助手第一次从 PowerShell 调用 WSL 时尝试用 `tr -d` 去掉回车，
转义层次写错，实际删除了路径中的字母 r，命令在 `~/2440099/state-P3` 处报错。
改为通过 UTF-8 标准输入把脚本传给 Bash，再次核对工作目录并执行了起始工程的 debug 测试。

## 3. Course-subset violations

如发现超出课程子集的建议，在此记录原建议、违规原因和替代写法。

## 4. Code I cannot fully explain

待本人逐项复核。建议先解释 `Board` 的深拷贝、消行时的读写行号、跨等级计分和坏文件处理。

## 5. Declaration

本人理解并能解释所有提交代码、确认设计取舍后再签名。

**Signed**　待本人签署
