# kpad-ios-statusbar

面向 **REDMI K Pad 2（`26048RP6AC` / HyperOS 4 / Android 16）** 的真 iPadOS 风格顶部状态栏模块（**静态 RRO 资源覆盖 + NyaZygisk 原生注入**，无需 LSPosed）。

推荐搭配同系列字体模块 [kpad-ios-fonts](https://github.com/MakeHyperLikeIos/kpad-ios-fonts) 使用，以获得完整的 **SF Pro Text + PingFang SC Semibold (600)** 字体效果。

---

## 与原生 HyperOS 4 / iPadOS 对比

| 区域 / 项目 | 原生 HyperOS 4 | `kpad-ios-statusbar v1.0.1` | iPadOS 16–18 |
| :--- | :--- | :--- | :--- |
| **左侧时间与日期** | Regular 460，较松散 | **`12.6dp` `Semibold (600)`**（SF Pro + 苹方），紧致间距 | Semibold，紧致间距 |
| **左侧通知图标** | 默认显示多个 App 小图标 | **默认隐藏**（`status_bar_show_notification_icon=0`） | 顶栏无通知图标 |
| **电池样式** | 小米横条 + 内置/外置数字 + 双折线闪电 | **iOS 16–18 圆角胶囊 + 分离 D 形正极帽**，居中数字 + `#34C759` Apple Green 充电填充 + 紧凑单道闪电 | 圆角胶囊 + 分离正极帽 + `#34C759` |
| **Wi-Fi 图标** | 实心扇形 + `7` / `+` / 上下箭头 | **SF Symbols 纯净三弧线 + 圆点**（移除世代角标与上下箭头） | SF Symbols 三弧线 |
| **其他系统图标** | 小米线条风格，尺寸不均 | **115 个 `20dp` 同轴 Apple SF Symbols 矢量**（VPN / 勿扰 `moon.fill` / 定位 `location.fill` / 飞行 `airplane` / 热点链环 / 耳机 / AirPlay / 闹钟 / 静音） | 同轴 SF Symbols |
| **右侧顺序** | 定位→VPN→热点→耳机→勿扰→Wi-Fi→电池 | **`定位 → 勿扰 → 热点 → VPN → 飞行模式 → Wi-Fi → 电池`** | 定位/勿扰 → VPN → Wi-Fi → 电池 |
| **官方开关兼容** | 系统设置自由开关 | **完全尊重** `设置 → 通知与状态栏 → 状态栏` 开关，不强行篡改 | — |

---

## 推荐配合的小米官方状态栏开关

前往 **设置 → 通知与状态栏 → 状态栏**：
- **建议开启**：电量百分比（样式设为**图标内显示**，即 `battery_indicator_style=1`）、飞行模式、VPN、勿扰模式、定位、个人热点、投屏
- **建议关闭**（iPadOS 顶栏不显示）：通知图标、实时网速、静音 / 震动、普通蓝牙、蓝牙外设电量、闹钟、NFC、小米生态互联设备图标

---

## 技术架构

1. **静态 RRO (`overlay/`)**：
   - `tools/gen_drawables.py` 生成 115 个统一 `20dp` 视口与 `y=10.0` 中轴线的 Apple SF Symbols 矢量资源（含浅色 / `_darkmode` / `_tint` 三套变体）。
   - `arrays.xml` 重排 `config_statusBarIcons` 全部 46 个原生槽位顺序。
   - `module/post-fs-data.sh` 在 SukiSU 下通过 `tmpfs` Magic Mount 将 `KpadIosStatusBarOverlay.apk` 安全挂载到 `/product/overlay`。
2. **Zygisk 注入 (`src/statusbar_ios.cpp`)**：
   - 仅注入 `com.android.systemui`（其余进程立刻 `DLCLOSE_MODULE_LIBRARY`）。
   - 使用 API 29+ `Typeface.CustomFallbackBuilder` 直接组合 `/product/fonts/SFProText-VF.ttf`（`'wght' 600`）与 `/product/fonts/PingFangSC-Semibold.ttf`，在主题/深浅色/布局刷新后低频自检保持 `Semibold (600)` 字重，并自动跳过通知中心/QS 头部时钟（`MiuiNotificationHeaderClock` / `big_time` / `date_time`）以避免与 `NotificationHeaderExpandController` 字重过渡冲突。
   - 自动识别 `mBatteryStyle`：内置样式（`style=1`）保持 LTR 令充电闪电位于电池右侧；若切换回外置样式（`style=3`）则自动置 `100%` 于电池左侧。

---

## 调试属性（无需重刷，实时生效）

```bash
# 临时关闭 Zygisk 字体/布局增强（0=关闭，1=开启）
adb shell su -c "setprop debug.kpad.sb.en 0"

# 调整状态栏 Semibold 字重（400~700，默认 600）
adb shell su -c "setprop debug.kpad.sb.wght 600"

# 外置电量样式下的 RTL 顺序开关（0=关闭，1=开启）
adb shell su -c "setprop debug.kpad.sb.order 1"
```

---

## 构建、安装与卸载

```bash
# 1. 编译 RRO APK 与 arm64-v8a Zygisk .so，打包 dist/kpad-ios-statusbar-v1.0.1.zip
bash tools/build.sh

# 2. 通过 ksud/magisk 刷入并自动设置推荐状态栏开关后重启
bash tools/install.sh
```

在 SukiSU / Magisk 管理器中卸载模块并重启即可恢复原厂状态栏；`uninstall.sh` 会同步恢复默认通知图标与电量样式设置并清理启动日志。
