<p align="center">
<picture>
  <source media="(max-width: 560px)" srcset="docs/images/hero-mobile.png">
  <img src="docs/images/hero.png" width="100%" alt="AgentID 输入法 · 离线拼音。第三位提示同音词，空格照常选首词。">
</picture>
</p>

<p align="center">
  <a href="https://github.com/dinnerdog/agentid-ime-core/releases/download/android-v0.1-76/AgentID-Android-0.1-76-test.apk"><picture><source media="(max-width: 560px)" srcset="docs/images/get-android-mobile.png"><img src="docs/images/get-android.png" width="23%" alt="下载安卓 76 测试版 APK"></picture></a>&nbsp;<a href="https://pan.baidu.com/s/1ePe8SuVRtv0bCfoTQLB53w?pwd=r8h6"><picture><source media="(max-width: 560px)" srcset="docs/images/get-baidu-mobile.png"><img src="docs/images/get-baidu.png" width="23%" alt="百度网盘下载安卓 76，已含提取码"></picture></a>
  <a href="https://testflight.apple.com/join/eqtXh939"><picture><source media="(max-width: 560px)" srcset="docs/images/get-iphone-mobile.png"><img src="docs/images/get-iphone.png" width="23%" alt="用 TestFlight 加入 iPhone 75 外测"></picture></a>&nbsp;<a href="https://github.com/dinnerdog/agentid-ime-core/releases/download/android-v0.1-76/AgentID-Android76-iOS75-QR.png"><picture><source media="(max-width: 560px)" srcset="docs/images/get-qr-mobile.png"><img src="docs/images/get-qr.png" width="23%" alt="下载安卓和 iPhone 双二维码原图"></picture></a>
</p>

<p align="center">
  <strong>安卓 76</strong> · Android 7.0+ · 662.63 MiB　　<strong>iPhone&nbsp;75</strong>&nbsp;·&nbsp;iOS&nbsp;16+&nbsp;·&nbsp;TestFlight
</p>

<p align="center">
  <strong><a href="https://www.bilibili.com/video/BV1kb2DzEEC8/">▶ B 站演示</a></strong>　<a href="https://www.douyin.com/video/7725313644640128307">抖音</a>　<a href="https://www.xiaohongshu.com/explore/6b35d4df0000000013008ea0">小红书</a>（<a href="https://www.xiaohongshu.com/search_result/?keyword=%E4%B8%8D%E6%98%AF%E5%B9%BF%E5%91%8A%EF%BC%81%E3%80%8A%E8%81%94%E6%83%B3%E8%AF%8D%E3%80%8B%E5%90%8C%E6%AC%BE%E8%BE%93%E5%85%A5%E6%B3%95%E5%85%8D%E8%B4%B9%E7%94%A8" title="在小红书搜索《不是广告！〈联想词〉同款输入法免费用》">同名搜索</a>）
</p>

**AgentID 输入法**是赛博鸭子 cyberduck 的离线拼音输入法。点选一个双字词后，再次输入相同的全拼，键盘会结合前文判断你可能想用哪个词。只有把握较高、目标词又没出现在前三时，第三位才会出现同音提示。**前两位不动，空格选原首词，点提示才会输入它。**

## 从「一直」到「医治」

在同一个输入框里，先打「我们这些年」，输入 `yizhi` 并点选「一直」。句号后接着打「医生要负责」，再输入 `yizhi`。下面是安卓 75 模拟器上的一次试打。

| 输入到这里 | 首词 | 第二位 | 第三位 |
| --- | --- | --- | --- |
| 我们这些年 | 一直 | 一只 | 一致 |
| 医生要负责 | 一直 | 一只 | **医治** |

<details>
<summary>查看两次输入的原始截图</summary>

<p align="center">
  <a href="docs/images/hint75-teach.png"><img width="39%" src="docs/images/hint75-teach.png" alt="安卓 75 试打，第一次输入 yizhi，前三位为一直、一只、一致"></a>
  <a href="docs/images/hint75-final.png"><img width="39%" src="docs/images/hint75-final.png" alt="安卓 75 试打，换到医生的语境，第三位显示带同音标记的医治"></a>
</p>

候选顺序会受上下文和学习状态影响。如果目标词已在前三，键盘不会重复添加。不同设备不保证重现这一组候选。

</details>

## 论文成果 · 何时值得改词？

**[六批研究专页 · 360,802 次跨文档查询](docs/research/v25/)**　·　[离线核对程序](docs/research/v25/verify.py)　·　[270 项比较表](docs/research/v25/effects.csv)

追加检验中，Tail 的复用率为 92.49%，反向误用率为 1.62%，但净少答对了 943 个首选和 195 条完整三词。三组实时策略均未通过全部条件。产品继续保留空格原首选。

把不合适的「经理」换成「经历」，仍可能错过用户想打的「精力」。V25 研究分别考察**何时换首选**和**换成哪个词**。

我们用两批公开中文文本模拟选词历史，回放了 **143,160 次跨文档查询**。在对照实验中，V25 和上一版离线策略 Value 都改了 **6,444 次**首选。下表列出 V25 相对 Value 的变化。

| 实验中固定的条件 | 正确首选数 |
| --- | ---: |
| 只固定改动总次数 | **少 2,292 个** |
| 再固定三种改动各自的次数 | **多 571 个** |
| 沿用旧策略每次改动的位置和方向，只换替代词 | **多 28 个** |

**对这批题来说，选对改动时机比只换替代词更有帮助。** 第二组分别固定了提回旧词、撤下旧词、在另外两个词之间切换的次数。V25 还少改错了 220 个原本正确的首选，多了 289 条连续三个词都正确的输入序列。

研究还算出了一个下限。保留第一组中 V25 各类改动的实际次数，即使预先知道答案，也至少要把 **342 次改动**移到别的查询上，才可能同时达到旧词复用率不低于 90%、误用率低于 2% 这两个目标。

- **实时改首选仍有风险。** 不限改动次数时，旧词仍适用的查询有 94.21% 正确复用。需要换词时仍有 2.03% 误用旧词，未达到低于 2% 的目标。
- **只给第三位提示会怎样？** 在同一批查询的电脑回放中，第三位改变了 341 次。正确词有 330 次进入前三，2 次退出，净增 328 次。首选保持不变。

这些数字来自离线文本回放。进入前三代表用户有机会看到目标词，不能据此推断真人采纳率、打字速度或手机端准确率。

## 安卓 76 · 编译成果与安装

**[下载 APK](https://github.com/dinnerdog/agentid-ime-core/releases/download/android-v0.1-76/AgentID-Android-0.1-76-test.apk)**　·　[百度网盘](https://pan.baidu.com/s/1ePe8SuVRtv0bCfoTQLB53w?pwd=r8h6)　·　[扫码图](https://github.com/dinnerdog/agentid-ime-core/releases/download/android-v0.1-76/AgentID-Android76-iOS75-QR.png)　·　[发布页](https://github.com/dinnerdog/agentid-ime-core/releases/tag/android-v0.1-76)

| APK&nbsp;76 | 构建信息 |
| --- | --- |
| 版本 | 0.1（76）· 独立测试签名 · APK v2 / v3 验签通过 |
| 包名 | `social.agentid.keyboard` |
| 架构 | `arm64-v8a` · `armeabi-v7a` · `x86_64` |
| 验收 | Android 16 x86_64 模拟器离线覆盖安装，测试版 75 → 76 |

下图依次是 76 版首页、输入 `mingtian` 时的候选、按空格后的「明天」。点图可查看原始截图。

<p align="center">
  <a href="docs/images/home76.png"><img width="30%" src="docs/images/home76.png" alt="安卓 76，应用首页已设为当前输入法"></a>
  <a href="docs/images/spelling76.png"><img width="30%" src="docs/images/spelling76.png" alt="安卓 76，输入 mingtian 后首选为明天"></a>
  <a href="docs/images/commit76.png"><img width="30%" src="docs/images/commit76.png" alt="安卓 76，按空格后输入框显示明天"></a>
</p>

1. 下载 APK 后安装，打开应用，按引导启用并切换输入法。百度网盘链接已含提取码，可能需要登录。相同测试签名的 75 版可直接升级，遇到签名冲突请先保留原应用和词条。
2. 64 位键盘默认选中「全拼第三候选 → 同音提示 · V25」，需要同时开启「本地续写」和「中文选词学习」。可随时改为「关闭，使用原版候选」。32 位键盘沿用原候选。
3. 同音提示在密码、验证码、网址、邮箱和隐私输入框停用。切换输入框时清空本次提示记录，不保存原始前文。

<details>
<summary>核对 APK 的 SHA-256 与测试签名证书</summary>

文件名为 `AgentID-Android-0.1-76-test.apk`，共 694,816,042 字节。

**APK 文件 SHA-256**

```text
259791bcd7eee762de01fdce9d7cc11a09260aa4b1361d6cd8b59b56c4b969d1
```

**签名证书 SHA-256**

```text
881e964ecec44684f12c08387610cd40207b0763848ecf7c044cc9a4d6aa0bb1
```

</details>

**iPhone** 请先安装 TestFlight，再[打开 75 版外测邀请](https://testflight.apple.com/join/eqtXh939)，可用名额和期限以 Apple 页面为准。安卓和 iPhone 仍待真机验收。

**鸿蒙**目前提供 [OpenHarmony 接入示例](ports/ohos)，暂未开放可安装包。

## 开发者 · 编译和测试

Agent ID IME Core 开源了 C++17 推理核心、移动端接入示例和测试。仓库不含完整键盘工程、模型权重和词库，以下命令构建核心库与测试程序，不能生成上面的 APK。

使用 CMake 3.16 或更高版本和支持 C++17 的编译器。在仓库根目录运行以下命令，默认构建不下载依赖，也不需要个人输入数据。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cd build
ctest -C Release -V
```

[独立测试](tests/core_test.cpp)使用合成数据检查结构、特征、评分、禁用、撤销、清空与工作区擦除。通过时输出 `25 checks passed`，结果不衡量中文预测质量。

| 入口 | 内容 |
| --- | --- |
| [C++17 核心](src) | `agentid_core` 静态库和 [C 接口](aid25.h)，提供会话、策略和特征。`agentid_adapter` 默认只编译为目标文件。 |
| [Android](ports/android) | JNI、Java 接口和资源校验，Java 包名需要与 JNI 导出匹配。 |
| [iOS](ports/ios) | Swift 串行队列、内存保护、C 桥与补全表读取示例。需宿主提供候选类型、读音表和加载器。 |
| [OpenHarmony](ports/ohos) | N-API 桥、消息协议和工作线程。示例按 ONNX Runtime 的 C API 版本 30 编译。 |

<details>
<summary>接入时序、数据边界和回退条件</summary>

1. 宿主先检查输入框、用户选择和授权。受限场景不提取前文，不调用预测和学习。切换输入框或关闭功能后作废排队工作并清除会话。
2. 仅处理由 2 至 15 个小写字母组成的完整拼音。点选和查询时分别取前文末尾连续的 5 至 16 个基本区汉字。双字词由用户点选并成功写入后，调用 `aid25_tap`。每个会话只保留最近一次合格点选，不支持的点选会清除旧记录。用 `aid25_step` 记录其他已确认词，立即回删时调用 `aid25_undo`。只支持撤销一步，撤销点选后不会恢复更早的记录。
3. 在串行工作线程调用 `aid25_hint`，输出缓冲区至少 16 字节。只接受主策略候选或已确认词中评分至少 900000 / 1000000 的表内双字词。分数不代表实测正确率。宿主还要复核读音、输入框、修订号、原前两位和受保护候选。通过后只在第三位展示，拒绝、超时、低内存时回退到原键盘。
4. `pc25_apply` 所需的 `Observed25` 由宿主提供。模型和索引须在调用期间保持有效，启用前根据可信清单校验资源。不要持久化查询、原始前文或工作区。连续路径接口仅用于已有可靠确认的历史，默认键盘不会据此自动选词。
5. 真实模型还需宿主 `aim_*`、ONNX Runtime、模型与词库等有权使用的外部依赖。默认目标不链接这些组件，两个 `sizes*.inc` 文件只描述资源长度。

</details>

## 开源范围

源码、接入示例和测试采用 [Apache License 2.0](LICENSE)。安装包、模型、词库、名称与品牌标识、页面插图、截图、扫码图和论文内容不在该源码许可范围内。第三方组件按各自许可使用。详见 [NOTICE](NOTICE)。
