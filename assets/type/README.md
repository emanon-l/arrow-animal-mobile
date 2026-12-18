# 客户端字体

这些字体是为《借过一下》制作的静态子集，使用 SIL Open Font License 1.1。应用只在进程内加载，退出时释放。字体与三份授权文本按 CMake 列表的顺序写入 EXE 的 RCDATA 资源 600 至 606。调整顺序时需同步更新 paint.c 中的字体族列表。

- Reed.ttf 和 ReedStrong.ttf 来自 [Noto Sans SC](https://github.com/google/fonts/tree/main/ofl/notosanssc) 的可变字体 NotoSansSC-VF.ttf，分别取字重 510、685。用于正文、按钮和状态。见 [notosanssc-OFL.txt](notosanssc-OFL.txt)。
- Mallow.ttf 来自 [ZCOOL KuaiLe](https://github.com/google/fonts/tree/main/ofl/zcoolkuaile) 的 ZCOOLKuaiLe-Regular.ttf。用于较大的中文标题。见 [zcoolkuaile-OFL.txt](zcoolkuaile-OFL.txt)。
- Dew.ttf 来自 [Nunito](https://github.com/google/fonts/tree/main/ofl/nunito) 的 Nunito[wght].ttf，取字重 800。用于分数、计时和进度。见 [nunito-OFL.txt](nunito-OFL.txt)。

## 增补界面文字

1. 修改关卡名、说明或提示后，核对新字符是否已包含在对应子集。用 FontTools 读取字体的 getBestCmap() 即可取得码位。标题中遇到手写体缺少的方向符号时，整行改用 ReedStrong。
2. 需要补字时，从原字体提取已有子集和新增文本的码位并集。用 FontTools subset 保留字形提示和 kern、ccmp、locl，按上述字重实例化可变字体。保留原版权与许可，使用 JGYX 加文件名主体作为新的字体族名，四份分别作为独立的 Regular 字体加载，无需合成粗体。
3. 重新构建并运行 CTest。desktop_integration 检查四个字体族是否成功加载，错误码 99 表示资源异常。再用 --preview 核对新文本、长标题和小窗口显示。构建与运行游戏均不依赖 FontTools。
