# scp079-boot

- 如果对您的systemd无效或出错，请根据您的登录管理器来进行适配！谢谢查看！

`scp079-boot` 是一个 Linux TTY 启动动画程序。它会在本地控制台输出 SCP-079 / OLD AI 风格的绿色终端动画、真实主机信息、模拟收容状态和虚构的攻击反制分页。

这个程序只做视觉输出：不进行网络访问，不执行攻击，不修改系统权限。

## 特性

- 纯 C17 编写
- 面向 Linux TTY / systemd 启动流程
- 支持 SCP-079 / OLD AI 大标题字符画
- 分页显示启动、主机遥测、SCP 档案、模拟攻击反制和最终终端状态
- 读取本机 `/proc`、`/sys`、`/etc/os-release` 等信息用于显示
- 启动动画期间忽略 `Ctrl+C`、`Ctrl+\`、`Ctrl+Z`
- 通过 systemd oneshot 服务接入启动流程

## 依赖

Arch Linux：

```bash
sudo pacman -S --needed gcc make systemd
```

Debian / Ubuntu：

```bash
sudo apt update
sudo apt install build-essential make systemd
```

Fedora：

```bash
sudo dnf install gcc make systemd
```

## 编译

```bash
make clean
make
```

也可以直接手动编译：

```bash
gcc -O2 -std=c17 -Wall -Wextra -Wpedantic -Werror \
        -o scp079-boot \
        src/scp079-boot.c
```

## 本地预览

```bash
./scp079-boot
```

注意：普通终端里预览不会完全等同于 TTY1 开机效果，最终显示效果建议在真实 TTY 上测试。

## 安装

```bash
sudo make install
sudo systemctl daemon-reload
sudo systemctl enable scp079-boot.service
```

重启后，动画会在登录界面之前尝试输出到 `/dev/tty1`：

```bash
sudo reboot
```

## 卸载

```bash
sudo systemctl disable --now scp079-boot.service
sudo make uninstall
sudo systemctl daemon-reload
```

## 故障恢复

如果开机时登录界面没有出现，可以尝试切换到其他 TTY：

```text
Ctrl + Alt + F2
```

登录后禁用动画服务：

```bash
sudo systemctl disable --now scp079-boot.service
sudo systemctl daemon-reload
```

如果所有 TTY 都无法登录，可以在 GRUB 启动参数末尾临时添加：

```text
systemd.mask=scp079-boot.service
```

然后启动系统，再禁用服务。

## systemd 服务说明

安装后会放置：

```text
/usr/local/bin/scp079-boot
/usr/local/libexec/scp079-boot-run
/etc/systemd/system/scp079-boot.service
```

`scp079-boot-run` 会显式把标准输入、标准输出和标准错误绑定到 `/dev/tty1`，这样比直接在 unit 里使用 `StandardOutput=tty` 更稳。

## 许可协议

本项目使用 MIT License。详见 `LICENSE`。
