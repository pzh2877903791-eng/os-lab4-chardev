# Linux 内核字符设备驱动实验

本仓库为《操作系统原理》项目 4：Linux 内核字符设备驱动开发实验代码。

实验实现了一个最基础的 Linux 字符设备驱动 `mychardev`。驱动加载后会在 `/dev` 目录下创建设备节点 `/dev/mychardev`，用户态测试程序可以向该设备写入字符串，并再次读取该字符串，从而验证用户空间与内核空间之间的数据交互过程。

## 一、实验目标

本实验主要完成以下内容：

1. 搭建 Linux 内核模块开发环境；
2. 编写可加载内核模块；
3. 实现字符设备驱动基础框架；
4. 实现 `open`、`read`、`write`、`release` 等核心设备操作接口；
5. 自动创建 `/dev/mychardev` 设备节点；
6. 编写用户态测试程序验证读写功能；
7. 完成模块卸载与资源释放。

## 二、项目结构

```text
os-lab4-chardev
├── mychardev.c   # Linux 字符设备驱动源码
├── test.c        # 用户态测试程序
├── Makefile      # 内核模块编译脚本
├── .gitignore    # Git 忽略规则
└── README.md     # 项目说明文档
```

## 三、实验环境

本实验在 Ubuntu 虚拟机环境下完成。

示例环境如下：

```text
操作系统：Ubuntu 24.04
运行环境：VMware 虚拟机
编译工具：gcc、make
内核模块依赖：linux-headers-$(uname -r)
```

安装实验依赖：

```bash
sudo apt update
sudo apt install build-essential linux-headers-$(uname -r)
```

其中：

- `build-essential` 提供 `gcc`、`make` 等基础编译工具；
- `linux-headers-$(uname -r)` 提供当前 Linux 内核版本对应的头文件；
- 当前内核头文件用于编译可加载内核模块。

## 四、编译内核模块

进入项目目录：

```bash
cd ~/project/os-lab4-chardev
```

编译字符设备驱动模块：

```bash
make
```

编译成功后，会生成：

```text
mychardev.ko
```

其中：

```text
.ko = kernel object
```

表示 Linux 内核可以加载的模块文件。

## 五、加载驱动模块

使用 `insmod` 加载内核模块：

```bash
sudo insmod mychardev.ko
```

查看模块是否加载成功：

```bash
lsmod | grep mychardev
```

查看内核日志：

```bash
sudo dmesg | tail
```

正常情况下可以看到类似信息：

```text
mychardev: module loading
mychardev: registered successfully, major=xxx, minor=0
mychardev: device node /dev/mychardev created
```

这说明驱动模块已经成功加载到 Linux 内核中，并且已经完成字符设备注册和设备节点创建。

## 六、查看设备节点

驱动加载成功后，会自动创建字符设备节点：

```bash
ls -l /dev/mychardev
```

正常输出类似：

```text
crw------- 1 root root xxx, 0 ... /dev/mychardev
```

其中开头的 `c` 表示该文件是字符设备文件。

```text
c = character device
```

`/dev/mychardev` 不是普通文件，而是用户程序访问内核字符设备驱动的入口。

## 七、编译用户态测试程序

编译测试程序：

```bash
gcc test.c -o test
```

编译成功后会生成：

```text
test
```

该程序是普通用户态 C 程序，用于测试 `/dev/mychardev` 的读写功能。

## 八、运行测试程序

运行测试程序：

```bash
sudo ./test
```

测试程序会完成以下操作：

1. 打开 `/dev/mychardev`；
2. 向设备写入字符串；
3. 从设备读取字符串；
4. 打印读取结果；
5. 关闭设备。

正常输出示例：

```text
Device opened successfully: /dev/mychardev
Write to device: hello kernel, this is user program
Write bytes: 34
Read from device: hello kernel, this is user program
Read bytes: 34
Device closed successfully
```

如果写入内容和读取内容一致，说明字符设备驱动读写功能正常。

## 九、查看驱动运行日志

测试完成后，可以查看内核日志：

```bash
sudo dmesg | tail -20
```

正常情况下可以看到类似信息：

```text
mychardev: device opened
mychardev: received 34 bytes from user: hello kernel, this is user program
mychardev: sent 34 bytes to user
mychardev: device closed
```

这些日志说明用户态程序的 `open`、`write`、`read`、`close` 操作已经成功触发内核驱动中的对应函数。

## 十、卸载驱动模块

测试完成后，需要卸载驱动模块：

```bash
sudo rmmod mychardev
```

确认模块是否已经卸载：

```bash
lsmod | grep mychardev
```

如果没有输出，说明模块已经从内核中卸载。

确认设备节点是否已经删除：

```bash
ls -l /dev/mychardev
```

正常情况下会提示：

```text
ls: cannot access '/dev/mychardev': No such file or directory
```

这说明 `/dev/mychardev` 设备节点已经被成功删除。

清理编译生成文件：

```bash
make clean
```

## 十一、核心代码说明

### 1. 设备号

驱动中使用 `dev_t` 保存设备号：

```c
static dev_t dev_num;
```

Linux 中的设备号由主设备号和次设备号组成：

```text
主设备号 major：表示设备类型或对应的驱动程序
次设备号 minor：表示同一驱动下的具体设备实例
```

本实验中通过以下函数动态申请设备号：

```c
alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
```

### 2. 字符设备对象 cdev

驱动中使用 `struct cdev` 表示字符设备对象：

```c
static struct cdev my_cdev;
```

通过以下代码初始化并注册字符设备：

```c
cdev_init(&my_cdev, &my_fops);
my_cdev.owner = THIS_MODULE;
cdev_add(&my_cdev, dev_num, 1);
```

其中 `my_fops` 是字符设备操作函数表。

### 3. file_operations 操作函数表

`file_operations` 用于告诉 Linux 内核：当用户程序对设备文件执行 `open`、`read`、`write`、`close` 操作时，应该调用驱动中的哪个函数。

本实验中定义如下：

```c
static struct file_operations my_fops = {
    .owner = THIS_MODULE,
    .open = mychardev_open,
    .read = mychardev_read,
    .write = mychardev_write,
    .release = mychardev_release,
};
```

对应关系如下：

```text
用户程序 open   -> mychardev_open
用户程序 write  -> mychardev_write
用户程序 read   -> mychardev_read
用户程序 close  -> mychardev_release
```

### 4. 用户空间到内核空间的数据传递

用户程序执行 `write()` 时，会触发驱动中的 `mychardev_write()`。

驱动使用：

```c
copy_from_user(device_buffer, user_buffer, copy_len);
```

将用户空间中的字符串复制到内核空间缓冲区 `device_buffer` 中。

数据流如下：

```text
用户态 write_buffer
        ↓
copy_from_user
        ↓
内核态 device_buffer
```

### 5. 内核空间到用户空间的数据传递

用户程序执行 `read()` 时，会触发驱动中的 `mychardev_read()`。

驱动使用：

```c
copy_to_user(user_buffer, device_buffer + *offset, copy_len);
```

将内核空间缓冲区中的数据复制回用户空间。

数据流如下：

```text
内核态 device_buffer
        ↓
copy_to_user
        ↓
用户态 read_buffer
```

### 6. 设备节点创建

驱动加载时通过：

```c
class_create(...)
device_create(...)
```

自动创建 `/dev/mychardev` 设备节点。

用户态程序不需要直接调用内核函数，只需要访问 `/dev/mychardev` 这个设备文件即可。

## 十二、实验原理

本实验的核心链路如下：

```text
用户态测试程序 test.c
        ↓
open / write / read / close 系统调用
        ↓
/dev/mychardev 设备节点
        ↓
Linux 内核字符设备驱动 mychardev.ko
        ↓
file_operations 映射到驱动函数
        ↓
copy_from_user / copy_to_user 完成数据传递
```

可以理解为：

1. `mychardev.c` 编译生成 `mychardev.ko`；
2. `insmod` 将 `mychardev.ko` 加载进 Linux 内核；
3. 驱动模块申请设备号并注册字符设备；
4. 驱动模块自动创建 `/dev/mychardev` 设备节点；
5. 用户程序通过 `open/read/write/close` 访问 `/dev/mychardev`；
6. Linux 内核根据 `file_operations` 调用驱动中的对应函数；
7. 驱动通过 `copy_from_user` 和 `copy_to_user` 完成用户态与内核态的数据传递；
8. 实验结束后通过 `rmmod` 卸载模块并释放资源。

## 十三、常用命令汇总

### 编译驱动模块

```bash
make
```

### 加载驱动模块

```bash
sudo insmod mychardev.ko
```

### 查看模块

```bash
lsmod | grep mychardev
```

### 查看设备节点

```bash
ls -l /dev/mychardev
```

### 编译测试程序

```bash
gcc test.c -o test
```

### 运行测试程序

```bash
sudo ./test
```

### 查看内核日志

```bash
sudo dmesg | tail -20
```

### 卸载驱动模块

```bash
sudo rmmod mychardev
```

### 清理编译文件

```bash
make clean
```

## 十四、注意事项

1. 本实验需要在真实 Linux 内核环境或 Ubuntu 虚拟机中运行；
2. 不建议在 WSL2 中完成本实验，因为 WSL2 使用 Microsoft 定制内核，可能无法直接安装匹配的 `linux-headers`；
3. 加载和卸载内核模块需要管理员权限；
4. 实验结束后应及时使用 `rmmod` 卸载模块，避免内核资源残留；
5. 仓库中不上传 `.ko`、`.o`、`.mod.c` 等编译生成文件，只保留源码和说明文档；
6. 如果运行测试程序时提示权限不足，可以使用 `sudo ./test`。

## 十五、实验结果

本实验最终实现了一个基础 Linux 字符设备驱动。用户态测试程序可以成功打开 `/dev/mychardev`，向设备写入字符串，并从设备中读取相同字符串。

测试结果表明：

```text
写入字符串 == 读取字符串
```

说明字符设备驱动的 `write` 和 `read` 接口能够正常工作，用户空间与内核空间之间的数据传递成功。

## 十六、实验结论

本实验完成了 Linux 内核字符设备驱动的基本开发流程，包括内核模块编写、模块编译、模块加载、字符设备注册、设备节点创建、用户态测试以及模块卸载。

通过本实验，可以理解以下核心知识：

1. Linux 内核模块可以通过 `.ko` 文件动态加载进内核；
2. 字符设备驱动通过 `cdev` 注册到 Linux 内核；
3. `/dev/mychardev` 是用户态程序访问内核驱动的设备文件入口；
4. `file_operations` 建立了用户态系统调用与内核驱动函数之间的映射关系；
5. `copy_from_user` 和 `copy_to_user` 用于用户空间和内核空间之间的安全数据传递；
6. 驱动卸载时需要释放设备节点、设备类、字符设备对象和设备号，避免资源残留。

本实验加深了对 Linux 内核模块机制、字符设备驱动模型、系统调用、用户态与内核态隔离机制的理解。
