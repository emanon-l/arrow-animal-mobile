# 借过一下 · Android 试玩版 0.2.0

沿箭头方向把动物送出棋盘，避开挡路的箭身。连续移出三只同类动物，还能获得三连加分。手机版支持四个篇章共 48 关、无尽模式和同屏双人。

**[下载安卓 APK 和离线网页版](https://github.com/emanon-l/arrow-animal-mobile/releases/tag/v0.2.0)** · [查看测试记录和 APK 校验值](TESTS.md)

| 首页 | 选择关卡 | 夜行小猫 | 通关结算 |
| --- | --- | --- | --- |
| ![游戏首页](docs/screenshots/home.png) | ![选择关卡](docs/screenshots/levels.png) | ![夜行小猫](docs/screenshots/board.png) | ![通关结算](docs/screenshots/result.png) |

截图来自 Android 15 模拟器。这个独立项目基于小组[电脑版的 main 分支快照](https://github.com/Mavis779-creator/arrow-animal-minigame/tree/dee78c1ffb75e97cde21b4ae35eb7870f76278d8)，已包含编译所需的源码、关卡、字体和字体许可。编译和运行都不需要访问原仓库。

## 安装与上手

把 ArrowAnimal-v0.2.0.apk 发到安卓手机，在手机文件管理器里打开，按系统提示安装。包名为 cn.jieguo.mobile，使用本地试玩签名。最低系统为 Android 8.0，需要支持现代网页功能的 Android System WebView。测试环境是 Android 15 x86_64 模拟器，尚未验证实体手机。游戏无网络权限，不用注册。

电脑上可用较新的 Edge 或 Chrome 打开 ArrowAnimal-offline.html。电脑浏览器和 APK 的存档相互独立。浏览器禁用本地存储、使用隐私模式或更换文件位置时，进度可能不保留。

1. 首页点「开始闯关」进入夜行小猫。第一次玩也可点「玩法说明」，从经典篇第一关练习。已有正式进度时，另开正式关卡会替换当前未完成的对局。
2. 点箭尖、箭身或尾端移出箭头。按住 0.5 秒预览路线，绿色虚线表示出口畅通，红叉标出阻挡。长按松手不会发射、扣心或使用提示。双指缩放，放大后单指拖动，点百分比恢复全图。电脑用鼠标滚轮缩放。
3. 尝试被挡住的箭头扣 1 颗心，点空白不扣心。每次移出得 10 分，连续三支同色额外得 30 分。点「可移动」可免费筛选。正式首通奖励 20 积分，商店中 10 积分可换提示、30 秒或 1 颗心。
4. 经典篇第一关先从左到右依次点三支青色箭头，再移出两支向下的箭头，可得 80 分。
5. 各篇独立解锁，锁定关卡可自由试玩。选中关卡后点「同屏双人」可在一部手机上轮换操作，成功移出才换人。无尽模式每盘额外加 100 分，每 12 盘旋转一次。上述三种模式不计正式闯关奖励。
6. 仅正式闯关保存未完成棋盘，暂停、切后台或每次操作会存档。应用被强制关闭可能丢失最后几秒计时。通关记录最多保留最近 100 局，每关的最佳成绩另存。卸载应用会丢失本机进度。

| 按住看出口 | 受阻时显示红叉 | 导入图片生成关卡 |
| --- | --- | --- |
| ![按住预览](docs/screenshots/hold.png) | ![阻挡位置](docs/screenshots/blocked-path.png) | ![本机识别](docs/screenshots/imported.png) |

## 线稿工坊

1. 在首页打开「线稿工坊」。用手指画线，可以擦除、撤销，也可以选择「小猫示例」或导入一张 PNG / JPG。建议使用浅色背景、轮廓完整的深色简笔画。复杂照片和密集阴影可能无法识别。图片最多 20 MB、2400 万像素。
2. 点击「识别并生成关卡」。应用会提取轮廓和笔画，尝试排列箭头，按游戏规则回放完整清盘顺序，确认至少有两个初始出口。预览中的淡色细节仅作装饰。过于狭窄或开放的笔画可能生成较简单的路线。
3. 可点「换个布局」重新排列，或点左上角画笔修改线稿。生成失败时可以回看上次成功生成的关卡。先点「保存关卡」再退出，最多可保留 12 个。以后从「我的关卡」打开或删除。保存内容为生成的关卡，原照片和编辑历史不会写入存档。
4. 「开始试玩」进入自建模式。试玩不限时、不扣心、不计正式成绩，也不替换正式闯关进度。暂停可以返回工坊。退出试玩后不会保留未完成的自建对局。

| 手绘示例 | 关卡预览 | 自建试玩 |
| --- | --- | --- |
| ![画板](docs/screenshots/sketch.png) | ![识别结果](docs/screenshots/preview.png) | ![试玩](docs/screenshots/custom.png) |

## 版本范围

已包含动物迷踪、流光曲境、高难挑战和经典篇，每篇 12 关。手机版额外开放了锁定经典关卡的自由试玩。首页、选关、暂停、结算和补给针对竖屏重新设计。无尽和同屏协作的对局退出后不续玩。暂未移植跨设备联机、云同步或 iOS 安装包。没有把电脑版的玩家数据导入手机。

## 代码结构

| 路径 | 作用 |
| --- | --- |
| native/game_api.c 和 game_api.h | 原版 C17 规则，关卡校验、箭身阻挡和三连计分 |
| native/bridge.c 和 src/Engine.java | JNI，使用单人房间调用原版移动逻辑，双人轮次由界面层记录 |
| src/Main.java | 本地 WebView、关卡读取、前后台切换、触感反馈、SQLite |
| assets/levels 和 catalog.js | 原版关卡、章节顺序、挑战与轮廓 |
| assets/rules.js | 出口射线、顺序回放、挑战与奖励，另为离线网页提供移动判定 |
| assets/board.js | Canvas 绘制、箭身命中、触屏手势和动画 |
| assets/app.js | 页面、计时、存档、商店、无尽和同屏协作 |
| native/creator 和 assets/engine.js | 电脑版的 C 识别和布局代码，以及预编译的 WebAssembly 模块 |
| assets/sketch.js | 画板、照片、后台生成、预览与关卡管理 |
| assets/type | 原项目的中文字体子集和三份 OFL 授权 |

APK 使用本地打包的 HTML 和 Canvas 界面，通过 Java 与 C 通信。正式计分由 C 返回。无尽棋盘旋转保留箭头序号及阻挡关系。应用在 SQLite 单行中原子替换包含关卡、操作序列、成绩、积分库存的 JSON 快照，恢复时重放已移出的箭头。数据库结构独立于电脑版。网页文件使用 localStorage，按相同规则在 JS 内计算。

## 在 Windows 构建

需要 PowerShell 7、JDK 17、Node.js。首次在新环境运行 tools.ps1 时会从 Google 下载并校验 Android Build Tools 35.0.0、平台 35 和 NDK r28c。已准备好的本机可跳过第一行。构建脚本直接调用 Android 工具，无需安装 Android Studio。

```powershell
pwsh -File ./tools.ps1
pwsh -File ./build.ps1
node preview.cjs
```

产物在 release 目录。build/preview.jks 是本机生成的试玩密钥，未打包进源码。请保留它以便安装同签名更新。分发正式版需要独立保管正式签名。import.cjs 仅用于未来更新关卡目录，需要另行提供原版归档解压路径，正常构建无需执行。

### 可选的识别模块重编译

常规构建已包含 assets/engine.js。修改 native/creator 后，下载 [WASI SDK 20 的系统库](https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-20/wasi-sysroot-20.0.tar.gz)，将 wasi-sysroot 解压到与 android-ndk-r28c 同级的工具目录。先运行 pwsh -File ./creator.ps1，再执行安卓和网页构建。生成在本地 Web Worker 中完成，无需网络或上传原图。

## 测试

- 运行 node tests/logic.cjs 对所有关卡执行三种顺序的清盘、旋转一致性、计时与奖励检查。
- 运行 tests/native.cmd 在 Windows 用本地 JDK 和 MSVC 编译 JNI，核对每次移动结果。默认使用 Visual Studio 18 Community 的 vcvars64.bat。
- 运行 node preview.cjs 后执行 node tests/ui.cjs。需要 Node 可解析 playwright 模块和已安装的 Edge。可用 EDGE_PATH 指定浏览器路径。

- 运行 node tests/workshop.cjs 验证空白图、手绘、示例、图片导入、布局、试玩、保存、重载与删除。

更多结果见 TESTS.md。
