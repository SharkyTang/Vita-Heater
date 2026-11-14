# Vita Heater

用 ESP32、舵机和温度传感器，为现有暖气的实体按钮增加手机控制、Siri 入口和低温提醒。

舵机模拟手指按动暖气的向上按钮，不改动暖气内部电路。当前执行器只能请求升档，没有降档执行器或暖气档位反馈，因此温度功能属于低温补按规则，不能承诺精确双向恒温。

## 当前进度

截至 2026-11-14，最近确认的设备版本为 11月13日安装的 **v10**。已验收的具体功能见下表；当前阶段使用 Mac 做软件调试，实际自动补按在固件中锁定，页面只开放“关闭”和“试运行”。

本次仓库整理将原有AP口令拆分到本机私有配置，控制逻辑保持不变。仓库源码与旧闪存构建输入不再逐字相同；本次发布不重新上传设备。历史SHA256清单对应11月13日原始构建，新发布清单另行记录，见[校验清单说明](outputs/evidence/SOURCE_MANIFESTS.md)。

| 功能 | 实现与验收状态 |
| --- | --- |
| 本地“按一下” | 已实现；此前 Anker 供电、舵机离开按钮时，本地页面和手机移动数据各完成一次往返 |
| 一键最暖 · 按4次 | 本地页面、Blynk 网页按钮和 Siri 入口已实现；实体四次往返及暖气档位待验收 |
| Siri 查询室温 | iPhone 点击快捷指令和 Siri 语音调用均已确认正常 |
| Siri 单次／四次／取消 | 已安装，Apple 原生离线场景通过；真实语音动作待验收 |
| 低温手机提醒 | 临时22℃／持续1分钟条件下，已确认收到 Blynk 推送；之后恢复默认设置 |
| 温度补按试运行 | 实际测温满足条件后记录了一次计划，触发样本中 PWM 关闭 |
| 实际自动补按 | 当前不可用，等待供电与暖气带载验收后再开放 |

“流程完成”表示软件完成了按压、返回与停止 PWM 的步骤，不证明暖气识别了按键或已达到最高档。重启不会续做旧请求或自动回位，掉电也无法保证机械返回。

## 组成与接线

当前原型使用 ESP32 开发板、PM20S 20kg 舵机和三线 DS18B20 温度模块。

| 模块 | 接口 |
| --- | --- |
| 舵机信号 | GPIO25 |
| 舵机供电 | 板端独立5V与GND，信号地共地 |
| 温度模块数据 | GPIO26 |
| 温度模块供电 | 3.3V与GND |

以模块端子标识为准，不能单凭线色确定功能。当前实际接线与机械说明见[本地校准与验收](outputs/docs/本地校准与验收.md)。

本人的既有机构确认了 **1000 μs松开／1200 μs按下**，固件含该项目的一次性位置导入。它们不是其他舵机或支架的通用校准值。当前只是把整只舵机移离暖气，未改变摆臂与轴的关系；若改变安装几何，应重新做两点校准。

Mac 带载试验曾记录到欠压复位。更长供电线到位后，下一步是 Anker 整板单USB供电的四次空载测试，再做暖气带载测试；目前不重复诱发该故障。[历史供电记录](outputs/docs/Mac供电欠压实测.md)

## 本地页面与默认规则

手机连接设备的 `ESP32-Servo` Wi-Fi 后，打开 `http://192.168.4.1/`。页面提供单次、四次、取消退回、安装位置校准及“温度提醒与补按试运行”。动作接口只接受设备自身AP上的请求，远程控制通过 Blynk。

当前已恢复并经设备确认的默认值：

| 参数 | 默认值 |
| --- | --- |
| 低温提醒 | 严格低于18℃，连续10分钟 |
| 补按条件 | 严格低于18℃，连续5分钟 |
| 每次计划 | 4次 |
| 补按最短间隔 | 30分钟 |
| 补按模式 | 关闭 |

提醒独立于补按模式，关闭补按仍可提醒；手机推送每小时最多一次。试运行只记录计划、不驱动舵机。每轮低温最多提出一次补按计划，升至补按阈值＋1℃后才重新观察，并继续遵守间隔。无效或过期测温打断连续计时。重启保留数字参数，但补按模式恢复关闭。

## 从仓库开始

```sh
git clone https://github.com/SharkyTang/Vita-Heater.git
cd Vita-Heater
```

离线测试需要 Python 3、Node.js 和支持 C++17 的 `c++` 编译器。ESP32 编译需要 Arduino CLI；当前通过验证的板型为 `esp32:esp32:esp32`，Espressif core **3.3.12**。

仓库在 `outputs/firmware/.dependencies/` 保存了使用中的 Blynk1.4.0、OneWire2.3.8、DallasTemperature4.0.5，保留各库原有许可证。无需使用 `work/` 中的本机临时构建产物。

### 配置个人设备

在当前固件目录创建本机私有配置：

```sh
cp outputs/firmware/13_Temperature_Controller/ap_secrets.example.h outputs/firmware/13_Temperature_Controller/ap_secrets.h
cp outputs/firmware/13_Temperature_Controller/network_secrets.example.h outputs/firmware/13_Temperature_Controller/network_secrets.h
cp outputs/firmware/13_Temperature_Controller/blynk_secrets.example.h outputs/firmware/13_Temperature_Controller/blynk_secrets.h
```

在 `ap_secrets.h` 为设备热点设置自己的8–63字节密码；在 `network_secrets.h` 填自己的 Wi-Fi 名称与密码；在 `blynk_secrets.h` 填自己的 Blynk Template ID、名称和设备令牌。真实配置已被 `.gitignore` 排除，不要把凭据填进示例文件、README 或截图。

Blynk 的主要通道：

| 通道 | 用途 |
| --- | --- |
| V1 | 人工单次按压，Integer0–1，默认0 |
| V2 | 最近有效温度，Double |
| V3 | 动作、温度有效性与补按状态，String |
| V4–V7 | 语音会话、请求、回执和测量时间，内部用途 |
| V8 | 人工四次按压，Integer0–1，默认0，瞬时Push按钮 |

V1、V5、V8关闭重连恢复历史值。低温事件代码为 `low_temperature`，启用 Device Owner 推送，平台限频1小时。手机 App 和网页的控件布局分别配置。[完整通道说明](outputs/docs/Blynk与Siri操作.md)

### 离线测试

在仓库根目录运行，不连接串口、不发送设备动作或云请求，也不需要真实凭据：

```sh
python3 outputs/firmware/13_Temperature_Controller/tests/run_checks.py
```

测试覆盖控制状态机、1–4次批次、请求身份与有效期、温度规则、持久化读写、实际固件函数模拟、云缓冲和嵌入网页行为。见[仓库源码复查](outputs/evidence/publication-host-tests-20261114.txt)及[历史v10主机结果](outputs/evidence/host-tests-v10.txt)。主机测试不能替代电源、实体机械或暖气验收。

### 编译

先安装已验证版本的ESP32 core，然后只编译当前固件：

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.3.12 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli compile --fqbn esp32:esp32:esp32 --libraries outputs/firmware/.dependencies --build-path work/build-v10 outputs/firmware/13_Temperature_Controller
```

macOS 如安装的是 Arduino IDE，可以使用其内置 CLI 路径替代 `arduino-cli`。上传前先让舵机离开按钮，再根据 `arduino-cli board list` 选择实际 ESP32 端口；本机曾使用的端口名不能直接当作其他电脑的端口。

```sh
arduino-cli upload --fqbn esp32:esp32:esp32 --port /dev/cu.YOUR_ESP32_PORT --input-dir work/build-v10 outputs/firmware/13_Temperature_Controller
```

当前自动补按锁定是开发阶段的有意边界，不应通过改页面或直接切换编译标志来代替供电、四次空载和暖气带载验收。

## Siri 快捷指令

`outputs/shortcuts/` 保存5份无真实令牌的 Apple 签名模板：一个共用“暖气语音入口”加四个正式口令：

- 查询室温
- 暖气按一下
- 暖气最暖
- 暖气停止本次动作

先导入共用入口，在自己的私有副本填入设备令牌，再导入四个口令。已经正常配置的本人设备无需重复导入。填入令牌后的副本不要导出、公开分享或重新交给签名服务。

可以说“运行快捷指令查询室温”。返回值明确表示最近上报温度和测量年龄，超过3分钟不当作有效室温；云端正常约2分钟更新。动作请求只发送一次，随后查询与本次身份匹配的回执，不自动重发。[Siri使用与验收](outputs/docs/Siri使用与验收.md)

## 目录与保留版本

```text
outputs/
  firmware/
    09_Bench_Servo/             早期自由定位参考
    10_Button_Controller/       v7：单次版本，保留回退
    11_Batch_Controller/        v8：四次连按开发版本
    12_Voice_Controller/        v9：语音版本
    13_Temperature_Controller/  v10：当前版本
    .dependencies/             固定版本依赖
  shortcuts/                   无令牌签名模板
  docs/                        操作、校准与证据边界
  evidence/                    历史构建、测试和现场观察
work/                          本机临时文件，不提交
```

快捷指令生成源和离线测试工具另保存在[tools/shortcuts](tools/shortcuts/README.md)，生成产物写入忽略的`work/shortcuts/`，不会覆盖本人已配置入口。

源码、测试、版本与验收记录一同保留；历史阶段文档仅对应当时条件。[完整交付说明](outputs/README.md) · [四次连按](outputs/docs/四次连按功能说明.md) · [温度规则与验收](outputs/docs/温度规则与验收.md) · [实现与测试边界](outputs/docs/实现与测试边界.md)

## 后续同步

本地项目的`origin`固定指向本仓库，`main`跟踪`origin/main`。以后在这个项目目录提交新进度后，用`git push`同步；连接会保留，修改文件本身不会自动上传。

```sh
git status
git add README.md outputs tools .gitignore .gitattributes
git commit -m "Describe the progress in this update"
git push
```

私有配置、构建产物和本机诊断由忽略规则保护，提交前仍应查看`git status`确认范围。

## 下一步

供电线到位后，依次验收四次空载、暖气带载、Siri真实单次／四次／取消，再决定开放实际自动补按。长期供电、动作中断网返回和断电机械状态仍需独立检查。
