<div align="center">

# kpad-ios-statusbar

**REDMI K Pad 2（HyperOS 4 / Android 16）真 iPadOS 风格状态栏改造模块**

**静态 RRO 资源覆盖 + NyaZygisk 原生注入**（无需 LSPosed），完整保留小米官方状态栏设置开关，实现 Apple SF Symbols 同轴矢量图标、圆角胶囊电池与 `Semibold (600)` 左侧时钟/日期。

![Version](https://img.shields.io/badge/version-v2.0.0-blue)
![Platform](https://img.shields.io/badge/HyperOS-4%20(Android%2016)-orange)
![Arch](https://img.shields.io/badge/arch-arm64--v8a-green)
![Root](https://img.shields.io/badge/Root-SukiSU%20%2F%20KernelSU%20%2B%20NyaZygisk-lightgrey)

</div>

---

## 📱 目标设备与适配环境

| 项目 | 实测规格 / 版本 |
|---|---|
| **目标机型** | **REDMI K Pad 2**（型号 `26048RP6AC`，代号 `yili`） |
| **屏幕参数** | `3008 × 1880`（横屏）/ `1880 × 3008`（竖屏），`403 ppi` |
| **系统版本** | `HyperOS 4.0.4.0.XAKCNXM.D02` · `Android 16`（SDK 36）· 内核 `6.12.69-android16` |
| **Root 与注入** | `SukiSU v3.0.0 (LKM)` + `NyaZygisk v2.5` |
| **联动模块** | 推荐搭配 [kpad-ios-fonts](https://github.com/MakeHyperLikeIos/kpad-ios-fonts)（`v2.0.0` 提供 `SFProText-VF.ttf` 与 `PingFangSC-Semibold.ttf` 字体源） |

---

## 🎨 与原生 HyperOS 4 / iPadOS 对比

| 区域 / 项目 | 原生 HyperOS 4 | `kpad-ios-statusbar v2.0.0` | iPadOS 16–26 |
|---|---|---|---|
| **左侧时间与日期** | Regular 460，较松散 | **`12.6dp` `Semibold (600)`**（SF Pro + 苹方），紧致间距 | Semibold，紧致间距 |
| **左侧通知图标** | 默认显示多个 App 小图标 | **默认隐藏**（`status_bar_show_notification_icon=0`） | 顶栏无通知图标 |
| **电池样式** | 小米横条 + 内置/外置数字 + 双折线闪电 | **iOS 圆角胶囊 + 分离 D 形正极帽**，居中数字 + `#34C759` Apple Green 充电填充 + 紧凑单道闪电 | 圆角胶囊 + 分离正极帽 + `#34C759` |
| **Wi-Fi 图标** | 实心扇形 + `7` / `+` / 上下箭头 | **SF Symbols 纯净三弧线 + 圆点**（移除世代角标与上下箭头） | SF Symbols 三弧线 |
| **其他系统图标** | 小米线条风格，尺寸不均 | **115 个 `20dp` 同轴 Apple SF Symbols 矢量**（VPN / 勿扰 / 定位 / 飞行 / 热点 / 耳机 / 投屏 / 闹钟 / 静音） | 同轴 SF Symbols |
| **右侧顺序** | 定位→VPN→热点→耳机→勿扰→Wi-Fi→电池 | **`定位 → 勿扰 → 热点 → VPN → 飞行模式 → Wi-Fi → 电池`** | 定位/勿扰 → VPN → Wi-Fi → 电池 |
| **官方开关兼容** | 系统设置自由开关 | **完全尊重** `设置 → 通知与状态栏 → 状态栏` 开关，不强行篡改 | — |

### 推荐配合的小米官方状态栏开关
前往 **设置 → 通知与状态栏 → 状态栏**：
- **建议开启**：电量百分比（样式设为**图标内显示**，即 `battery_indicator_style=1`）、飞行模式、VPN、勿扰模式、定位、个人热点、投屏
- **建议关闭**（iPadOS 顶栏不显示）：通知图标、实时网速、静音 / 震动、普通蓝牙、蓝牙外设电量、闹钟、NFC、小米生态互联设备图标

---

## ✨ 技术架构与多模块加固

1. **静态 RRO (`overlay/`)**：
   - `tools/gen_drawables.py` 生成 115 个统一 `20dp` 视口与 `y=10.0` 中轴线的 Apple SF Symbols 矢量资源（含浅色 / `_darkmode` / `_tint` 三套变体）。
   - `arrays.xml` 重排 `config_statusBarIcons` 全部 46 个原生槽位顺序。
   - `module/post-fs-data.sh` 采用 **递归 `mount --rbind` + `[ -s ]` 非空校验** 将 `KpadIosStatusBarOverlay.apk` 安全挂载到 `/product/overlay`，避免多模块叠挂出现 0 字节文件失效；附带 `customize.sh` 自动修正脚本权限。
2. **Zygisk 注入 (`src/statusbar_ios.cpp`)**：
   - 仅注入 `com.android.systemui`（其余进程立刻 `DLCLOSE_MODULE_LIBRARY`）。
   - 使用 API 29+ `Typeface.CustomFallbackBuilder` 直接组合 `/product/fonts/SFProText-VF.ttf`（`'wght' 600`）与 `/product/fonts/PingFangSC-Semibold.ttf`，在主题/深浅色/布局刷新后低频自检保持 `Semibold (600)` 字重，并自动跳过通知中心/QS 头部时钟（`MiuiNotificationHeaderClock` / `big_time` / `date_time`）以避免字重过渡冲突。
   - 自动识别 `mBatteryStyle`：内置样式（`style=1`）保持 LTR 令充电闪电位于电池右侧；若切换回外置样式（`style=3`）则自动置 `100%` 于电池左侧。

---

## 📦 安装使用

前往 [Releases (v2.0.0)](https://github.com/MakeHyperLikeIos/kpad-ios-statusbar/releases/tag/v2.0.0) 下载 `kpad-ios-statusbar-v2.0.0.zip` 与 `install.sh`：

- **方式一：电脑端一键刷入**（需连接 `adb` 且已授权 Root，自动下发推荐状态栏开关）
  ```bash
  bash install.sh
  ```
- **方式二：手机端直接刷入**
  在 SukiSU / KernelSU 管理器中直接安装 `kpad-ios-statusbar-v2.0.0.zip` 并重启，或命令行执行：
  ```sh
  /data/adb/ksud module install /sdcard/Download/kpad-ios-statusbar-v2.0.0.zip
  reboot
  ```

---

## ⚙️ 调试开关（`debug.kpad.sb.*`）

| 属性 | 默认值 | 说明 |
|---|---|---|
| `debug.kpad.sb.en` | `1` | 临时关闭 Zygisk 字体/布局增强（`0` 关闭、`1` 开启） |
| `debug.kpad.sb.wght` | `600` | 调整状态栏时间/日期字重（`400~700`） |
| `debug.kpad.sb.order` | `1` | 外置电量样式下的 RTL 顺序开关（`0` 关闭、`1` 开启） |

日志查看：`adb logcat -s KPAD_SB`

---

## 🧩 MakeHyperLikeIos 全家桶联动生态

本系列共 5 个原生模块专为 **REDMI K Pad 2（HyperOS 4 / Android 16）** 协同设计，互不冲突；可前往组织主页 [MakeHyperLikeIos/.github](https://github.com/MakeHyperLikeIos/.github) 使用 `install-all.sh` 一键联装：

| 模块 | 版本 | 负责范围与联动说明 |
|---|---|---|
| [kpad-ipados-grid](https://github.com/MakeHyperLikeIos/kpad-ipados-grid) | `v2.0.0` | 横屏 `6×5` 居中收拢、竖屏 `5×6`、Dock 高度/间距/同心圆角、抽屉箭头隐藏、标签 `12 dp / w600` |
| [kpad-ios-glass](https://github.com/MakeHyperLikeIos/kpad-ios-glass) | `v2.0.0` | iPadOS 26 Liquid Glass 原生着色器（锁屏/控制中心/通知中心 HWUI + 桌面 Dock/文件夹 HyOS Vulkan） |
| [kpad-ios-fonts](https://github.com/MakeHyperLikeIos/kpad-ios-fonts) | `v2.0.0` | SF Pro Text VF + 苹方 SC 全 7 档字重（为 `grid` 桌面标签与 `statusbar` 时间提供 `Semibold 600` 字体源） |
| **[kpad-ios-statusbar](https://github.com/MakeHyperLikeIos/kpad-ios-statusbar)** | `v2.0.0` | **（当前仓库）** iOS 圆角胶囊电池 + 115 个同轴 SF Symbols 状态栏图标 + `Semibold 600` 时钟/日期 |
| [kpad-wallpaper-crop](https://github.com/MakeHyperLikeIos/kpad-wallpaper-crop) | `v2.0.0` | 竖屏 `1880×3008` 原生分辨率壁纸、横竖屏独立焦点/缩放与 `12 ms` 旋转零跳变 |

---

## 📂 目录结构

```text
src/                 Zygisk 原生注入源码（statusbar_ios.cpp）
overlay/             RRO 资源与 AndroidManifest.xml
module/              KernelSU / SukiSU 模块配置（module.prop、customize.sh、post-fs-data.sh、uninstall.sh）
tools/               SF Symbols 矢量生成、APK 编译签名、打包与一键安装脚本
```

## 🛠️ 从源码构建

需要 Android SDK（`build-tools` + `android.jar`）、Android NDK、`keytool` 与 Python 3：

```bash
bash tools/build.sh      # 编译 RRO APK 与 arm64-v8a.so，输出 dist/kpad-ios-statusbar-v2.0.0.zip
bash tools/install.sh    # 一键刷入并设置推荐状态栏开关
```

## ⚠️ 注意事项

在 SukiSU / Magisk 管理器中卸载模块并重启即可恢复原厂状态栏；`uninstall.sh` 会同步恢复默认通知图标与电量样式设置并清理启动日志。
