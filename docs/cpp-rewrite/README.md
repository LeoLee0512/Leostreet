# 狮子街传说：C/C++ 游戏引擎准备

本分支开始做引擎，不替换现有网页版和 Windows 桌面版。`main` 上的 TypeScript 游戏仍是能玩的版本。建模、文案和界面留在原地。

## 范围

不把整个软件改写成 C/C++。

留下的是内容和制作流程：

- `blender/world_map.py` 和它导出的世界模型、省份贴图。地图继续在 Blender 里改，不在引擎里重建几何。
- 肖像、图标和已经画好的界面素材。
- 危机文案、电话、国策说明、事件正文、中英词条。这些继续当数据维护，不手抄进 C++。
- 现有网页界面和 Windows 桌面壳，在引擎与现在的对局结果对齐之前继续负责显示和安装。

改用 C/C++ 的是游戏引擎，也就是决定一局怎么往前走的那一层：

- 剧情的一步、倒计时、产业、民生和胜负。
- 沙盒的每一周、六国宏观、国策、事件和玩家操作。
- 该局自己的随机数。同一种子必须走出同一局。
- 引擎读入的存档格式，以及坏档时拒绝开局。

登录、排行榜、预览桥不进引擎。第一版仍然是离线单机。

## 必须原样守住的合同

- 玩家只扮演央行行长。沙盒是一国任期或无尽执政；剧情是按难度解锁的历史危机阶梯。
- 可玩世界全部架空。真实人名、国家和机构只出现在史实档案里。
- 免责声明原文不得缩短、隐藏或改成可关闭。原文在 `src/lib/disclaimer.ts`。画面底部、战报末尾、安装包复制文件之前，这三处都还在现在的壳里，引擎不负责画这句话，但战报文本如果改由引擎生成，末尾必须带上原文。
- 默认中文，可切英文。词条仍由现有文案维护，引擎只接收已经选好的语言或稳定的文案编号。
- 可以离线玩完，没有付费内容。
- 肖像继续使用大都会艺术博物馆公有领域藏品，并保留画家与年份。游戏内不写画中人真名。

时钟规则已经在现在的版本里修过，引擎要按同样的规则做，不要退回去：

- 窗口或页面不在前台时，沙盒任期和剧情倒计时都不按离开的墙钟快进。
- 继续一局未完成的剧情时，补时有上限，不能一次模拟几小时。
- 汇率干预限制在指数 20 到 250。
- 荣誉时长只记玩家看得到游戏的时间。荣誉统计可以留在壳里，不放进经济公式。

## 现在的程序怎么拆

| 现在 | 职责 | 这次怎么对待 |
|---|---|---|
| `src/lib/story/engine.ts`、`realtime.ts`、`economy.ts`、`civic.ts`、`mission.ts` | 剧情推演 | 引擎第一批。现有测试就是规格 |
| `src/lib/sandbox/sim.ts`、`countries.ts`、`focus.ts`、`events/` 里的数值和触发 | 沙盒每周模拟 | 引擎第二块，和剧情库分开 |
| `src/lib/story/crises/`、`scenarios.ts`、`calls.ts`、`lengths.ts`、事件正文 | 可编辑内容 | 留下。以后导出给引擎读，不改写成 C++ 源码 |
| `blender/`、`src/lib/world/world.data.ts`、`src/assets/world/`、肖像 | 建模和美术 | 留下。Blender 仍是地图的来源 |
| `src/components/`、`desktop/` | 界面、三维显示、安装包 | 留下，直到引擎结果与现版本对齐 |
| `src/lib/story/store.ts`、`sandbox/store.ts` | 把模拟接到界面和本地存档 | 壳继续持有界面状态；推进一局的计算改调引擎 |
| `src/lib/auth/`、`migrations/` | 平台登录和已删除的排行榜 | 不进入引擎 |

本机存档键今天由网页壳写入：

- `leo-street-profile-v1`
- `leo-street-settings-v1`
- `leo-street-lang`
- `leo-street-tutorial-v1`
- `leo-street-story-v1`
- `leo-street-active-story-v1`
- `leo-street-sandbox-v1`
- `leo-street-collection-v1`
- `leo-street-honor-v1`
- `leo-street-login-v1`（本地演示，不必做成账号）

桌面版这些键放在 `%LOCALAPPDATA%\LeoStreetLegend\WebView2`。

## 已经定下的接法

这些选择按「引擎先对齐，壳和建模不动」定下来：

1. **调用方式。** 引擎是 C++20 静态库，对外是 `native/include/leostreet/engine.h` 里的 C 接口。现在不接 Node，也不另起进程。界面以后按这个头文件调用。
2. **内容格式。** 危机、国策、事件和省份以后用带版本号的 JSON。地图几何继续用 Blender 导出的模型，不进这份数据。
3. **存档。** 这一版引擎只在内存里推进一局。文件仍由现在的壳写。旧的 WebView2 存档先不读。
4. **系统。** 库本身不用窗口和系统接口，CMake 在 Linux 和 Windows 上都能编。这里已经用 g++ 编过并跑过测试。

库放在 `native/`，与 `src/`、`blender/` 并列。它没有窗口，不打开 Blender，不加载字体。

现在库里已经和 TypeScript 对上的部分：

- 剧情和沙盒共用的随机数，以及剧情抽数的下一次状态。
- 沙盒隐藏页面时不补时、剧情继续时最多补 15 分钟、抛售干预的汇率下限。
- 狮子国、种子 1 的前三周。第四周会用到事件目录，事件正文仍留在 TypeScript 里，所以第四周调用会拒绝，而不是给出一个对不上的结果。

编译和测试：

```text
cmake -S native -B native/build
cmake --build native/build
ctest --test-dir native/build --output-on-failure
```

对照测试仍以这些文件为准：`story.test.ts`、`economy.test.ts`、`realtime.test.ts`、`cabinet.test.ts`、`civic.test.ts`、`sandbox.test.ts`、`world.test.ts`、`disclaimer.test.ts`。同一组输入在两边不一致，就不能拆掉现在的 `src/lib` 公式。

## 接下来的顺序

1. 随机数和沙盒前三周已经对齐。接下来补第四周起的事件，再补剧情的一步。数值仍以 TypeScript 测试为准。
2. 从现有文案和 Blender 生成物导出引擎要读的数据。不改 `blender/world_map.py` 的工作方式。
3. 让现在的界面在一场教学和沙盒的一周里改调引擎，画面仍是现在这套。
4. 对齐之后，再让引擎接管存档文件，并决定 TypeScript 里的同一套公式还留不留。

## 明确不放进引擎的东西

- Blender 工程、模型导出和肖像处理。
- 羊皮纸界面、three.js 场景、安装包脚本。
- Grok 登录、预览桥、OAuth 和排行榜。
- 已删除的对战、练习场和支付。
- 在引擎里直接访问网络。

## 还没进引擎的部分

- 第四周及以后的沙盒事件。
- 剧情的 `stepDay`。随机数已经对齐，公式还没有搬。
- 把网页界面改成调用这个库。

这三件都仍在这条分支上做，不另起一套全栈工程。
