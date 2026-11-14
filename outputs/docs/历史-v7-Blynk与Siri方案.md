# Blynk、Siri 与低温提醒

> 当前更新：用户确认1000/1200已由v7保存，本次仅整体移开舵机、摆臂角度未改，不要求重校准。Anker离按钮条件下，本地页一次与手机移动数据Blynk V1一次均有完整往返和匹配completed回执。Siri安装和真实手机push收到仍待验收，暖气带载及长期可靠性仍未验证。


目前固件与原有 Blynk 设备复用同一份本机配置。实际机械动作必须先完成本地校准；不要通过云端尝试绕过校准。iPhone 快捷指令安装、手机移动数据按压、实际 push 收到，均需要本人验收。

## 已配置的通道

| 通道 | 类型 | 用途 |
|---|---|---|
| V0 | Integer 0..1，默认0 | 保留 LED |
| V1 | Integer 0..1，默认0 | 人工按一下；固件接收后复位0，不恢复历史值 |
| V2 | Double -55..125，无默认温度 | 最近有效温度；云端正常约2分钟更新；3分钟无更新显示空白 |
| V3 | String | 用户可读动作／温度有效性／测量年龄 |
| V4 | String | 当前 Siri 会话；每次设备重启或云连接变化都会更换 |
| V5 | String | Siri 内部请求；不放主页面，禁止同步历史值 |
| V6 | String | 最近一条内部回执；不放主页面 |
| V7 | String | 最近有效测量的 UTC 秒，故障为 invalid；不放主页面 |

V1、V5 的“Sync with latest server value on reconnect”保持关闭；固件没有 syncAll/syncVirtual。Blynk 官方说明同步会重新调用输入处理函数，因此动作通道不应恢复历史写入。[官方状态同步说明](https://docs.blynk.io/en/blynk-library-firmware-api/state-syncing)

网页远程页面已配置按钮、最近有效温度和友好状态；手机 App 的布局与网页分别配置，手机上需把 V1 命名“按一下”，加入 V2 数值及 V3 文本显示。V1 使用瞬时按钮（Push）更直观；旧 Switch 也会被固件复位。V4–V7 是内部用途，不摆在手机主页面。

V2 在故障时可能暂时保留旧值，**必须结合 V3 的有效性和测量时间**。正常云端上传每2分钟一次，不代表本地只每2分钟采样：本地约每5秒测量，30秒无有效数据视为过期。Blynk 每月额度以账号当前显示为准；此程序避免每5秒上传。

## 低温提醒

事件代码 `low_temperature`，push 接收人为 Device Owner，平台限频1小时。固件只在有效新鲜温度严格低于18℃连续10分钟时发送事件，每小时至多一次；最近提醒 UTC 持久保存，重启仍限频。18–19℃打断“连续低于18℃”计时，但不宣告恢复；达到19℃结束低温轮次。无效或过期数据、云离线都打断连续计时；重连重新观察10分钟，不补发历史提醒。不会自动按键。

持续低温时，超过一小时仍可提醒；平台或网络未送达不会自动重发事件。事件被固件提交不等于手机收到 push。手机需登录同一账号并允许 Blynk 通知。提醒逻辑用模拟温度在主机测试，未用真实暖气反复按压验证。

平台 `logEvent` 需要模板事件及通知设置；官方事件与通知限制见 [事件教程](https://docs.blynk.io/en/getting-started/events-tutorial) 和 [平台限制](https://docs.blynk.io/en/blynk.console/limits)。

## Siri 快捷指令“暖气按一下”

以下是可实施的快捷指令步骤，尚未在你的 iPhone 安装或运行。无需新增麦克风或服务器。令牌只放在本人手机本地快捷指令，勿截图、导出或分享含令牌的快捷指令／链接。现有令牌已在本机私有头文件中，无需在聊天发送。

### 变量及只读准备

1. iPhone 打开“快捷指令”，新建并命名 **暖气按一下**。
2. 用“文本”保存个人设备令牌，命名变量 `Token`。配置 `Server` 为 `https://blynk.cloud`；如果 API 返回区域不匹配，使用本设备控制台显示的 LON1 对应官方服务器，勿向其他网站发送令牌。
3. 获取 URL 内容（GET）：`[Server]/external/api/get?token=[Token]&v4`。这是读取当前会话，不是动作。
4. 把返回内容解析为文本 `Session`。API 可能给出 JSON 字符串或只含一个值的 JSON 列表：字符串直接取值；列表取第一项。为空、报错、不能解析就停止并显示“设备状态未确认”。不要把双引号或方括号留进 Session。
5. 获取当前日期；用“获取日期之间的时间”，从 `1970-01-01 00:00:00 +00:00` 到当前日期，单位秒。向下取整后加15，命名 `Expiry`（Unix 秒）。手机需开启自动时间。
6. 生成 UUID，命名 `UUID`。用文本组合 `Request = [UUID]-[Expiry]`。这一编号含固定有效期，后续不得修改有效期再重发同一编号。
7. 用文本组合 `Envelope = [Session]|[Request]|[Expiry]`，使用“URL 编码”动作编码整个 Envelope。

### 只发送一次，随后只读结果

8. 获取 URL 内容（GET），**仅此一处写入动作**：`[Server]/external/api/update?token=[Token]&v5=[编码后的Envelope]`。
9. HTTP 200 或空响应只表示云端接受写入，**不能说暖气已开启，也不能说实体流程已完成**。发生网络错误或超时，转到下面的查询，不再次执行第8步。
10. 重复最多12次：等待2秒，然后 GET `[Server]/external/api/get?token=[Token]&v6`。先像第4步处理外层字符串／列表，再把其内部 JSON 解析为字典。
11. 同时核对 `session == Session`、`request == Request`。不匹配则继续只读查询，不能拿其他来源的 completed 作为本次结果。
12. 匹配后：`accepted` 表示已接收，继续查询；`completed` 朗读“按压流程完成，请确认暖气响应”；`cancelled`、`busy`、`uncalibrated`、`stale`、`fault`、`invalid` 则显示对应失败原因并停止。`duplicate` 不代表完成，继续查同一请求或报告未确认。
13. 查询到上限仍无匹配 completed，显示“本次结果未确认，请现场查看；没有自动重发”。不要再执行写入动作。可以另做“查询上次按压”快捷指令，仅保留 Session／Request 并执行第10–13步；不要把写入步骤放进查询快捷指令。

回执例子（不是实际设备结果）：

```json
{"session":"本次会话","request":"UUID-固定有效期","result":"completed"}
```

V6 只保留最新回执，多人或多个来源可能覆盖它；因此超时“未确认”是正常且诚实的结果。固件没有摆臂位置反馈，也没有暖气状态反馈，completed 仅代表软件已完成按压、返回与停PWM流程。

固件拒绝过期会话、超过15秒的请求、重复信封、忙碌及未校准请求。不排队、不补按。最多保存32条仍有效的请求，满时拒绝；同一编号的有效期必须与编号末尾一致，因此不能通过修改同编号的有效期重新执行。普通 V1 整数没有原始发送时间和请求编号，不能保证与 Siri 同级别的去重。

API 形式已按官方文档核对：[读取通道](https://docs.blynk.io/en/blynk.cloud/device-https-api/get-datastream-value)、[更新通道](https://docs.blynk.io/en/blynk.cloud/device-https-api/update-datastream-value)。本文件没有包含真实令牌。
