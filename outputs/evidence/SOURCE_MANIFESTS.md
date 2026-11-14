# 源码与历史校验清单

`source-sha256*.json`与`delivery-sha256-20261113.json`保留为2026-11-13各次编译、上传和本地交付时的原始历史清单，并非当前Git检出的完整性清单。

2026-11-14首次连接GitHub前，修改前的完整outputs已在本机忽略目录`work/private-publication-backup/20261114-before-git/outputs`保存，并核对v7–v10原始清单一致。为避免提交现用热点密码，09、v7–v10和.history/v4–v6中的AP常量改从忽略的`ap_secrets.h`导入；本机私有头中保留原值，仓库仅提供示例。还将源码注释中的具体公寓网络名改为一般表述。

控制逻辑和当前自动补按锁定未变。此次源码整理没有向ESP32上传，也没有发送动作；板上仍为11月13日验收的v10构建。仓库源码另外执行离线检查及仅编译，结果见`publication-host-tests-20261114.txt`和`publication-compile-20261114.txt`。

`publication-source-sha256-20261114.json`记录首次Git提交中的脱敏版本源码。旧清单中main.cpp／09入口等修改项，以及新增的ap示例，应按此新清单核对。其他历史校验文件不改写，避免把后来的文件误称为当时编译输入。

真实Wi-Fi/Blynk/AP配置、原始二进制诊断、构建产物和本人已配置的快捷指令不进入Git。原Blynk截图含部分令牌前缀，仅留本机，不提交；历史交付清单中的该路径因此不会出现在新克隆中。公开签名快捷指令仍为无Token模板，signed-manifest保持有效。
