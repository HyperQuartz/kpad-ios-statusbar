<div align="center">

# kpad-ios-statusbar

**REDMI K Pad 2（HyperOS 4 / Android 16）真 iPadOS 风格状态栏改造模块**

**静态 RRO 资源覆盖 + NyaZygisk 原生注入**（无需 LSPosed），完整保留小米官方状态栏设置开关，实现 Apple SF Symbols 同轴矢量图标、圆角胶囊电池与 `Semibold (600)` 左侧时钟/日期。

![Version](https://img.shields.io/badge/version-v2.5.1-blue)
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
| **联动模块** | 推荐搭配 [kpad-ios-fonts](https://github.com/HyperQuartz/kpad-ios-fonts)（`v2.4.1` 提供 `SFProText-VF.ttf` 与 `PingFangSC-Semibold/Medium.ttf` 字体源） |

---

## 🎨 与原生 HyperOS 4 / iPadOS 对比

| 区域 / 项目 | 原生 HyperOS 4 | `kpad-ios-statusbar v2.5.1` | iPadOS 16–26 |
|---|---|---|---|
| **左侧时间与日期** | Regular 460，较松散 | **`12.6dp` `Semibold (600)`**（SF Pro + 苹方），紧凑 `M月d日E` 日期与 **运行时 `30dp` 容器水平 padding**（`status_bar_contents` / `keyguard_status_bar_content`，防双倍边距累加） | Semibold，紧致间距，`31–32dp` 侧边距 |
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
   - **控制中心 SF Symbols 与排版对齐（`v2.5.0–v2.5.1`）**：通过 `overlay_cc`（`miui.systemui.plugin`）与 `overlay`（`com.android.systemui`）覆写亮度/音量滑条、媒体播控（无竖线 `backward.fill`/`forward.fill`、`play.fill`/`pause.fill`、AirPlay 投屏）及 16 组控制中心常用磁贴（`ic_cc_qs_*` + `ic_qs_*`），并配合 Zygisk `patch_cc_fonts` 强制控制中心主标题 `Semibold (600)` / 副标题 `Medium (500)` 与 `tnum`。
   - **编译与联动优化（`v2.5.1`）**：`arm64-v8a.so` 采用 `-O3 -flto=thin -fno-exceptions -fno-rtti` + `src/exports.map` 符号收敛 + `16 KiB` 页对齐校验；支持全局总开关 `debug.kpad.suite.en` 与字体就绪联动检测（`debug.kpad.fonts.ready`），并在开机后广播 `debug.kpad.suite.statusbar` / `debug.kpad.cc.rro`。

---

## 📦 安装使用

前往 [Releases (v2.5.1)](https://github.com/HyperQuartz/kpad-ios-statusbar/releases/tag/v2.5.1) 下载 `kpad-ios-statusbar-v2.5.1.zip` 与 `install.sh`：

- **方式一：电脑端一键刷入**（需连接 `adb` 且已授权 Root，自动下发推荐状态栏开关）
  ```bash
  bash install.sh
  ```
- **方式二：手机端直接刷入**
  在 SukiSU / KernelSU 管理器中直接安装 `kpad-ios-statusbar-v2.5.1.zip` 并重启，或命令行执行：
  ```sh
  /data/adb/ksud module install /sdcard/Download/kpad-ios-statusbar-v2.5.1.zip
  reboot
  ```

---

## ⚙️ 调试开关（`debug.kpad.sb.*`）

| 属性 | 默认值 | 说明 |
|---|---|---|
| `debug.kpad.sb.en` | `1` | 临时关闭 Zygisk 字体/布局增强（`0` 关闭、`1` 开启） |
| `debug.kpad.sb.wght` | `600` | 调整状态栏时间/日期字重（`400~700`） |
| `debug.kpad.sb.order` | `1` | 外置电量样式下的 RTL 顺序开关（`0` 关闭、`1` 开启） |
| `debug.kpad.sb.pad` | `30` | 运行时状态栏容器（`status_bar_contents` / `keyguard_status_bar_content`）水平 padding（dp），`0` 关闭；范围钳制 `0~64` |
| `debug.kpad.cc.font` | `1` | 控制中心 `Semibold (600)` / `Medium (500)` 运行时字体兜底开关（`0` 关闭、`1` 开启） |
| `debug.kpad.suite.en` | `1` | HyperQuartz 全家桶全局总开关（`0` 跳过注入、`1` 开启） |

日志查看：`adb logcat -s KPAD_SB`

---

## 🧩 HyperQuartz 全家桶联动生态

本系列共 5 个原生模块专为 **REDMI K Pad 2（HyperOS 4 / Android 16）** 协同设计，互不冲突，可按需搭配使用：

| 模块 | 版本 | 负责范围与联动说明 |
|---|---|---|
| [kpad-ipados-grid](https://github.com/HyperQuartz/kpad-ipados-grid) | `v2.5.5` | 横屏 `6×5` 居中收拢、竖屏 `5×6`、Dock 高度/间距/同心圆角、抽屉箭头隐藏、页面指示器 `dotsize=14.0 / indspace=20.0 / lindh=44.0`、标签 `12 dp / w600` |
| [kpad-ios-glass](https://github.com/HyperQuartz/kpad-ios-glass) | `v2.6.1` | iPadOS 26 Liquid Glass 原生着色器（锁屏/控制中心/通知中心 HWUI + 桌面 Dock/文件夹 HyOS Vulkan） |
| [kpad-ios-fonts](https://github.com/HyperQuartz/kpad-ios-fonts) | `v2.4.1` | SF Pro Text VF + 苹方 SC 全 7 档字重（为 `grid` 桌面标签与 `statusbar` / 控制中心提供 `Semibold 600` / `Medium 500` 字体源） |
| **[kpad-ios-statusbar](https://github.com/HyperQuartz/kpad-ios-statusbar)** | `v2.5.1` | **（当前仓库）** iOS 4 态圆角胶囊电池 + 状态栏/控制中心全套 SF Symbols + `Semibold 600` / `Medium 500` + 运行时 `30 dp` 状态栏侧边距 + 控制中心圆形 RRO |
| [kpad-wallpaper-crop](https://github.com/HyperQuartz/kpad-wallpaper-crop) | `v2.1.0` | 竖屏 `1880×3008` 原生分辨率壁纸、横竖屏独立焦点/缩放与 `12 ms` 旋转零跳变 |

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
bash tools/build.sh      # 编译 RRO APK 与 arm64-v8a.so，输出 dist/kpad-ios-statusbar-v2.5.1.zip
bash tools/install.sh    # 一键刷入并设置推荐状态栏开关
```

## ⚠️ 注意事项

在 SukiSU / Magisk 管理器中卸载模块并重启即可恢复原厂状态栏；`uninstall.sh` 会同步恢复默认通知图标与电量样式设置并清理启动日志。
