# SmartBox 贡献指南

感谢您对 SmartBox 项目的关注！本文档将帮助您了解如何为项目做出贡献。

## 目录

- [行为准则](#行为准则)
- [如何贡献](#如何贡献)
- [开发流程](#开发流程)
- [代码规范](#代码规范)
- [提交规范](#提交规范)
- [Pull Request 指南](#pull-request-指南)
- [问题报告](#问题报告)
- [功能建议](#功能建议)

---

## 行为准则

### 我们的承诺

为了营造一个开放和友好的环境，我们承诺：

- 尊重不同的观点和经验
- 优雅地接受建设性批评
- 关注对社区最有利的事情
- 对其他社区成员表示同理心

### 不可接受的行为

- 使用性化的语言或图像
- 侮辱性或贬损性评论
- 公开或私下的骚扰
- 未经许可发布他人的私人信息
- 其他在专业环境中不适当的行为

---

## 如何贡献

### 贡献方式

您可以通过以下方式为项目做出贡献：

1. **报告 Bug**：提交详细的问题报告
2. **建议功能**：提出新功能或改进建议
3. **编写代码**：修复 Bug 或实现新功能
4. **改进文档**：完善或翻译文档
5. **测试代码**：测试新版本并反馈问题

### 开始之前

1. Fork 本仓库
2. 克隆您的 Fork：
   ```bash
   git clone https://github.com/your-username/smartBox.git
   cd smartBox
   ```
3. 添加上游仓库：
   ```bash
   git remote add upstream https://github.com/original/smartBox.git
   ```
4. 创建开发分支：
   ```bash
   git checkout -b feature/your-feature-name
   ```

---

## 开发流程

### 1. 同步主仓库

```bash
git fetch upstream
git checkout main
git merge upstream/main
```

### 2. 创建功能分支

```bash
# 功能开发
git checkout -b feature/feature-name

# Bug 修复
git checkout -b fix/bug-name

# 文档更新
git checkout -b docs/doc-name
```

### 3. 开发和测试

```bash
# 编译项目
make clean
make

# 运行测试
./bin/smartbox

# 检查代码风格（如果有）
# make lint
```

### 4. 提交更改

```bash
git add .
git commit -m "type: description"
```

### 5. 推送到 Fork

```bash
git push origin feature/your-feature-name
```

### 6. 创建 Pull Request

在 GitHub 上创建 Pull Request，填写 PR 模板。

---

## 代码规范

### C 语言规范

#### 命名规范

```c
/* 变量：小写字母，下划线分隔 */
int player_count;
char *file_path;

/* 函数：模块前缀 + 动词 + 名词 */
int player_init(Player *p);
void player_destroy(Player *p);

/* 宏：全大写，下划线分隔 */
#define MAX_PATH_LEN 256
#define SCREEN_WIDTH 800

/* 枚举：模块前缀 + 名词 */
typedef enum {
    PLAYER_STATE_IDLE,
    PLAYER_STATE_PLAYING,
} PlayerState;
```

#### 代码格式

```c
/* 缩进：4 个空格 */
int main(void)
{
    int i;
    for (i = 0; i < 10; i++) {
        printf("%d\n", i);
    }
    return 0;
}

/* 大括号：K&R 风格 */
if (condition) {
    do_something();
} else {
    do_other();
}

/* 函数定义：左大括号换行 */
int function_name(int arg)
{
    return arg * 2;
}
```

#### 注释规范

```c
/**
 * @brief 函数简要说明
 * 
 * 详细说明...
 * 
 * @param arg1 参数1说明
 * @param arg2 参数2说明
 * @return 返回值说明
 */
int function_name(int arg1, int arg2)
{
    /* 单行注释 */
    int result = arg1 + arg2;
    
    return result;
}
```

#### 错误处理

```c
/* 检查返回值 */
int ret = some_function();
if (ret != SUCCESS) {
    printf("Error: some_function failed\n");
    return FAILURE;
}

/* 检查指针 */
void *ptr = malloc(size);
if (ptr == NULL) {
    printf("Error: memory allocation failed\n");
    return FAILURE;
}
```

### 文档规范

#### README 格式

- 使用清晰的标题层级
- 包含代码示例
- 添加必要的截图
- 保持简洁明了

#### 代码注释

- 每个文件必须有文件头注释
- 每个函数必须有函数注释
- 复杂逻辑必须有行内注释
- 使用中文注释

---

## 提交规范

### 提交消息格式

```
<type>(<scope>): <subject>

<body>

<footer>
```

### Type 类型

| 类型 | 说明 |
|------|------|
| `feat` | 新功能 |
| `fix` | Bug 修复 |
| `docs` | 文档更新 |
| `style` | 代码格式（不影响功能） |
| `refactor` | 重构（不是新功能也不是修复） |
| `perf` | 性能优化 |
| `test` | 添加测试 |
| `chore` | 构建过程或辅助工具变更 |

### Scope 范围

| 范围 | 说明 |
|------|------|
| `player` | 媒体播放器 |
| `album` | 电子相册 |
| `gomoku` | 五子棋游戏 |
| `airplane` | 飞机大战游戏 |
| `ui` | 用户界面 |
| `core` | 核心库 |
| `build` | 构建系统 |
| `docs` | 文档 |

### 示例

```
feat(player): 添加音量控制功能

- 新增 player_set_volume() 函数
- 新增 player_volume_up() 函数
- 新增 player_volume_down() 函数
- 更新播放器界面显示音量

Closes #123
```

```
fix(gomoku): 修复 AI 评估函数错误

AI 在评估位置时没有正确计算斜向连珠，
导致 AI 难度降低。

修复了 evaluate_position() 函数中的计算逻辑。

Fixes #456
```

---

## Pull Request 指南

### PR 检查清单

在提交 PR 之前，请确保：

- [ ] 代码编译通过（`make`）
- [ ] 代码风格符合规范
- [ ] 添加了必要的注释
- [ ] 更新了相关文档
- [ ] 测试通过
- [ ] 提交消息符合规范

### PR 标题格式

```
<type>(<scope>): <subject>
```

示例：
- `feat(player): 添加音量控制功能`
- `fix(gomoku): 修复 AI 评估函数错误`
- `docs: 更新开发指南`

### PR 描述模板

```markdown
## 变更类型
- [ ] 新功能
- [ ] Bug 修复
- [ ] 文档更新
- [ ] 代码重构
- [ ] 性能优化

## 变更说明
<!-- 详细描述您的变更 -->

## 测试说明
<!-- 描述如何测试您的变更 -->

## 相关 Issue
<!-- 关联的 Issue 编号 -->
Closes #

## 截图
<!-- 如果适用，添加截图 -->
```

### 代码审查

所有 PR 都需要经过代码审查：

1. 至少一位维护者审查
2. 通过 CI 测试
3. 解决所有审查意见
4. 获得批准后合并

---

## 问题报告

### 报告前检查

在提交问题之前，请：

1. 搜索现有问题，避免重复
2. 确认使用的是最新版本
3. 阅读文档，确认不是使用问题

### 问题模板

```markdown
## 问题描述
<!-- 清晰简洁地描述问题 -->

## 复现步骤
1. 执行 '...'
2. 点击 '....'
3. 滚动到 '....'
4. 看到错误

## 期望行为
<!-- 描述您期望发生的情况 -->

## 实际行为
<!-- 描述实际发生的情况 -->

## 截图
<!-- 如果适用，添加截图 -->

## 环境信息
- 设备：[例如：树莓派 5]
- 系统：[例如：Ubuntu 22.04]
- 版本：[例如：1.0.0]
- 显示模式：[SDL2/Framebuffer]

## 日志
<!-- 粘贴相关日志 -->
```

### 问题标签

| 标签 | 说明 |
|------|------|
| `bug` | Bug 报告 |
| `enhancement` | 功能增强 |
| `documentation` | 文档问题 |
| `good first issue` | 适合新手 |
| `help wanted` | 需要帮助 |
| `wontfix` | 不会修复 |

---

## 功能建议

### 建议模板

```markdown
## 功能描述
<!-- 清晰描述您建议的功能 -->

## 使用场景
<!-- 描述这个功能解决什么问题 -->

## 实现建议
<!-- 如果有实现思路，请描述 -->

## 替代方案
<!-- 描述您考虑过的替代方案 -->

## 附加信息
<!-- 其他相关信息 -->
```

---

## 开发环境设置

### 必需软件

```bash
# Ubuntu/Debian
sudo apt update
sudo apt install build-essential gcc-arm-linux-gnueabihf
sudo apt install mplayer
sudo apt install libsdl2-dev libsdl2-image-dev  # 可选
```

### 编译项目

```bash
# 克隆仓库
git clone https://github.com/your-username/smartBox.git
cd smartBox

# 编译
make

# 运行
./bin/smartbox
```

### 调试

```bash
# 编译调试版本
make debug

# 使用 GDB
gdb ./bin/smartbox
```

---

## 项目结构

```
smartBox/
├── src/           # 源代码
│   ├── lib/       # 核心库
│   ├── player/    # 播放器模块
│   ├── album/     # 相册模块
│   ├── games/     # 游戏模块
│   ├── ui/        # UI 模块
│   └── main/      # 主程序
├── include/       # 头文件
├── config/        # 配置文件
├── scripts/       # 脚本
├── docs/          # 文档
├── Makefile       # 构建文件
└── README.md      # 项目说明
```

---

## 获取帮助

- **文档**：查看 `docs/` 目录
- **问题**：在 GitHub Issues 提问
- **讨论**：参与 GitHub Discussions

---

## 许可证

通过贡献代码，您同意您的贡献将根据 MIT 许可证授权。

---

感谢您的贡献！🎉
