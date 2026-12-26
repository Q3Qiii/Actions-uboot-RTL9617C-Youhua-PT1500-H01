# RTL9617C U-Boot（带 Web Failsafe）— Youhua PT1500-H01

本仓库 fork 自 [lyq1996/rtl9617c-uboot](https://github.com/lyq1996/rtl9617c-uboot)，**仅维护 Youhua PT1500-H01 2.5G 一个机型**。其他机型请使用上游仓库。

## 硬件

| 项目 | 规格 |
| --- | --- |
| SoC | Realtek RTL9617C（Taurus 家族） |
| 有线端口 | 1 × 2.5GE + 3 × GE |
| 无线 | 无（本机型不带 Wi-Fi 硬件） |
| 电话口 | 无 |
| Flash | SPI NAND 256 MiB |
| 启动分区 | `boot` 2 MiB，双 FIP slot（0x40000 / 0x100000，各 0xc0000） |
| 环境变量 | `env` 0x280000、`env2` 0x2c0000，各 0x40000，冗余存储 |
| 静态配置 | `static_conf` 0x300000，0x40000 |
| UBI | `ubi_device` 0x340000，0xf5c0000 |
| 状态灯 | 8 个：power、pon、los、ppp、usb0、lan1、lan2、lan3 |
| 复位键 | GPIO bank0 bit8，低有效 |
| 串口 | uart0，115200n8 |
| Web failsafe 机型名 | `Youhua PT1500-H01` |
| 版本字符串 | `2026.07`，标识 `PT1500-H01-2P5G` |

灯位说明：2.5G 口指示灯由 PHY 自身驱动，不在 GPIO 灯表内；本机型无 FXS 电话口，因此没有 FXS 灯位；`usb1` 灯位未启用。

## 板级文件

| 类型 | 路径 |
| --- | --- |
| 板级实现 | `board/youhua/pt1500-h01/`（Kconfig、Makefile、board.c、layout.c、desc-2p5g.c、pt1500-h01.env） |
| 编译配置 | `configs/youhua-pt1500-h01-2p5g_defconfig` |
| 设备树 | `arch/arm/dts/rtl9617c-youhua-pt1500-h01-2p5g.dts` |
| 发布配置 | `tools/release/boards/youhua-pt1500-h01-2p5g.json` |
| Stock 基线 | `tools/release/stocks/youhua-pt1500-h01-2p5g/stock-mtd0.bin` |
| 文档 | `doc/board/youhua/pt1500_h01.rst` |

## 说明

### 2.5G 外置 PHY

U-Boot 阶段不支持 2.5G 外置 PHY，原因如下：

1. 上游 U-Boot 未提供 RTL8221B 驱动。
2. 移植的驱动目前不稳定。

在 U-Boot 与 Web failsafe 中请使用 1GE 网口。进入系统后 2.5G 口由内核驱动正常工作。

### 旧版 BL2/BL31

本机型要求 BL2/BL31 为当前新版基线。已知有问题的旧基线包括：

- BL31 v1.5（Built: May 12 2022，g15ac7ae75）
- BL31 v1.5（Built: Feb 22 2023，g6ebaf080d）

仍在使用旧版 BL2/BL31 的设备，需要先强制刷入包含当前新版 BL2/BL31 的完整 boot 镜像完成升级。

警告：强制刷写可能导致设备变砖。刷写前请先备份设备并确认机型与镜像匹配；操作风险由操作者自行承担。

## 编译依赖

在 Ubuntu 上安装交叉编译器和发布工具依赖：

```sh
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    gcc-aarch64-linux-gnu \
    binutils-aarch64-linux-gnu \
    python3-cryptography \
    python3-pip \
    xz-utils \
    gzip \
    openssl \
    uuid-dev \
    libssl-dev
```

发布工具使用 `tools/release/tf-a/tools/` 下的 TF-A 程序，该目录中必须包含可执行的 `cert_create` 和 `fiptool`。

## 编译 U-Boot

```sh
export CROSS_COMPILE=aarch64-linux-gnu-
make O=output/youhua-pt1500-h01-2p5g youhua-pt1500-h01-2p5g_defconfig
make O=output/youhua-pt1500-h01-2p5g -j"$(nproc)"
```

| 项目 | 值 |
| --- | --- |
| Defconfig | `youhua-pt1500-h01-2p5g_defconfig` |
| 设备树 | `rtl9617c-youhua-pt1500-h01-2p5g` |

## 构建发布镜像

```sh
./build.sh youhua-pt1500-h01-2p5g
```

已有前置输出时，可以单独执行某个阶段：

```sh
./build.sh youhua-pt1500-h01-2p5g bl33
./build.sh youhua-pt1500-h01-2p5g pack
./build.sh youhua-pt1500-h01-2p5g verify
```

生成的文件位于 `output/youhua-pt1500-h01-2p5g/`：

- `u-boot-dtb.bin`：带设备树的 U-Boot 镜像。
- `bl33.bin`：压缩的自解压 BL33 镜像。
- `youhua-pt1500-h01-2p5g.fip.bin`：重建后的 FIP slot 镜像。
- `youhua-pt1500-h01-2p5g.boot.bin`：完整 boot 分区镜像（2 MiB）。
- `youhua-pt1500-h01-2p5g.manifest.json`：payload 和输出文件的摘要。

发布流程会保留原厂 BL2 和 BL31 payload，替换 BL33，重建 FIP 证书链，写入两个 FIP slot 并校验结果。分区布局和 FIP 偏移见 `tools/release/README.md`。

## 刷写方法

### 注意事项

刷写 U-Boot 前请先备份分区。强制刷写可能导致设备变砖，刷写前请确认机型和镜像匹配，风险由操作者自行承担。

### 通过 Web failsafe 更新 U-Boot（推荐）

适用于设备已能正常进入 U-Boot Web failsafe 的情况：

1. 进入 Web failsafe，打开「分区备份」，导出 `boot`（mtd0）留底。
2. 打开「更新 U-Boot」，选择完整的 `youhua-pt1500-h01-2p5g.boot.bin`（2 MiB），不要选 `.fip.bin`。
3. 等待写入与回读校验完成，期间不要断电。
4. 重启，Web failsafe 机型名应显示 `Youhua PT1500-H01`。

写入顺序为 fip1 → fip0 → GPT → 尾部保留区，中断时至少保留一个可启动 slot。写入前会校验镜像尺寸、双 FIP 自洽性、GPT CRC，以及 GPT / BL2 / BL31 / 保留字节是否与设备当前一致；校验不通过时不会写入任何字节。

### 通过 migration 工具刷写

https://github.com/lyq1996/rtl9617c-migration-tools

### 通过 BL2 XModem 刷写

适用于设备已无法进入 U-Boot 的情况。先将包含 U-Boot 的 FIP 镜像写入 fip0 slot，然后通过 fip0 中的 U-Boot 刷写完整的 `youhua-pt1500-h01-2p5g.boot.bin`。

0. 上电。
1. 启动过程中持续按 `?????`。
2. 输入 `M`。
3. 输入 `F`。
4. 通过 XModem 上传 `youhua-pt1500-h01-2p5g.fip.bin`。
5. 等待设备自动重启。
6. 进入 U-Boot 后打开 Web failsafe，在 U-Boot 更新页面上传完整的 `youhua-pt1500-h01-2p5g.boot.bin`。

**注意**

某些情况下设备会从 fip1 而不是 fip0 启动，需要重新上电以从 fip0 启动。