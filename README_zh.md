# DisplaySleeper for macOS & Windows

原生显示器休眠/唤醒检测模块，适用于 Electron 应用，支持 macOS 和 Windows。

## 功能特性

- 🔔 实时监听显示器休眠和唤醒事件
- 🔍 查询当前显示器电源状态
- ⚡ 基于 IOKit 的原生实现
- 🧵 线程安全的事件回调
- 📦 TypeScript 类型支持

## 安装

```bash
npm install
```

## 项目结构

```
.
├── src/
│   └── index.ts              # TypeScript API 接口
├── displaysleeper.cc         # C++ 原生实现
├── binding.gyp               # node-gyp 构建配置
├── package.json
└── tsconfig.json
```

## 使用示例

```typescript
import displaySleeper from "displaysleeper";

// 监听显示器休眠事件
displaySleeper.on("sleep", () => {
  console.log("显示器已休眠");
});

// 监听显示器唤醒事件
displaySleeper.on("wake", () => {
  console.log("显示器已唤醒");
});

// 查询当前显示器状态
async function checkDisplayState() {
  const isAsleep = await displaySleeper.isDisplayAsleep();
  console.log(`显示器当前状态: ${isAsleep ? "休眠" : "唤醒"}`);
}
```

## 在 Electron 中使用

```typescript
import { app } from "electron";
import displaySleeper from "displaysleeper";

app.whenReady().then(() => {
  displaySleeper.on("sleep", () => {
    // 显示器休眠时暂停某些任务
    console.log("Display went to sleep");
  });

  displaySleeper.on("wake", () => {
    // 显示器唤醒时恢复任务
    console.log("Display woke up");
  });
});
```

## API 文档

### Events

#### `sleep`

显示器进入休眠状态时触发。

```typescript
displaySleeper.on('sleep', () => void);
```

#### `wake`

显示器从休眠状态唤醒时触发。

```typescript
displaySleeper.on('wake', () => void);
```

### Methods

#### `isDisplayAsleep(): Promise<boolean>`

异步查询当前显示器是否处于休眠状态。

**返回值:** Promise<boolean> - 如果显示器休眠返回 `true`，否则返回 `false`。

```typescript
const isAsleep = await displaySleeper.isDisplayAsleep();
```

## 构建

```bash
# 编译 TypeScript
npm run build

# 重新编译原生模块
npm run rebuild

# 清理构建文件
npm run clean
```

## 技术细节

### macOS 实现原理

模块使用 IOKit 框架监听系统电源管理事件：

1. **IORegisterForSystemPower**: 注册电源状态变化回调
2. **IONotificationPort**: 在独立线程中运行 RunLoop 接收通知
3. **N-API ThreadSafeFunction**: 将原生事件安全地传递到 JavaScript

### 监听的系统事件

**macOS (IOKit):**

- `kIOMessageDeviceWillPowerOff`: 显示器即将休眠
- `kIOMessageCanDevicePowerOff`: 显示器可以休眠
- `kIOMessageDeviceHasPoweredOn`: 显示器已唤醒

**Windows (Power Management):**

- `PBT_APMPOWERSTATUSCHANGE`: 电源状态变化
- `PBT_APMRESUMEAUTOMATIC`: 系统自动恢复
- `GUID_CONSOLE_DISPLAY_STATE`: 显示器状态变化 (0=关闭, 1=开启, 2=变暗)

## 系统要求

- **macOS**: 10.13+
- **Windows**: Windows 7+
- Node.js 16+
- Electron 20+ (可选)

## 平台差异

### macOS

- 使用 IOKit 框架直接监听显示器电源事件
- 精确的休眠/唤醒事件通知
- 实时查询显示器电源状态

### Windows

- 使用 Windows Power Management API
- 监听 `GUID_CONSOLE_DISPLAY_STATE` 电源设置变化
- 通过消息窗口接收电源广播事件

## License

MIT
