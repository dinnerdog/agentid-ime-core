# Agent ID IME Core

Agent ID 输入法的离线同音词提示核心。用户点选过一个双字词后，再次输入相同的完整拼音时，键盘可以根据前文在第三个候选位提示该词或其他合适的同音词。前两个候选保持原顺序，空格仍选原首选，提示需要手动点选。

本仓库提供 C++17 推理核心、会话管理、只读资源加载、Android、iOS 和鸿蒙接入示例，以及可独立运行的测试。完整输入法、训练权重和词库不在仓库中，单独编译本仓库无法生成键盘安装包。

**体验输入法**　[在 Releases 下载安卓测试包和双平台扫码图](https://github.com/dinnerdog/agentid-ime-core/releases)。

**For developers** — A portable, offline C++17 core for Pinyin homophone suggestions, with Android, iOS and OpenHarmony integration examples. The standalone tests use synthetic data. Running the full keyboard requires a host application, models and dictionaries.

## 编译和测试

需要 CMake 3.16 或更高版本和支持 C++17 的编译器。默认构建不下载依赖，不读取设备、词库或个人输入。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cd build
ctest -C Release -V
```

默认目标包含静态库 `agentid_core`、测试程序 `agentid_core_test` 和只编译为目标文件的 `agentid_adapter`。测试使用专门构造的单叶树和数值输入，覆盖模型结构检查、特征、评分、禁用、撤销、清空和工作区擦除。它们用于验证代码行为，不能衡量中文预测质量。

## 接入时序

1. 宿主先检查字段、用户选择和授权。在密码、邮箱、网址、隐私模式等受限场景中，不提取前文，不调用预测和学习。切换输入框或关闭后立即作废排队的工作并清除会话。
2. 只处理 2 到 15 个小写字母组成的完整拼音。上次点选时和本次查询时，分别取前文末尾连续的 5 到 16 个基本区汉字。用户手动点选双字词并成功写入后，调用 `aid25_tap`。每个会话只保留最近一次符合条件的点选。传入不支持的点选会清除旧记录。其他已确认词通过 `aid25_step` 计数。立即回删时调用 `aid25_undo`，支持撤销一步。撤销点选后不会恢复更早的记录。
3. 使用串行工作线程查询 `aid25_hint`，传入至少 16 字节的输出缓冲区。仅接受主策略候选或已确认词中评分至少 900000 / 1000000 的表内双字词。宿主仍要复核读音、输入框、修订号、原前两位与受保护候选。通过后只在第三位展示，按空格保留原首选。拒绝、超时和低内存都走原键盘路径。分数不代表实测正确率。
4. `pc25_apply` 所需的 `Observed25` 来自完整宿主。模型和索引的生命周期必须覆盖全部调用。启用前按可信清单验证字节，切勿从网络加载未经核验的内容。不要持久化查询、原始前文或工作区。连续路径接口保留给明确确认过的历史，默认键盘不据此自动选词。

## 目录边界

- `src` 提供可移植策略、特征、上下文对比、树评分、记忆、可选路径计算和神经网络适配源码。运行真实模型还要集成宿主 `aim_*`、ONNX Runtime、模型与词库。默认目标不链接这些外部组件。两个 sizes 文件只描述内部版本的资源长度。
- `ports/android` 提供 JNI、Java 接口与资源校验。Java 包名需与 JNI 导出匹配。`ports/ios` 提供 Swift 串行队列、内存保护、C 桥和可选的补全表读取器。Swift 依赖应用的候选类型和读音表，苹果端直接映射格式还需要相应的宿主加载器。`ports/ohos` 提供 N-API、消息与工作线程，使用 OHOS 的 ONNX Runtime API 30 接口。平台示例需在相应 SDK 和宿主中集成。
- 该目录不含完整输入法应用、模型参数、第三方代码与运行库、词库、个人词条、品牌资源、研究数据、签名材料、账号或论文。需要自行提供有权使用的依赖。核心测试可独立执行。

## 许可

仓库内的源码、接入示例和测试采用 [Apache License 2.0](LICENSE)。该许可不涵盖 Releases 单独分发的应用安装包、扫码图、应用品牌、标识、模型和词库。第三方组件按各自许可使用。详见 [NOTICE](NOTICE)。
