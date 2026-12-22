# N64FlashcartMenu eme915-dev 中文定制版

基于 [n64brew/N64FlashcartMenu](https://github.com/n64brew/N64FlashcartMenu) 的中文本地定制分支，整合了
[john-steinmeyer/sc64-savestates](https://github.com/john-steinmeyer/sc64-savestates) 的 SummerCart64 Hook 功能，
保留上游全部基础功能，并增加中文界面、视频播放、背景音乐选择、字体切换、预览图增强和 4MB/8MB 内存优化。

本地仓库：`https://github.com/chiname915/N64FlashcartMenu`（分支 `eme915-dev`）

详细更新内容见 [CHANGELOG.md](CHANGELOG.md)。

## 主要功能

### Hook 游戏内功能

Hook 功能采用 [john-steinmeyer/sc64-savestates](https://github.com/john-steinmeyer/sc64-savestates) 的实现并整合到本中文定制版：

- **即时存档**：游戏内随时保存/读取存档；支持带缩略图的槽位面板，槽位数量随 SD 卡空间扩展；64MB 游戏支持直接读写 SD 卡存档；支持挂起与恢复游戏。
- **截屏**：通过自定义快捷键将当前游戏画面保存为 PNG 到 SD 卡。
- **慢动作与逐帧**：支持游戏内慢动作、暂停和逐帧步进。
- **FreeCam 自由镜头**：在存档画面或实时游戏上自由移动、缩放、旋转镜头，并可切换 HUD 与距离雾。
- **虚拟手柄记忆卡（Controller Pak）**：游戏可使用保存在 SD 卡上的虚拟手柄记忆卡；支持在手柄记忆卡管理器中导入/导出手柄记忆卡与单个存档。
- **映射记忆卡自动切换（Shadow Controller Pak）**：按游戏自动备份/恢复实体手柄记忆卡，支持中断恢复、旧式序列号提示与修复，以及启动前警告。
- **自定义快捷键**：支持全局快捷键和单个游戏独立快捷键配置。
- **Hook 中文面板**：使用文泉驿 12×12 点阵字库，支持 Hook 总开关及即时存档、虚拟手柄记忆卡、截图、慢动作、快捷键等二级开关菜单；ROM 选项和菜单设置均可直接切换并保持菜单打开。
- **其他 Hook 增强**：退出到菜单、重置按钮重启当前游戏、ROM 自动加载、libdragon Homebrew 支持，以及收藏夹（最多 256 个）和历史记录（最多 50 个）扩展。

### RTC 控制

- 新增 Joybus RTC 禁用选项（“禁用RTC（动物森林需关闭）”），可配合特制 SC64 固件在启动 ROM 前关闭 RTC。
- 神游 Animal Forest 等需要关闭 RTC 的游戏可在菜单设置中启用该选项。

### 视频播放

- 支持 MPEG-1/MPEG-PS（`.m1v`、`.mpg`、`.mpeg`、`.dat`、`.dv64`）和 H.264（`.h264`、`.264`、`.avc`）视频。
- 最大分辨率 352×288，宽度需为 32 的倍数，高度需为 16 的倍数。
- MPEG-PS 支持内嵌 MP2 音轨，也支持同名 `.wav64` 音轨；播放前自动停止背景音乐并释放数据库缓存，播放结束后恢复。

### 背景音乐

- 可从 SD 卡 `/menu/bgm` 目录选择 MP3/FLAC 音乐作为背景音乐。
- 支持关闭、单曲循环和全部循环模式。
- 针对 4MB/8MB 主机使用不同的 MP3/FLAC 解码缓冲区；播放背景音乐时降低预览图解码预算，减少列表操作卡顿。

### 字体切换

- 可从 SD 卡 `/menu/fonts` 目录选择 `.font64` 自定义字体，配置保存到 `menu/config.ini`，重启菜单后生效。
- 内置可用字体：柳煦芳润黑体粗体、破晓像素、汉仪小松备忘录简、文泉驿点阵宋体12px。

### 中文界面与预览图

- 全菜单中文化：浏览器、设置编辑器、ROM 信息、存档管理、Hook 面板、视频/音乐提示、错误信息等界面均使用中文。
- ROM 信息数据库改为内置 `rom:/menu/gameinfo.db`。
- 新增 `labels.db` 预览图支持：从 SD 卡 `/menu/labels.db` 读取游戏标签/缩略图，用于文件浏览器和 ROM 启动页预览。
- 预览图显示优先级：本地 `boxart/<ROM名>.png` → `labels.db` 缩略图 → 默认封面；缓存最近 3 张预览图以便快速回滚显示。
- 浏览器和 ROM 启动页统一使用底部居中缩放绘制预览图，支持自定义预览图开关。
- 支持列表循环滚动、Hook 高级设置、背景音乐/字体/预览源等菜单设置。

### 其他功能

- 已整合上游最新主分支功能，包括 ROM 补丁（IPS/BPS/UPS/APS/xDelta）、USB 文件管理命令、SD 卡低空间警告、Datel 金手指改进、无烧录卡时 Flashcart Info 崩溃修复等。
- 新增 SNES 模拟器 sodium64 的补丁 ROM 头识别改进与 ROM 转换脚本增强，支持 Unicode 文件名和 512 字节 copier header 自动剥离。

## 安装与使用

### SummerCart64

1. 安装 4MB Expansion Pak（推荐，安装后主机总内存为 8MB）。
2. 将编译生成的 `sc64menu.n64` 放到 SD 卡根目录。
3. 将所需资源放到 SD 卡对应目录：
   - `/menu/bgm/`：MP3/FLAC 背景音乐
   - `/menu/fonts/`：`.font64` 自定义字体
   - `/menu/labels.db`：游戏标签/缩略图数据库
   - `/menu/emulators/`：模拟器文件
   - `boxart/`：本地封面图片
4. 在菜单设置中选择背景音乐、字体和预览图选项；在 ROM 选项或菜单设置中配置 Hook 功能。

### 64Drive

将 `menu.bin` 放到 SD 卡根目录。

### 4MB/8MB 内存优化

- 推荐安装 4MB Expansion Pak 以获得更完整的 Hook、即时存档、FreeCam 和视频播放体验。
- 默认使用 4M 字库；背景音乐按内存大小自动选择 MP3/FLAC 解码缓冲区。
- 浏览器预览图最多缓存 3 张并限制每帧解码预算。
- 视频播放前释放数据库缓存、播放后自动恢复，降低 4MB 主机内存不足风险。

## 构建

在 libdragon 开发容器中执行：

```bash
make clean
make -j4 all
```

生成文件位于 `output/`：

- `sc64menu.n64`（SummerCart64）
- `menu.bin`（64Drive）
- `N64FlashcartMenu.n64`、`OS64.v64`、`OS64P.v64`

## 来源与许可

- 上游项目：[n64brew/N64FlashcartMenu](https://github.com/n64brew/N64FlashcartMenu)
- Hook/即时存档功能来源：[john-steinmeyer/sc64-savestates](https://github.com/john-steinmeyer/sc64-savestates)
- 本分支仓库：[chiname915/N64FlashcartMenu](https://github.com/chiname915/N64FlashcartMenu)

本项目采用 [GNU Affero General Public License v3.0](LICENSE.md)。上游作者与贡献者信息见 [N64FlashcartMenu](https://github.com/n64brew/N64FlashcartMenu)。
