# This project is developed and maintained in free time. Please consider sponsoring it.

# Release Notes
Files are made available:
- **For the SummerCart64**, download and use the `sc64menu.n64` file in the root of your SD card.
- **For the 64Drive**, download and use the `menu.bin` file in the root of your SD card.
- **For compatible Emulators**, download and use the `N64FlashcartMenu.n64` file.

## Release Notes 2026-12-22 - eme915-dev 中文定制版

- **New Features**
	- 已整合上游最新主分支功能，包括 ROM 补丁（IPS/BPS/UPS/APS/xDelta）、USB 文件管理命令、SD 卡低空间警告、Datel 金手指改进、无烧录卡时 Flashcart Info 崩溃修复等。
	- **Hook 游戏内功能（采用 [john-steinmeyer/sc64-savestates](https://github.com/john-steinmeyer/sc64-savestates)）**
		- 即时存档：支持游戏内保存/读取存档、带缩略图的槽位面板，槽位数量随 SD 卡空间扩展；64MB 游戏支持直接读写 SD 卡存档；支持挂起/恢复游戏。
		- 截屏：可通过自定义快捷键将当前游戏画面保存为 PNG 到 SD 卡。
		- 慢动作与逐帧：支持游戏内慢动作、暂停和逐帧步进。
		- FreeCam 自由镜头：支持在存档画面或实时游戏上自由移动、缩放、旋转镜头，并可切换 HUD 与距离雾。
		- 虚拟手柄记忆卡：游戏可使用保存在 SD 卡上的虚拟 Controller Pak；支持在手柄记忆卡管理器中导入/导出手柄记忆卡与单个存档。
		- 映射记忆卡自动切换（Shadow Controller Pak）：按游戏自动备份/恢复实体手柄记忆卡，支持中断恢复、旧式序列号提示与修复，以及启动前警告。
		- 自定义快捷键：支持全局快捷键和单个游戏独立快捷键配置。
		- Hook 中文面板：使用文泉驿 12×12 点阵字库，支持 Hook 总开关及即时存档、虚拟手柄记忆卡、截图、慢动作、快捷键等二级开关菜单；ROM 选项和菜单设置均可直接切换。
		- 退出到菜单、重置按钮重启当前游戏、ROM 自动加载，以及收藏夹和历史记录扩展。
	- **RTC 控制**
		- 新增 Joybus RTC 禁用选项（“禁用RTC（动物森林需关闭）”），可配合特制 SC64 固件在启动 ROM 前关闭 RTC；神游 Animal Forest 等需要关闭 RTC 的游戏可使用该选项。
	- **视频播放**
		- 新增视频播放器：支持 MPEG-1/MPEG-PS（`.m1v`、`.mpg`、`.mpeg`、`.dat`、`.dv64`）及 H.264（`.h264`、`.264`、`.avc`）视频，最大分辨率 352×288，宽度需为 32 的倍数、高度需为 16 的倍数。
		- MPEG-PS 支持内嵌 MP2 音轨，也支持同名 `.wav64` 音轨；播放前自动停止背景音乐并释放数据库缓存，播放结束后恢复。
	- **背景音乐**
		- 新增背景音乐文件选择：可从 SD 卡 `/menu/bgm` 目录选择 MP3/FLAC 音乐，支持关闭、单曲循环和全部循环模式。
		- 针对 4MB/8MB 主机使用不同的 MP3/FLAC 解码缓冲区；播放背景音乐时降低预览图解码预算分配，减少列表操作卡顿。
	- **字体切换**
		- 新增自定义字体选择：可从 SD 卡 `/menu/fonts` 目录选择 `.font64` 字体，配置保存到 `menu/config.ini`，重启菜单后生效；支持“默认字体”和多个自定义字体文件。
		- 新增字体资源并更新字体映射：柳煦芳润黑体粗体、破晓像素、汉仪小松备忘录简、文泉驿点阵宋体12px。
	- **中文界面与预览**
		- 全菜单中文化：浏览器、设置编辑器、ROM 信息、存档管理、Hook 面板、视频/音乐提示、错误信息等界面均使用中文。
		- ROM 信息数据库改为内置 `rom:/menu/gameinfo.db`；移除 `rom_info.meta` 结构及旧截图回退逻辑，保留 ROM-Pak `libdragon.version` 读取。
		- 新增 `labels.db` 预览图支持：从 SD 卡 `/menu/labels.db` 读取游戏标签/缩略图，用于文件浏览器和 ROM 启动页预览；显示优先级为本地 `boxart/<ROM名>.png` → `labels.db` 缩略图 → 默认封面，并缓存最近 3 张预览图以便快速回滚显示。
		- 浏览器和 ROM 启动页统一使用底部居中缩放绘制预览图（`BOXART_X + BOXART_WIDTH / 2` 水平居中、`BOXART_Y + BOXART_HEIGHT` 底部对齐），支持自定义预览图开关。
		- 支持自定义预览图开关、列表循环滚动、背景音乐/字体/预览源等菜单设置，并允许开关项按确认键直接切换且保持菜单打开。
		- 新增 SNES 模拟器 sodium64 的补丁 ROM 头识别改进与 ROM 转换脚本增强，支持 Unicode 文件名和 512 字节 copier header 自动剥离。

- **Bug Fixes**
	- 优化背景音乐播放时列表操作的流畅度，修复预览图解码与音频解码争抢时间导致的卡顿。
	- 修复视频播放器 MPEG/MP2 音频启动异常及播放前缓存占用问题。

- **Other**
	- 更新中文文档与功能说明。
	- 新增字库构建规则及外部字体文件映射。

### Breaking changes
- None.

### Notes
- 推荐安装 4MB Expansion Pak（扩展内存卡，安装后主机总内存为 8MB），以获得更完整的 Hook、即时存档、FreeCam 和视频播放体验。
- 针对 4MB/8MB 内存主机进行了优化：默认使用 4M 字库；背景音乐按内存大小自动选择 MP3/FLAC 解码缓冲区；浏览器预览图最多缓存 3 张并限制每帧解码预算；视频播放前释放数据库缓存、播放后自动恢复，降低 4MB 主机内存不足的风险。
- 本项目基于上游 N64FlashcartMenu 并将本地定制功能保持在中文本地版 `eme915-dev` 分支。

## Release Notes 202x-vFuture

- **New Features**
	- None.

- **Bug Fixes**
	- None.

- **Documentation**
	- None.

- **Refactor**
	- None.

- **Other**
	- None.

### Breaking changes
- None.

### Notes
- dragonminded/libdragon was archived. As a stepping stone, the links were changed to n64brew/libdragon.

### Current known Issues
- SC64: Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu.
- PixelFX HDMI mods may need to be updated to latest FW to support display.

### Deprecation notices
- None.


## Release Notes 202x-vNext

- **New Features**
	- USB commands to manage the files on the SD card while the menu is in operation (see the developer guide).
	- Add ROM Patch support (xDelta, BPS, IPS and others).
	- Add startup warning when SD card storage is very low (less than 100 MiB)

- **Bug Fixes**
	- Avoid Flashcart Info crash without a flashcart.

- **Documentation**
	- The website now contains documention for each version of the menu, rather than just the latest.

- **Refactor**
	- Simplify Datel cheats UX and allow opening cheat files from the browser.
	- Improve speed of loading regional ROM's that contain full descriptions.

- **Other**
	- None.

### Breaking changes
- None.

### Notes
- dragonminded/libdragon was archived. As a stepping stone, the links were changed to n64brew/libdragon.

### Current known Issues
- SC64: Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu.
- PixelFX HDMI mods may need to be updated to latest FW to support display.

### Deprecation notices
- None.


## Release Notes 2026-11-27 - Tagged 0.3.10

- **New Features**
	- Enable ROM info to show full ROM descriptions (rather than just short descriptions) when available.

- **Bug Fixes**
	- None.

- **Documentation**
	- None.

- **Refactor**
	- Advanced ROM description info to show libdragon based ROMs correctly.
	- Improved action bar scroll characters to align all menus.

- **Other**
	- None.

### Breaking changes
- None.

### Notes
- dragonminded/libdragon was archived. As a stepping stone, the links were changed to n64brew/libdragon.

### Current known Issues
- SC64: Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu.
- PixelFX HDMI mods may need to be updated to latest FW to support display.

### Deprecation notices
- None.


## Release Notes 2026-11-20 - Tagged 0.3.9

- **New Features**
	- Added four selectable built-in background music tracks.

- **Bug Fixes**
	- Fix: Long nested folder names cause the menu path buffer to grow, pointing to freed memory.
	- Fix: Memory allocation issues with background images on consoles using a Jumper Pak.

- **Documentation**
	- None.

- **Refactor**
	- Menu Credits, Flashcart Information and N64 Information are now shown as tabs within the Device Information screen. 
	- Controller Pak Manager has been improved to align with the rest of the menu.
	- Improve Settings Editor, splitting options list into into tabs and making it directly editable.
	- Improve UI responsiveness when loading or unloading ROM's with embedded metadata.

- **Other**
	- None.

### Breaking changes
- None.

### Notes
- dragonminded/libdragon was archived. As a stepping stone, the links were changed to n64brew/libdragon.

### Current known Issues
- SC64: Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu.
- PixelFX HDMI mods may need to be updated to preview FW to support display.

### Deprecation notices
- None.

## Release Notes 2026-11-15 - Tagged 0.3.8

- **New Features**
	- Browser items that are too long now ticker.
	- audio player tracks that are too long now ticker.

- **Bug Fixes**
	- Preserve alpha transparency in decoded boxart.
	- Fix music player track queue UI overflow.
	- Close the current track's SD file handle before reconfiguring audio

- **Documentation**
	- Menu credits were updated to n64brew.
	- Manual was improved for boxart

- **Refactor**
	- Menu action bar items for tabs.

- **Other**
	- None.

### Breaking changes
- Minimum SC64 Firmware is now 2.18.0.

### Notes
- dragonminded/libdragon was archived. As a stepping stone, the links were changed to n64brew/libdragon.

### Current known Issues
- Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu.
- PixelFX HDMI mods may need to be updated to latest FW to support display.
- Setting Background Images (for consoles with a Jumper Pak) is more restrictive due to other features taking priority.
- SC64 firmware 2.18.0 and below may experience issues.

### Deprecation notices
- None.


## Release Notes 2026-11-01 - Tagged 0.3.7

- **New Features**
	- Improve homebrew ROM detection text for "region free", and "Expansion Pak".
	- Add JPEG decoding support.

- **Bug Fixes**
	- None

- **Documentation**
	- Updated for JPEG support.

- **Refactor**
	- None.

- **Other**
	- None.

### Breaking changes
- None.

### Notes
- dragonminded/libdragon was archived. As a stepping stone, the links were changed to n64brew/libdragon.

### Current known Issues
- Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu.
- PixelFX HDMI mods may need to be updated to latest FW to support display.
- Setting Background Images (for consoles with a Jumper Pak) is more restrictive due to other features taking priority.

### Deprecation notices
- None.


## Release Notes 2026-10-30 - Tagged 0.3.6

- **New Features**
	- ~~Browser now allows hiding files and folders with hidden attributes set (thanks [Xeroxxx](https://github.com/Xeroxxx)).~~ Awaiting performance enhancement.
	- Add low voltage warning on startup for flashcarts that support it.
	- Add metadata for the menu ROM.
	- Add embedded homebrew ROM metadata support.

- **Bug Fixes**
	- Fix Datel Code Types:
		- `DE` cheat codes no longer consume the next cheat line like other conditional opcodes (`D0`, `D1`, `D2`, `D3`).
  		- `DE` opcodes are still ignored by the cheat engine, but they don't prevent the next line from executing anymore.
  		- E.g., `DE000400 0000` followed by `EE000000 0000` (for 1080° Snowboarding) would previously skip the `EE` line, causing the game to freeze at startup.
	- Fix (opt-in flag) autoload feature failing to load paths correctly.
	

- **Documentation**
	- None.

- **Refactor**
	- DFS: Each asset type is now contained within a subdirectory rather than a flat file system.
	- Improve Expansion pak use wording to align with n64brew header support.

- **Other**
	- Removed deprecated boxart compatibility (it has been an opt-in build flag since V0.3.0)
	- Update libdragon submodule to latest version.
	- Update dr_libs submodule to latest version.
	- Update libspng submodule to latest version.
	- Update miniz submodule to latest version.

### Breaking changes
- None.

### Notes
- dragonminded/libdragon was archived. As a stepping stone, the links were changed to n64brew/libdragon.

### Current known Issues
- Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu.
- PixelFX HDMI mods may need to be updated to latest FW to support display.

### Deprecation notices
- None.

## Release Notes 2026-10-17 - Tagged 0.3.5

- **New Features**
	- None.

- **Bug Fixes**
	- Fix: Certain libdragon ROMs between August 2023 and April 2025 stopped working. Added VI->CR reset to boot.c
	- Fix: Certain Aleck64 conversions not working. Added checksum match to boot.c

- **Documentation**

- **Refactor**

- **Other**
	- Updated the docbuilder Dockerfile.
	- Updated license options wording for clarity.
	- Updated PR template checklist items - Add a checkbox for AI helped. 

### Breaking changes
- None.

### Notes
- None.

### Current known Issues
- Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu.
- PixelFX HDMI mods may need to be updated to latest FW to support display.

### Deprecation notices
- None.

## Release Notes 2026-09-12 - Tagged 0.3.4

- **New Features**
	- None.

- **Bug Fixes**
	- Fix potential crashes in Zelda OOT, The boot function now resets the VI (mainly H-Sync) registers to fix the issue.

- **Documentation**

- **Refactor**

- **Other**

### Breaking changes
- None.

### Notes
- None.

### Current known Issues
- Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu. This is expected until disk swapping is fully implemented.
- PixelFX HDMI mods may need to be updated to latest FW to support display.

### Deprecation notices
- None.

## Release Notes 2026-08-26 - Tagged 0.3.3

- **New Features**
	- Adds Background music.
	- Adds ability to use infinite scroll within the file browser.
	- ROM override submenu now remembers current custom settings.
	- Added extra info to the flashcart information screen to show Button state and voltage on supported carts.
	- Experimental DD swap support.
	- Added console region to the system information screen.
	- Audio (MP3) player now supports FLAC and ID3 metadata (thanks [zelifcam](https://github.com/zelifcam)).
	- Add Emulator ROM override INI and extra emulator extension file type matches.
	- Add progress of save file creation on ROM load.
	- Add ability to override emulator configurations through INI file.
	- Add option to clear RDRAM on a per ROM basis (required for RTYI demo).
	- Add ROM additional metadata (Maximum number of simultaneous players that the game supports).
	- Add warning before loading a ROM requiring an Expansion Pak that isn't present for supported ROMs.
	
- **Bug Fixes**
	- CPak manager: Large Controller Paks with more than 123 pages are now shown properly.
	- CPak notes backup and restore now works with invalid FAT characters.
	- Move CA and KR ROM tv types to NTSC.

- **Documentation**
	- Improved DD section with latest information.
	- Improved MP3 player information.
	- Improved Emulator information with ROM overrides.
	- Minor fixes.

- **Refactor**
	- Optimized PNG handler to work on memory-constrained consoles (without an Expansion Pak).
	- Improved memory usage and OOB fixes across the whole codebase.

- **Other**
	- Added ED64 pseudo state for later consumption.
	

### Breaking changes
- None.

### Notes
- Progress has been made towards disk swapping, but it is still WiP.
- RTYI Demo requires the new "Clear RDRAM on boot" ROM override to work.

### Current known Issues
- Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu. This is expected until disk swapping is fully implemented.
- Some users have reported crashes in Zelda OOT (anti-piracy checks). Menu V0.2.0 works as expected.
- PixelFX HDMI mods may need to be updated to latest FW to support display.

### Deprecation notices
- None.


## Release Notes 2026-05-23 - Tagged 0.3.2

- **New Features**
	- Adds settings to hide cheat and save file types in the browser.
	- Adds ability to display embedded homebrew ROM metadata in ROM info.
	- Adds ability to display Commercial game metadata using ROM DB.
	- Menu settings now know what setting is currently applied.

- **Bug Fixes**
	- Neon64 1Mbit SRAM.
	- Potential buffer overflows.
	- Fixed an issue where large ROMs failed to load in certain circumstances.
	- Fixed a lockup when selecting a game in history when the ROM no longer exists.

- **Documentation**
	- Minor fixes.

- **Refactor**
	- PAL60 (using new libdragon support).
	- ROM view, Age ratings and other metadata now align and support homebrew metadata standard.
	- Menu credits.
	- Disk Drive, disk info view.
	- CPak manager, Added menu option to for notes restore.
	- Replace mini.c INI lib with custom implementation.
	- Browser highlight colour for better display on CRT.

- **Other**
	- Updated libDragon {preview} SDK.
	- Updated miniz lib.
	- Updated minimp3.
	- Add docfx devcontainer.
	- Remove rolling prerelease (all releases to main should be tagged).
	- Added AI instructions to repo.
	- Added an extra build option (run-debug-reboot) that aids debugging remotely without the need for uploading files to the SD card.
	

### Breaking changes
- (as of 2026-03-15) libdragon SDK (and this menu) now requires MI repeat mode support, (supported by latest Ares and Gopher64, A3D also works though needs the latest FW). 

### Notes
- (as of 2026-03-01) libdragon {preview} SDK now compiles ROMs that use EEPROM to conform with OG wait timings by default.
- Progress has been made towards disk swapping, but it is still WiP.

### Current known Issues
- Menu sound FX may not work properly when a 64 Disk Drive is also attached (work around: turn sound FX off).
- Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu. This is expected until disk swapping is fully implemented.
- Some users have reported crashes in Zelda OOT (anti-piracy checks). Menu V0.2.0 works as expected.
- A user has reported that the menu fails to load RTYI demo 2. Workaround by not setting a background image.
- PixelFX HDMI mods may need to be updated to latest FW to support display.


### Deprecation notices
- None.


## Release Notes 2025-12-04 - Tagged 0.3.1

- **New Features**
	- Settings contexts now preset to the saved option.
	- Added latest Viewpoint64 final proto ROM to database.
	- Added Rumble PAK and Transfer PAK features to ROM info screen.

- **Bug Fixes**
	- Fixed MP3 Player crashes menu if the MP3 file's sample rate is less than 44100 hz and menu SFX are enabled.
	- Fixed game_code_path size that caused crash when loading homebrew boxart.
	- Fixed boot process which could lead to blank screens or crashes.
	- Fixed a potential issue that could happen when a RTC was not detected.


- **Documentation**
	- Moved ED64 documentation to [98_flashcart_wip.md](./docs/98_flashcart_wip.md)
	- Other minor fixes.

- **Refactor**
	- Output 4MB files as MB, rather than kB.
	- Improved icons for direction.
	- Controller Pak now selects notes using up/down rather than left/right.

- **Other**
	- Updated libDragon SDK.
	- Updated docker container to Trixy

### Breaking changes
- None.


### Current known Issues
- Menu sound FX may not work properly when a 64 Disk Drive is also attached (work around: turn sound FX off).
- Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu. This is expected until disk swapping is implemented.
- Some users have reported crashes in Zelda OOT (anti piracy checks). Menu V0.2.0 works as expected.
- A user has reported that the menu crashes with a CPU exception. Menu V0.2.0 works as expected.


### Deprecation notices
- None.


## Release Notes 2025-11-15 - Tagged 0.3.0

- **New Features**
	- Added ability to hide save folders (on by default).
	- Added ability to reset the menu setting to default from the menu UI.
	- Updated the UI font to Firple-Bold which supports more characters.
	- Shows info message within the loading progress bar.
	- Add the ability to display ESRB age ratings (see [documentation](./docs/65_experimental.md)).
	- Add Beta Datel code GUI (see [documentation](./docs/13_datel_cheats.md)).
	- Add ability to load boxart from ROMs that use the homebrew header (see [documentation](./docs/19_gamepak_boxart.md)).
	- Add ability to extract files from ZIP archives (thanks [VicesOfTheMind](https://github.com/VicesOfTheMind)).
	- Add Alpha FEATURE_PATCHER_GUI_ENABLED (build flag to enable it).
	- Add Controller Pak manager (thanks [LuEnCam](https://github.com/LuEnCam))
	- Add Game art image switching (thanks [dpranker](https://github.com/dpranker))

- **Bug Fixes**
	- Fix ability to set the RTC via menu (Hotfixed in last release).
	- Fix Game ID (used by PixelFX HDMI mods) sent over Joybus is not working (Hotfixed in last release).
	- Fix GB / GBC emulator not saving in certain circumstances (Hotfixed in last release).
	- Fix issue with emulation of cold boot, as otherwise the FPU might start in an unexpected state.
	- Fix missing enum case for 1 Mbit SRAM saves (Hotfixed in last release).

- **Documentation**
	- Improved Emulator information for known working NES emulator version.
	- Updated experimental features to reflect feature change.
	- Added sounds documentation.
	- Updated autoload to reflect feature change.

- **Refactor**
	- Improve tab navigation by using any left/right control input and add cursor SFX.
	- Add ability for font style to be used in ui_components_main_text_draw and ui_components_actions_bar_text_draw.

- **Other**
	- Updated libDragon SDK.
	- Updated miniz library.
	- Updated Github templates.

### Breaking changes
* Deprecated "Autoload ROM" function was removed from menu (use `FEATURE_AUTOLOAD_ROM_ENABLED` as a build flag to re-enable it).
* Deprecated Boxart image handler was removed (see [documentation](./docs/19_gamepak_boxart.md) for new boxart link).
* ROM's that used custom CIC, TV and/or Save type set from the menu will need to re-set them, now uses "custom_boot" header within the ini file.


### Current known Issues
* Menu sound FX may not work properly when a 64 Disk Drive is also attached (work around: turn sound FX off).
* Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu. This is expected until disk swapping is implemented.
* MP3 Player crashes menu if the MP3 file's sample rate is less than 44100 hz and menu SFX are enabled.
- Some users have reported crashes in Zelda OOT (anti piracy checks). Menu V0.2.0 works as expected.
- A user has reported that the menu crashes with a CPU exception. Menu V0.2.0 works as expected.


### Deprecation notices
* Boxart directory has changed to metadata directory.


## Release Notes 2025-03-31 - Tagged 0.2.0

- **New Features**
	- Introduced tabs in main menu for ROM favorites and recently played ROM history.
	- Introduced first run check to ensure users are aware of latest changes.
	- Introduced ability to turn off GUI loading bar.
	- BETA_FEATURE: Introduces ROM descriptions from files.
	- BETA_FEATURE: Enabled setting for fast ROM reboots on the SC64.
	- Add macOS metadata to hidden files.
	- Added settings schema version for future change versioning.
	- Added setting for PAL60 compatibility mode (see breaking changes).
	- BETA_FEATURE: Added setting for line doublers that need progressive output, enable using "force_progressive_scan" setting in `config.ini`.


- **Bug Fixes**
	- Menu sound FX issues (hissing, popping and white noise).
	- RTC not showing or setting correct date parameters in certain circumstances.
	- ~~GB / GBC emulator not saving in certain circumstances.~~


- **Documentation**
	- Re-orginised and improved user documentation.
	- Added a lot of doxygen compatible code comments.
	- Added project license.


- **Refactor**
	- RTC subsystem (align with libDragon improvements).
	- Boxart images (Deprecates old boxart image folder layout).
	- Settings (PAL60 compatibility, schema version, fast reboot, first run, progress bar).

- **Other**
	- Updated libDragon SDK.
	- Updated miniz library.

### Breaking changes
* ~~GB /GBC emulator changed save type to SRAM (from FRAM) to improve compatibility with Summercart64 (which only uses H/W compatible FRAM), this may break your ability to load existing saves.~~
* For similar PAL60 functionality, you may need to also enable the new "pal60_compatibility_mode" setting in `config.ini`.


### Current known Issues
* The RTC UI requires improvement (awaiting UI developer).
* Menu sound FX may not work properly when a 64 Disk Drive is also attached (work around: turn sound FX off).
* Fast Rebooting a 64DD disk once will result in a blank screen. Twice will return to menu. This is expected until disk swapping is implemented.
* MP3 Player crashes menu if the MP3 file's sample rate is less than 44100 hz.


### Deprecation notices
* Autoload ROM's will be deprecated in favor of Fast Reboot in a future menu version.
* Old boxart images using filenames for game ID is deprecated and the compatibility mode will be removed in a future release.


## Release Notes 2025-01-10

- **Bug Fixes**
	- Fixed menu display (PAL60) by reverted libdragon to a known working point and re-applying old hacks.

### Current known Issues
* The RTC UI requires improvement (awaiting UI developer).
* Menu sound FX may not work properly when a 64 Disk Drive is also attached (work around: turn sound FX off).
[Pre-release menu]:
* BETA_SETTING: PAL60 when using HDMI mods has regressed (awaiting libdragon fix).
* ALPHA_FEATURE: ED64 X Series detection does not occur properly (however this is not a problem as not tag released asset).
* ALPHA_FEATURE: ED64 V Series only supports loading ROMs (however this is not a problem as not tag released asset).


## Release Notes 2024-12-30

- **New Features**
	- Introduced menu sound effects for enhanced user experience (the default is off).
	- Added N64 ROM autoload functionality, allowing users to set a specific ROM to load automatically.
	- Added menu boot hotkey (hold `start` to return to menu when autoload is enabled).
	- Added context menu and settings management options GUI for managing various settings in `config.ini`.
	- Added functionality for editing the real-time clock (RTC) within the RTC menu view.
	- Improved flashcart info view for showing supported flashcart features and version.
	- Enhanced UI components with new drawing functions and improved organization.
	- Added emulator support for `SMS`, `GG`, and `CHF` ROMs.
	- Enhanced joypad input handling for menu actions, improving responsiveness.
	- Optimized boxart image loading from filesystem.
	- Improved various text to make the functionality more clear.

- **Bug Fixes**
	- Improved error handling in multiple areas, particularly in save loading and ROM management.
	- Enhanced memory management to prevent potential leaks during error conditions.
	- Fixed text flickering in certain circumstances.

- **Documentation**
	- Updated README and various documentation files to reflect new features and usage instructions.
	- Added detailed setup instructions for SD cards and menu customization.
	- Enhanced clarity in documentation for RTC settings and menu customization.
	- Improved organization and clarity of SD card setup instructions for various flashcarts.

- **Refactor**
	- Standardized naming conventions across UI components for better organization.
	- Restructured sound management and input handling for improved responsiveness.
	- Streamlined the loading state management for ROMs and disks within the menu system.
	- Improved clarity and usability of the developer guide and other documentation files.

### Current known Issues
* BETA_SETTING: PAL60 when using HDMI mods has regressed (awaiting libdragon fix).
* The RTC UI requires improvement (awaiting UI developer).
* Menu sound FX may not work properly when a 64 Disk Drive is also attached (work around: turn sound FX off).
* ALPHA_FEATURE: ED64 X Series detection does not occur properly (however this is not a problem as not tag released asset).
* ALPHA_FEATURE: ED64 V Series only supports loading ROMs (however this is not a problem as not tag released asset).

### Breaking changes
* Disk drive expansion ROMs are now loaded with `Z|L` instead of `R` to align with ROM info context menu (and future functionality).
