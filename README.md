# simple_dev — Linux 字符设备驱动

一个用于验证 Linux 驱动工程闭环的简单字符设备驱动，支持 read / write / ioctl 操作，附带完整的用户态测试程序。

---

## 目录结构

```
simple_driver/
├── simple_dev.c      # 内核模块源码
├── test_driver.c     # 用户态测试程序源码
├── Makefile          # 构建规则
└── build/            # 编译产物（自动生成，不纳入版本控制）
```

---

## 环境要求

| 项目 | 要求 |
|------|------|
| 操作系统 | Linux（已在 Ubuntu 20.04 验证） |
| 内核版本 | 5.x（已在 5.15.0 验证） |
| 内核头文件 | `linux-headers-$(uname -r)` |
| 编译工具 | `gcc`、`make` |
| 权限 | `sudo`（加载 / 卸载模块需要） |

安装内核头文件（如尚未安装）：

```bash
sudo apt install linux-headers-$(uname -r)
```

---

## 快速开始

### 1. 编译

```bash
make
```

编译完成后，所有产物位于 `build/` 目录：

```
build/
├── simple_dev.ko     # 内核模块
├── simple_dev.o
├── simple_dev.mod.c
├── simple_dev.mod.o
├── Module.symvers
└── modules.order
```

### 2. 编译并构建测试程序

```bash
make test
```

在执行 `make` 之后，额外编译用户态测试程序 `test_driver`。

### 3. 加载驱动

```bash
sudo insmod build/simple_dev.ko
```

加载成功后，内核会自动创建设备节点 `/dev/simple_dev`。

验证加载状态：

```bash
lsmod | grep simple_dev
ls -l /dev/simple_dev
```

### 4. 运行测试

```bash
sudo chmod 666 /dev/simple_dev   # 开放读写权限（仅测试环境）
./test_driver
```

预期输出：

```
[TEST] Opening /dev/simple_dev
[TEST] Writing: "Hello, Linux Driver!"
[TEST] Wrote 20 bytes
[TEST] GETLEN = 20
[TEST] Read 20 bytes: "Hello, Linux Driver!"
[TEST] PASS: write/read round-trip OK
[TEST] Buffer cleared
[TEST] GETLEN after clear = 0 (expect 0)
[TEST] Done.
```

### 5. 卸载驱动

```bash
sudo rmmod simple_dev
```

### 6. 清理编译产物

```bash
make clean
```

删除 `build/` 目录及 `test_driver` 可执行文件，源码树恢复干净状态。

---

## 驱动接口说明

### 设备节点

```
/dev/simple_dev
```

驱动加载后由内核自动创建，卸载后自动删除。

### 文件操作

| 操作 | 说明 |
|------|------|
| `open` | 打开设备，记录调用进程 PID |
| `release` | 关闭设备 |
| `write` | 向内核缓冲区写入数据，最大 1024 字节 |
| `read` | 从内核缓冲区读取数据，支持 `lseek` 定位 |
| `lseek` | 支持 `SEEK_SET` / `SEEK_CUR` / `SEEK_END` |

### ioctl 命令

头文件中定义的 magic number 为 `'s'`，使用前需在用户程序中包含以下宏定义：

```c
#define SIMPLE_IOC_MAGIC  's'
#define SIMPLE_IOC_CLEAR  _IO(SIMPLE_IOC_MAGIC, 0)
#define SIMPLE_IOC_GETLEN _IOR(SIMPLE_IOC_MAGIC, 1, int)
```

| 命令 | 类型 | 说明 |
|------|------|------|
| `SIMPLE_IOC_CLEAR` | `_IO` | 清空内核缓冲区，数据长度归零 |
| `SIMPLE_IOC_GETLEN` | `_IOR` | 读取当前缓冲区中的数据长度（字节数） |

**示例：**

```c
int fd = open("/dev/simple_dev", O_RDWR);

// 写入数据
write(fd, "hello", 5);

// 获取数据长度
int len;
ioctl(fd, SIMPLE_IOC_GETLEN, &len);  // len == 5

// 清空缓冲区
ioctl(fd, SIMPLE_IOC_CLEAR);

close(fd);
```

---

## 内核日志

操作日志通过 `pr_info` 输出到内核日志，可使用 `dmesg` 查看：

```bash
sudo dmesg | grep simple_dev
```

典型输出：

```
simple_dev: loaded, major=237, /dev/simple_dev ready
simple_dev: opened by pid=1234
simple_dev: wrote 20 bytes
simple_dev: read 20 bytes
simple_dev: buffer cleared
simple_dev: closed by pid=1234
simple_dev: unloaded
```

---

## Makefile 目标一览

| 目标 | 命令 | 说明 |
|------|------|------|
| 编译驱动 | `make` | 编译内核模块到 `build/` |
| 编译全部 | `make test` | 编译内核模块 + 用户态测试程序 |
| 清理 | `make clean` | 删除 `build/` 和 `test_driver` |

---

## 技术说明

- **并发保护**：读写操作通过 `mutex` 保护，确保多进程访问安全。
- **内存管理**：内核缓冲区在模块加载时由 `kzalloc` 分配（1024 字节），卸载时由 `kfree` 释放。
- **设备注册**：使用 `alloc_chrdev_region` 动态分配主设备号，通过 `class_create` / `device_create` 自动生成设备节点。
- **构建隔离**：Makefile 使用 `M=build/ src=.` 将编译产物与源码完全分离。
