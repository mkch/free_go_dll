# free_go_dll

`free_go_dll` 是一个仅头文件（single-header）的 Windows C 工具，用于在宿主进程中更安全地卸载 Go 编译出的 DLL。

## 背景

Go 的 `-buildmode=c-shared` 生成的 DLL 在 `FreeLibrary` 时，可能仍有 Go runtime 创建的线程继续运行。直接卸载 DLL 会带来访问已卸载内存的风险。

本仓库提供的 `FreeGoDll(HMODULE hGoDll)` 处理流程是：

1. 先调用 DLL 自己导出的清理函数（例如 `OnUnload`）。
2. 枚举当前进程线程，识别起始地址属于目标 DLL 的线程并终止。
3. 最后调用 `FreeLibrary(hGoDll)`。

## 适用范围

- 仅支持 Windows。
- 目标是避免 Go DLL 卸载时导致的进程崩溃。
- API 形式：`free_go_dll.h` 中的 `static BOOL FreeGoDll(HMODULE hGoDll)`。

## 快速使用

将 `free_go_dll.h` 放到你的 C/C++ 工程并 `#include`：

```c
#include "free_go_dll.h"

typedef void(*FOnUnload)();

HMODULE h = LoadLibraryA("mylib.dll");
FOnUnload onUnload = (FOnUnload)GetProcAddress(h, "OnUnload");

if (onUnload != NULL) {
	onUnload();
}

if (!FreeGoDll(h)) {
	// error handling
}
```

完整示例见 `testcase/testdata/exe.c`。

## 运行测试

仓库包含一个集成测试，会：

1. 构建 Go DLL（`dll.go`）。
2. 构建 C 可执行文件（`exe.c`，依赖 `gcc`）。
3. 多次加载/卸载 DLL 并验证输出。

在 `testcase` 目录执行：

```powershell
go test -v
```

## 许可

见 `LICENSE`。

