# DisplaySleeper for macOS & Windows

A native display sleep/wake detection module for Electron applications, supporting both macOS and Windows.

## Features

- 🔔 Real-time event listener for display sleep and wake
- 🔍 Query the current display power status
- ⚡ Native implementation based on IOKit and Win32
- 🧵 Thread-safe event callbacks (N-API)
- 📦 Full TypeScript support

## Installation

```bash
npm install
```

## Project Structure

```
.
├── src/
│   └── index.ts              # TypeScript API Interface
├── displaysleeper.cc         # C++ Native Implementation
├── binding.gyp               # node-gyp Build Configuration
├── package.json
└── tsconfig.json
```

## Usage Example

```typescript
import displaySleeper from "displaysleeper";

// Listen for the display sleep event
displaySleeper.on("sleep", () => {
  console.log("Display has gone to sleep");
});

// Listen for the display wake event
displaySleeper.on("wake", () => {
  console.log("Display has woken up");
});

// Query the current display state
async function checkDisplayState() {
  const isAsleep = await displaySleeper.isDisplayAsleep();
  console.log(`Current display state: ${isAsleep ? "Asleep" : "Awake"}`);
}
```

## Usage with Electron

```typescript
import { app } from "electron";
import displaySleeper from "displaysleeper";

app.whenReady().then(() => {
  displaySleeper.on("sleep", () => {
    // Pause certain tasks when the display sleeps
    console.log("Display went to sleep");
  });

  displaySleeper.on("wake", () => {
    // Resume tasks when the display wakes up
    console.log("Display woke up");
  });
});
```

## API Documentation

### Events

#### `sleep`

Fired when the display enters a sleep state.

```typescript
displaySleeper.on('sleep', () => void);
```

#### `wake`

Fired when the display wakes up from a sleep state.

```typescript
displaySleeper.on('wake', () => void);
```

### Methods

#### `isDisplayAsleep(): Promise<boolean>`

Asynchronously queries whether the display is currently in a sleep state.

**Returns:** `Promise<boolean>` - Resolves to `true` if the display is asleep, otherwise `false`.

```typescript
const isAsleep = await displaySleeper.isDisplayAsleep();
```

## Building

```bash
# Compile TypeScript
npm run build

# Recompile the native addon
npm run rebuild

# Clean build artifacts
npm run clean
```

## Technical Details

### macOS Implementation Principle

The module uses the IOKit framework to listen for system power management events:

1.  **IORegisterForSystemPower**: Registers a callback for power state changes.
2.  **IONotificationPort**: Runs a RunLoop on a separate thread to receive notifications.
3.  **N-API ThreadSafeFunction**: Safely passes native events to the JavaScript main thread.

### Listened System Events

**macOS (IOKit):**

- `kIOMessageDeviceWillPowerOff`: Display is about to sleep
- `kIOMessageCanDevicePowerOff`: Display can sleep
- `kIOMessageDeviceHasPoweredOn`: Display has powered on

**Windows (Power Management):**

- `PBT_APMPOWERSTATUSCHANGE`: Power status has changed
- `PBT_APMRESUMEAUTOMATIC`: System is resuming automatically
- `GUID_CONSOLE_DISPLAY_STATE`: Console display state has changed (0=Off, 1=On, 2=Dimmed)

## System Requirements

- **macOS**: 10.13+
- **Windows**: Windows 7+
- Node.js 16+
- Electron 20+ (Optional)

## Platform Differences

### macOS

- Uses the IOKit framework to directly listen for display power events.
- Provides precise sleep/wake event notifications.
- Supports real-time querying of the display's power state.

### Windows

- Uses the Windows Power Management API.
- Listens for `GUID_CONSOLE_DISPLAY_STATE` power setting changes.
- Receives power broadcast events via a message-only window.

## License

MIT
