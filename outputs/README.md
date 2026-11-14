# ESP32 暖气按钮附件 · 当前版本 v10

2026-11-13：v10 已上传并通过闪存校验。当前使用 Mac 供电，温度补按模式关闭，实际自动按压锁定。已保存的松开位为1000 μs、按压位为1200 μs；用户只是把整只舵机移离按钮，未拆摆臂或改变轴角，本次沿用这两个位置。

| 功能 | 当前结果 |
| --- | --- |
| 按一下 | 保留；此前 Anker 离开按钮的本地、移动数据各一次完整往返已通过。v10 试运行期间用户另点过一次，日志记录动作后完成且未复位；未单独验收实体返回 |
| 一键最暖 · 按4次 | 本地页面、Blynk 网页按钮、Siri入口已实现；主机检查通过，四次实体往返与暖气档位待验收 |
| Siri 查询室温 | iPhone 点快捷指令和 Siri 语音均由用户确认正常 |
| 低温提醒 | 临时22℃／持续1分钟的真实测试，用户确认收到 Blynk 推送；已恢复18℃／10分钟 |
| 温度补按规则 | 可设置温度、持续时间、1–4次及间隔；真实温度试运行已记下一次计划，触发时PWM关闭 |
| 实际自动补按 | 当前构建锁定，等供电与带载验收后再开放；目前不能据此维持实际暖气温度 |

当前默认参数已由用户保存，并经串口确认：提醒18℃／10分钟；补按18℃／5分钟／4次／最短间隔30分钟；模式关闭。提醒独立于补按模式，仍正常工作。推送每小时最多一次，补按30分钟间隔不会缩短推送限频。

## 使用说明

- [Siri 使用与验收](docs/Siri使用与验收.md)：四条正式口令、查询结果和凭据处理。
- [温度规则与验收](docs/温度规则与验收.md)：设置方式、试运行、恢复默认与实际控制边界。
- [四次连按功能说明](docs/四次连按功能说明.md)：四次动作、取消规则、后续空载与带载验收。
- [Blynk 与 Siri 通道](docs/Blynk与Siri操作.md)：云端通道、回执及提醒。
- [实现与测试边界](docs/实现与测试边界.md)：主机、手机、设备和未验收内容的区别。
- [本地校准与验收](docs/本地校准与验收.md)、[Mac供电欠压实测](docs/Mac供电欠压实测.md)：硬件及历史故障证据。

本地页面：手机连接 ESP32-Servo 后访问 http://192.168.4.1/ 。温度设置位于“温度提醒与补按试运行”。目前先保持关闭，不重复在 Mac 上做动作试验。

## 保留版本

| 目录 | 用途 |
| --- | --- |
| `firmware/09_Bench_Servo` | 早期自由定位副本，维护参考 |
| `firmware/10_Button_Controller` | v7：已验收的空载单次版本，保留回退 |
| `firmware/11_Batch_Controller` | v8：四次连按开发版本，保留 |
| `firmware/12_Voice_Controller` | v9：语音控制版本，曾上传，保留 |
| `firmware/13_Temperature_Controller` | v10：当前设备版本，含温度设置与试运行 |

2026-11-14连接GitHub前，v7–v10先按原始SHA256核对并完整备份至本机忽略目录。仓库版本随后把源码中的热点密码提取到忽略的`ap_secrets.h`，仅提交示例；控制逻辑保持原样。旧清单对应历史构建，新清单见[源码清单说明](evidence/SOURCE_MANIFESTS.md)。原参考项目未修改。真实网络与设备凭据仅在本机已忽略的0600私有头文件中；不要分享整个固件目录。公开快捷指令模板使用占位符，不包含设备令牌；本人已配置的“暖气语音入口”含控制凭据，不要导出分享。

## 验证及维护

v10 主机检查、ESP32编译、上传校验均通过：[主机结果](evidence/host-tests-v10.txt)、[编译](evidence/compile-v10.txt)、[上传](evidence/upload-v10.txt)、[现场验收摘要](evidence/v10-runtime-result.json)。原生快捷指令四种离线场景均通过，真实温度查询和 iPhone 观察另行记录；离线结果不代表真实按压成功。

在本独立工作区根目录，仅做离线检查：

```sh
python3 outputs/firmware/13_Temperature_Controller/tests/run_checks.py
```

只编译、不上传：

```sh
"/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli" compile --fqbn esp32:esp32:esp32 --libraries outputs/firmware/.dependencies --build-path work/build-v10 outputs/firmware/13_Temperature_Controller
```

板型 `esp32:esp32:esp32`，core3.3.12；依赖 Blynk1.4.0、OneWire2.3.8、DallasTemperature4.0.5 已保存。上传由唯一串口操作者执行。需要回退时选择保留的v7，不擦除NVS。重启不会自动补做或回位，掉电时无法保证机械释放。

供电线到位后，先在 Anker 单USB整板供电下验收离开按钮的四次往返，再验收暖气带载；确认实际档位与返回后，另行开放自动补按。单个向上按钮缺少降低档位和暖气状态反馈，不能承诺精确双向恒温。

历史记录：[v7/v8阶段交付原文](docs/历史-v7-v8交付记录.md)。历史结论仅对应当时版本和测试条件。
