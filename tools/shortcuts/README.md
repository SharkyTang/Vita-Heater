# 快捷指令维护工具

这里保存五份无令牌模板的确定性生成器、已验收的未签名参考文件，以及纯离线假数据检查快捷指令。它们不导出本人已经配置的“暖气语音入口”，也不读取本机真实设备凭据。

`action-definitions.json` 是2026-11-13从本机Apple系统读取的静态动作定义；另外两个schema片段记录日期变量和系统Gallery的序列化示例。它们用于结构核查，不代表其他macOS/iOS版本也已通过原生验收。

## 生成与对比

在仓库根目录执行，需要Python 3：

```sh
python3 tools/shortcuts/build_shortcuts.py --check-reference
```

默认生成到被Git忽略的 `work/shortcuts/unsigned/`；不会覆盖 `outputs/shortcuts/` 中已经验收的签名交付物。`--check-reference` 要求五份 `.shortcut` 与这里保留的未签名参考逐字一致。UUID基于固定命名空间生成，结果不依赖当前时间。

## 可选签名

以下命令只验证文件，不访问Apple服务：

```sh
python3 tools/shortcuts/sign_templates.py
```

确实要重新签名时，在有“快捷指令”命令行工具的macOS上执行：

```sh
python3 tools/shortcuts/sign_templates.py --sign
```

Apple签名服务会接收这六份无真实令牌的模板：五份正式模板和一份假数据fixture。脚本在调用前要求文件与已审阅参考一致，拒绝将填入令牌的个人副本签名。输出位于 `work/shortcuts/signed/`，fixture位于其 `fixtures/` 子目录，签名清单包含源文件与输出SHA256。

只签离线fixture可使用 `--fixtures-only --sign`。本轮仓库整理没有实际运行签名服务。

## 导入假数据fixture

`fixtures/暖气语音离线检查.shortcut` 及对应JSON是未签名来源；同目录 `暖气语音离线检查-signed.shortcut` 是此前验收保留的无令牌签名副本。也可使用刚生成的 `work/shortcuts/signed/fixtures/暖气语音离线检查.shortcut`。

手工在macOS“快捷指令”中导入这份**假数据fixture**，将导入后的名称改为 **Vita Heater 离线检查**。这个名称只用于该假数据文件，不要把正式入口或动作口令改成此名。fixture没有网络、调用其他快捷指令、Shell、邮件或信息动作；其温度、会话和回执均是假数据。

## Apple原生离线四场景

先仅验证文件：

```sh
python3 tools/shortcuts/run_native_fixture.py
```

完成上述手工导入与重命名后，明确运行四种假数据场景：

```sh
python3 tools/shortcuts/run_native_fixture.py --run
```

它依次检查单次、四次、取消和20.5℃温度回答，只运行固定的离线fixture名称，结果写到 `work/shortcuts/native-fixture-results.json`。没有真实设备或云端运行选项，不自动导入或导出任何快捷指令。首次运行若Apple系统要求授权，需要在本机完成系统授权。

本轮只验证Python语法和生成字节一致性，没有运行原生快捷指令、云请求或串口。以前Apple原生离线验收见 [已有结果](../../outputs/evidence/native-fixture-results.json)，它不代表真实暖气按压已经验收。
