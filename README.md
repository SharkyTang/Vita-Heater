# Vita Heater

用 ESP32、舵机和 DS18B20 温度传感器，为现有暖气的实体按钮增加手机控制、Siri、低温提醒和自动补按。舵机模拟手指按动向上按钮，不改动暖气内部电路。

当前安装版本：**v16 · `19_UI_Controller-20261116-v16`**（2026-11-16）。本版iPhone三页、单次/四次动作及即时开关已由用户验收；Siri沿用此前已验收入口，本轮未重新做Siri验收。设备使用Anker长USB线供电，舵机已固定使用。

## v16 三页界面与温度曲线

按选定参考图重做首页／设置／高级：支持默认中英双语、纯中文/英文、跟随系统或手动深浅色。首页开关立即保存模式，数字参数保持共享草稿并手动保存。校准、动作回执与跨页取消保留。

新增设备RAM中24小时温度历史，每分钟均值、缺测断线，关闭网页也继续记录；重启清空并从真实数据重新累计。用户已在Anker供电的iPhone上确认三页、单次/四次及开关正常。完整24小时实机时长尚未积满。[界面与验收](outputs/docs/三页界面与温度曲线验收.md) · [视觉核对](design-qa.md)

三页预览使用浏览器演示数据，**不代表设备当前温度**；设备页面只展示真实采样。

| 首页 | 设置 | 高级 |
| --- | --- | --- |
| ![v16首页演示](outputs/evidence/ui-v16/home-final.jpg) | ![v16设置演示](outputs/evidence/ui-v16/settings-final.jpg) | ![v16高级演示，可继续下滑](outputs/evidence/ui-v16/advanced-final.jpg) |

高级页保留完整校准保存流程，可继续下滑查看全部基础参数。

## v15 历史修复：低温循环补按

修复低温自动补按只能触发一批的问题。旧规则要求温度先回升到阈值＋1℃才能解锁；现在每次最短间隔结束后，都会重新累计完整的连续低温时间，持续偏低或再次降温均可触发下一批。

Anker 现场使用临时 **22℃／1分钟／4次／间隔10分钟** 连续验收两批：用户确认两批均完整往返并松开按钮，两个独立自动请求在同一启动会话内均完成4/4，触发间隔约11分钟。验收后已恢复并保存 **19℃／1分钟／4次／间隔10分钟，实际补按开启**；提醒保持19.2℃／1分钟。[修复与验收记录](outputs/docs/低温循环补按修复与验收.md)

## 已实现的功能

| 功能 | 当前行为与验证 |
| --- | --- |
| 三页界面 | 默认双语、语言/主题切换、即时模式开关；浏览器核对和iPhone现场验收通过 |
| 24小时曲线 | 设备每分钟记录、缺测留空、重启清空；实机已开始采集，未等待完整24小时 |
| 按一下 | 按下、退回并停止 PWM；本地页面和 Blynk 均可操作，安装带载验收通过 |
| 一键最暖 | 重复四次完整的“按下→退回”，轮间停 PWM 2 秒；空载 4/4 回执和用户安装带载验收通过 |
| Siri | 查询室温、暖气按一下、暖气最暖、暖气停止本次动作；iPhone 查询和用户动作验收通过 |
| 低温通知 | 可单独设置阈值与持续时间，通过 Blynk 推送；真实低温提醒测试已收到通知 |
| 自动补按 | 可设置温度、持续时间、1–4 次及最短间隔；间隔后重新完整检测低温，可重复触发 |
| 断电恢复 | 恢复最后成功保存的补按模式和参数；实际断电测试确认自动恢复开启，没有开机立即按动 |
| 10 分钟间隔 | 正常最短间隔和未知历史的启动保护均支持 10 分钟；v14 已上传并验证旧记录按新间隔重算 |

既有验收分别记录在各自版本：v11/v13 的自动四次、v12 的实际断电恢复、v14 的旧记录间隔重算。v15 保留这些功能及旧版源码，新增持续低温下连续多批的主程序模拟与现场验收。

[安装验收](outputs/docs/安装带载验收-20261116.md) · [实际自动补按](outputs/docs/低温自动补按升级与验收.md) · [断电恢复](outputs/docs/断电自动恢复补按.md) · [v14 验证](outputs/evidence/v14-runtime-result.json)

## 当前设备设置

以下为 2026-11-16 最后一次保存并确认的个人设备设置，不是新设备的出厂默认值。

| 参数 | 当前值 |
| --- | --- |
| 补按模式 | 实际补按，已保存，重启自动恢复 |
| 补按条件 | 严格低于 **19℃**，连续 **1 分钟** |
| 每批动作 | **4 次**完整往返 |
| 两批补按最短间隔 | **10 分钟** |
| 重复补按 | 间隔结束后重新累计完整低温时间；无需先回升到 20℃ |
| 低温提醒 | 严格低于 **19.2℃**，连续 **1 分钟**；推送每小时最多一次 |
| 保存位置 | 松开 **1000 μs**／按下 **1200 μs**，仅适用于当前机构 |

温度、时间和次数在设置或高级页修改，点击保存后生效。自动开关和关闭／试运行／实际补按选择会立即保存模式，使用设备已保存的数字参数。试运行只记录计划，不驱动舵机。提醒独立于补按模式，关闭补按仍可提醒。全新未配置的 v16 默认提醒为 18℃／10 分钟、补按为 18℃／5 分钟／4 次／10 分钟，模式关闭。

**低温会重复补按，每次都遵守间隔和完整持续时间。** 按当前正式参数：低于 19℃连续 1 分钟后按 4 次；随后等待 10 分钟，再重新观察低温满 1 分钟，仍低于 19℃就再按 4 次。温度不需要先回升到 20℃。无效、过期或回到阈值及以上的读数会中断连续计时；等待期间的数据不会提前计入。取消只结束本次动作，要持续停用请选择关闭并保存。

重启时，有可靠记录和时间就按“当前保存间隔减去距上次补按尝试的时间”计算；历史或时间不可信则从本次启动保护 10 分钟。例如上次尝试距今 5 分钟，再等 5 分钟；已超过 10 分钟则不额外等这段间隔。间隔在动作准入前记账，之后取消也可能消耗本轮间隔。重启不续做旧批次，也不借用重启前的低温计时。[重复补按规则](outputs/docs/低温循环补按修复与验收.md) · [10 分钟间隔与兼容说明](outputs/docs/有效记录与重启保护均为10分钟.md)

## 使用入口

手机连接设备的 `ESP32-Servo` Wi-Fi，访问 `http://192.168.4.1/`。页面通过底部导航提供首页、设置和高级三页，包含真实曲线、按压、取消、校准及温度设置。动作接口只接受设备自身 AP 上的请求；远程控制使用 Blynk。

Blynk 主要通道如下，网页和手机 App 的控件布局分别配置：

| 通道 | 用途 |
| --- | --- |
| V1 | 单次按压，Integer 0–1，瞬时按钮，默认 0 |
| V2 | 最近有效温度，Double |
| V3 | 动作、测温和补按状态，String |
| V4 | 语音控制会话 |
| V5 | 带请求身份与有效期的语音命令 |
| V6 | 动作回执 |
| V7 | 测量 UTC 时间 |
| V8 | 四次连按，Integer 0–1，瞬时 Push 按钮，默认 0 |

V1、V5、V8 不恢复重连前的历史控制值。低温事件代码为 `low_temperature`，配置 Device Owner 推送及 1 小时限频。[Blynk 与 Siri 配置](outputs/docs/Blynk与Siri操作.md)

`outputs/shortcuts/` 保存五份无真实令牌的 Apple 签名模板：共用“暖气语音入口”，以及“查询室温”“暖气按一下”“暖气最暖”“暖气停止本次动作”。先导入共用入口，在自己的私有副本填入设备令牌，再导入四个口令。已配置的本人设备无需重复导入，含令牌的个人副本不要导出分享。

可说“运行快捷指令查询室温”。查询返回最近上报温度和测量年龄，超过 3 分钟不作为有效室温；正常云端约 2 分钟更新。动作发送一次后查询匹配回执，不自动重发。[Siri 使用与验收](outputs/docs/Siri使用与验收.md)

## 硬件与接线

当前原型使用 ESP32 开发板、PM20S 20kg 舵机和三线 DS18B20 温度模块。

| 模块 | 接口 |
| --- | --- |
| 舵机信号 | GPIO25 |
| 舵机供电 | 板端独立 5V 电源针与 GND，信号地共地 |
| 温度模块数据 | GPIO26 |
| 温度模块供电 | 3.3V 与 GND |
| 整板供电 | Anker 单根 USB 长线 |

以模块端子的标识为准，不能单凭线色接线。1000／1200 μs 是当前安装位置，固件含此项目的一次性位置导入，其他机构须自行校准；改变摆臂或安装几何后也需重新检查。[本地校准](outputs/docs/本地校准与验收.md)

Mac 带载测试曾记录到欠压复位，未测得电压，也未确定全部历史故障的单一根因；Anker 下已完成用户安装验收。[历史供电记录](outputs/docs/Mac供电欠压实测.md) · [四次空载排查](outputs/docs/四次连按排查与空载验收-20261114.md)

## 从仓库开始

```sh
git clone https://github.com/SharkyTang/Vita-Heater.git
cd Vita-Heater
```

离线检查需要 Python 3、Node.js 和支持 C++17 的 `c++` 编译器。ESP32 编译使用 Arduino CLI，已验证板型为 `esp32:esp32:esp32`，Espressif core **3.3.12**。固定依赖保存在 `outputs/firmware/.dependencies/`：Blynk **1.4.0**、OneWire **2.3.8**、DallasTemperature **4.0.5**，各库保留原许可证。

### 离线检查

不需要真实凭据，不连接串口或发送云端动作：

```sh
python3 outputs/firmware/19_UI_Controller/tests/run_checks.py
```

覆盖单次与批次控制、语音请求、测温、温度规则、模式持久化、旧记录与 10 分钟间隔、主程序设置流程、云缓冲及嵌入网页。[v16 主机结果](outputs/evidence/host-tests-v16.txt) · [v16 编译结果](outputs/evidence/compile-v16.txt) · [v16 上传校验](outputs/evidence/upload-v16.txt)

### 配置与编译

在当前固件目录创建本机私有头文件，并分别填入自己的 AP 密码、联网 Wi-Fi 和 Blynk 设备信息：

```sh
cp outputs/firmware/19_UI_Controller/ap_secrets.example.h outputs/firmware/19_UI_Controller/ap_secrets.h
cp outputs/firmware/19_UI_Controller/network_secrets.example.h outputs/firmware/19_UI_Controller/network_secrets.h
cp outputs/firmware/19_UI_Controller/blynk_secrets.example.h outputs/firmware/19_UI_Controller/blynk_secrets.h
```

AP 密码须为 8–63 字节。真实配置由 `.gitignore` 排除，不要填进示例文件、README 或截图。构建产物也可能含凭据，应留在忽略的 `work/` 中。

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.3.12 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
python3 outputs/firmware/19_UI_Controller/tools/build_ui.py
arduino-cli compile --fqbn esp32:esp32:esp32 --libraries outputs/firmware/.dependencies --build-path work/build-v16 outputs/firmware/19_UI_Controller
```

macOS 安装 Arduino IDE 后，也可使用它内置的 Arduino CLI。上传前先保存补按关闭，等待动作结束；根据 `arduino-cli board list` 确认实际 ESP32 端口，不用其他电脑的历史端口名。当前模式会跨重启恢复，使用 Mac 调试时应保持补按关闭，恢复 Anker 供电后再按需启用。

```sh
arduino-cli upload --fqbn esp32:esp32:esp32 --port /dev/cu.YOUR_ESP32_PORT --input-dir work/build-v16 outputs/firmware/19_UI_Controller
```

## 版本与文档

| 目录 | 版本与用途 |
| --- | --- |
| `outputs/firmware/19_UI_Controller/` | **v16 当前版**：三页界面、离线素材、即时模式开关与RAM温度历史 |
| `outputs/firmware/18_Repeat_Boost/` | v15：冷却后完整检测低温，可反复自动补按，无需回升 1℃ |
| `outputs/firmware/17_Interval_10Min/` | v14：正常及恢复间隔支持 10 分钟，旧记录按当前保存值重算；仍为每轮低温一次 |
| `outputs/firmware/16_Resume_10Min/` | v13：未知历史启动保护 10 分钟，正常间隔仍至少 30 分钟 |
| `outputs/firmware/15_Auto_Resume/` | v12：保存并恢复模式，启动保护 30 分钟 |
| `outputs/firmware/14_Temperature_Auto/` | v11：开放实际自动补按，启动模式关闭 |
| `outputs/firmware/13_Temperature_Controller/` | v10：温度提醒与试运行，实际补按锁定 |
| `outputs/firmware/12_Voice_Controller/` | v9：Siri 入口 |
| `outputs/firmware/11_Batch_Controller/` | v8：四次连按 |
| `outputs/firmware/10_Button_Controller/` | v7：单次按压 |
| `outputs/firmware/09_Bench_Servo/` | 早期自由定位参考 |

所有旧版本保留。v13 及更早的温度版本不接受 10 分钟正常间隔，回退后须核对并保存对应版本支持的参数，不能直接假设行为相同。真实私有头文件不进入 Git；历史构建清单和后续发布清单的范围见[校验清单说明](outputs/evidence/SOURCE_MANIFESTS.md)。

- [交付与证据索引](outputs/README.md)
- [四次连按说明](outputs/docs/四次连按功能说明.md)
- [温度规则与验收](outputs/docs/温度规则与验收.md)
- [10 分钟规则](outputs/docs/有效记录与重启保护均为10分钟.md)
- [实现与测试边界](outputs/docs/实现与测试边界.md)
- [快捷指令生成源和离线工具](tools/shortcuts/README.md)

## 使用边界

单个向上按钮没有自动降档、开关状态或暖气档位反馈，自动补按不能承诺精确双向恒温。“最暖”是四次按压口令；“流程完成”表示软件完成了动作步骤，不证明暖气达到最高档。断电无法保证机械退回，重启也不会续做旧动作或自动回位。长期供电、传感器放置与测温精度、动作中断网及意外掉电仍需独立观察，保留暖气本身的保护功能。
