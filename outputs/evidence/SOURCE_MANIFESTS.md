# 源码与历史校验清单

各份 `source-sha256*.json`、`delivery-sha256*.json` 均对应各自版本和日期的编译、上传或本地交付快照，并非当前 Git 检出的完整性清单。11月13日清单对应当日原始文件；v11–v14清单对应后续各自独立版本。

2026-11-14首次连接GitHub前，修改前的完整outputs已在本机忽略目录`work/private-publication-backup/20261114-before-git/outputs`保存，并核对v7–v10原始清单一致。为避免提交现用热点密码，09、v7–v10和.history/v4–v6中的AP常量改从忽略的`ap_secrets.h`导入；本机私有头中保留原值，仓库仅提供示例。还将源码注释中的具体公寓网络名改为一般表述。

控制逻辑和当前自动补按锁定未变。此次源码整理没有向ESP32上传，也没有发送动作；板上仍为11月13日验收的v10构建。仓库源码另外执行离线检查及仅编译，结果见`publication-host-tests-20261114.txt`和`publication-compile-20261114.txt`。

`publication-source-sha256-20261114.json`记录首次Git提交中的脱敏版本源码。旧清单中main.cpp／09入口等修改项，以及新增的ap示例，应按此新清单核对。其他历史校验文件不改写，避免把后来的文件误称为当时编译输入。

真实Wi-Fi/Blynk/AP配置、原始二进制诊断、构建产物和本人已配置的快捷指令不进入Git。原Blynk截图含部分令牌前缀，仅留本机，不提交；历史交付清单中的该路径因此不会出现在新克隆中。公开签名快捷指令仍为无Token模板，signed-manifest保持有效。

2026-11-16后续版本：`source-sha256-v11.json`与`source-sha256-v12.json`分别对应独立14和15固件目录及各自实际编译输入，私有头文件不在公开清单中。`delivery-sha256-20261116.json`是v11阶段交付快照；后续操作文档更新不改写该历史快照。最新v12交付清单为`delivery-sha256-v12-20261116.json`。v11原版按其源清单复核保持不变。

v13后续更新：`source-sha256-v13.json`对应独立16固件目录；原15及v12源清单保持不变。`delivery-sha256-v13-20261116.json`记录本次新文档、源码清单和设备验证；此前v11/v12交付清单仍为历史快照。

v14更新：`source-sha256-v14.json`对应17目录，`delivery-sha256-v14-20261116.json`为最新交付快照。16原版按v13源清单核对保持一致；旧交付清单不改写。v14可读取旧格式，旧版不接受10分钟正常间隔，回退需重新核对并保存旧版支持的参数。

## 2026-11-16 GitHub 进度发布

本次发布当前v14与v11–v13保留版本、安装/Siri/自动补按/断电恢复验收记录，并把两份README整理为当前状态。此前交付清单中的文档哈希只代表当时快照，不因本次README更新改写。

`publication-source-sha256-20261116.json`记录本次Git暂存内容中的固件文件字节；`github-publication-20261116.json`记录发布审计范围。`publication-host-tests-20261116.txt`来自无私有配置的暂存内容导出，在该副本运行当前v14离线检查；不操作设备或云端。历史清单、签名快捷指令和旧版源码保留不变。

## v15 重复低温补按

`source-sha256-v15.json`对应独立18_Repeat_Boost的30份公开源码与测试文件，私有配置不在清单中。17/v14按原源清单保持一致；旧版与历史交付快照不改写。本次更新README和当前规则说明，交付快照另记为`delivery-sha256-v15-20261116.json`。此前publication源清单记录Git字节；两份依赖示例在工作副本使用CRLF，经Git文本标准化后才与该清单一致，未修改依赖。

## v15 GitHub 发布

本次提交保留此前版本与历史快照，发布18_Repeat_Boost及连续两批现场验收，并更新两份README。`publication-source-sha256-v15-20261116.json`记录本次暂存固件文件的Git字节；`github-publication-v15-20261116.json`记录发布审计。`publication-host-tests-v15-20261116.txt`来自不含私有配置的暂存内容导出，在导出副本运行v15离线检查。本次README更新不改写此前交付快照；Git发布不重刷设备或触发动作。
