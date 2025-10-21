#include <napi.h>
#include <thread>
#include <atomic>

#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/pwr_mgt/IOPMLib.h>
#include <IOKit/IOMessage.h>
#include <IOKit/ps/IOPowerSources.h>
#elif _WIN32
#include <windows.h>
#include <powrprof.h>
#pragma comment(lib, "PowrProf.lib")
#endif

class DisplaySleeper : public Napi::ObjectWrap<DisplaySleeper> {
public:
    static Napi::Object Init(Napi::Env env, Napi::Object exports);
    DisplaySleeper(const Napi::CallbackInfo& info);
    ~DisplaySleeper();

private:
    static Napi::FunctionReference constructor;
    
    // Native methods
    void Start(const Napi::CallbackInfo& info);
    Napi::Value IsDisplayAsleep(const Napi::CallbackInfo& info);
    
    // Thread-safe callback for Node.js
    Napi::ThreadSafeFunction tsfn;
    
    // State tracking
    std::atomic<bool> isAsleep;
    std::atomic<bool> isRunning;
    std::thread monitorThread;
    
#ifdef __APPLE__
    // macOS specific - IO Power notification callback
    static void PowerCallback(
        void* refCon,
        io_service_t service,
        natural_t messageType,
        void* messageArgument
    );
    
    // IO Kit objects
    io_connect_t powerConnection;
    IONotificationPortRef notificationPort;
    io_object_t notifier;
    CFRunLoopRef runLoop;
#elif _WIN32
    // Windows specific - Message window for power notifications
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    HWND messageWindow;
    static DisplaySleeper* instance;
#endif
};

Napi::FunctionReference DisplaySleeper::constructor;

#ifdef _WIN32
DisplaySleeper* DisplaySleeper::instance = nullptr;
#endif

DisplaySleeper::DisplaySleeper(const Napi::CallbackInfo& info)
    : Napi::ObjectWrap<DisplaySleeper>(info),
      isAsleep(false),
      isRunning(false)
#ifdef __APPLE__
      ,powerConnection(IO_OBJECT_NULL),
      notificationPort(nullptr),
      notifier(IO_OBJECT_NULL),
      runLoop(nullptr)
#elif _WIN32
      ,messageWindow(nullptr)
#endif
{
#ifdef _WIN32
    instance = this;
#endif
}

DisplaySleeper::~DisplaySleeper() {
    isRunning = false;
    
#ifdef __APPLE__
    if (runLoop) {
        CFRunLoopStop(runLoop);
    }
    
    if (monitorThread.joinable()) {
        monitorThread.join();
    }
    
    if (notifier != IO_OBJECT_NULL) {
        IOObjectRelease(notifier);
    }
    
    if (notificationPort) {
        IONotificationPortDestroy(notificationPort);
    }
    
    if (powerConnection != IO_OBJECT_NULL) {
        IOServiceClose(powerConnection);
    }
#elif _WIN32
    if (messageWindow) {
        PostMessage(messageWindow, WM_QUIT, 0, 0);
    }
    
    if (monitorThread.joinable()) {
        monitorThread.join();
    }
    
    if (messageWindow) {
        DestroyWindow(messageWindow);
        messageWindow = nullptr;
    }
#endif
    
    if (tsfn) {
        tsfn.Release();
    }
}

#ifdef __APPLE__
void DisplaySleeper::PowerCallback(
    void* refCon,
    io_service_t service,
    natural_t messageType,
    void* messageArgument
) {
    DisplaySleeper* self = static_cast<DisplaySleeper*>(refCon);
    
    switch (messageType) {
        case kIOMessageDeviceWillPowerOff:
        case kIOMessageCanDevicePowerOff:
            // Display is going to sleep
            self->isAsleep = true;
            if (self->tsfn) {
                auto callback = [](Napi::Env env, Napi::Function jsCallback, bool* isAsleep) {
                    jsCallback.Call({Napi::Boolean::New(env, *isAsleep)});
                    delete isAsleep;
                };
                bool* sleepState = new bool(true);
                self->tsfn.BlockingCall(sleepState, callback);
            }
            break;
            
        case kIOMessageDeviceHasPoweredOn:
            // Display has woken up
            self->isAsleep = false;
            if (self->tsfn) {
                auto callback = [](Napi::Env env, Napi::Function jsCallback, bool* isAsleep) {
                    jsCallback.Call({Napi::Boolean::New(env, *isAsleep)});
                    delete isAsleep;
                };
                bool* sleepState = new bool(false);
                self->tsfn.BlockingCall(sleepState, callback);
            }
            break;
    }
}
#elif _WIN32
LRESULT CALLBACK DisplaySleeper::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_POWERBROADCAST) {
        DisplaySleeper* self = instance;
        if (self && self->tsfn) {
            if (wParam == PBT_APMPOWERSTATUSCHANGE || wParam == PBT_APMRESUMEAUTOMATIC) {
                // Check display state
                DWORD displayState = 0;
                if (CallNtPowerInformation(SystemPowerInformation, nullptr, 0, &displayState, sizeof(displayState)) == 0) {
                    bool newSleepState = (displayState == 0);
                    
                    if (self->isAsleep != newSleepState) {
                        self->isAsleep = newSleepState;
                        
                        auto callback = [](Napi::Env env, Napi::Function jsCallback, bool* isAsleep) {
                            jsCallback.Call({Napi::Boolean::New(env, *isAsleep)});
                            delete isAsleep;
                        };
                        bool* sleepState = new bool(newSleepState);
                        self->tsfn.BlockingCall(sleepState, callback);
                    }
                }
            } else if (wParam == PBT_POWERSETTINGCHANGE) {
                POWERBROADCAST_SETTING* setting = (POWERBROADCAST_SETTING*)lParam;
                
                // Monitor display state changes
                if (IsEqualGUID(setting->PowerSetting, GUID_CONSOLE_DISPLAY_STATE)) {
                    DWORD displayState = *((DWORD*)setting->Data);
                    bool newSleepState = (displayState == 0); // 0 = off, 1 = on, 2 = dimmed
                    
                    if (self->isAsleep != newSleepState) {
                        self->isAsleep = newSleepState;
                        
                        auto callback = [](Napi::Env env, Napi::Function jsCallback, bool* isAsleep) {
                            jsCallback.Call({Napi::Boolean::New(env, *isAsleep)});
                            delete isAsleep;
                        };
                        bool* sleepState = new bool(newSleepState);
                        self->tsfn.BlockingCall(sleepState, callback);
                    }
                }
            }
        }
        return TRUE;
    }
    
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}
#endif

void DisplaySleeper::Start(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    
    if (info.Length() < 1 || !info[0].IsFunction()) {
        Napi::TypeError::New(env, "Function expected").ThrowAsJavaScriptException();
        return;
    }
    
    if (isRunning) {
        return; // Already started
    }
    
    Napi::Function callback = info[0].As<Napi::Function>();
    
    // Create thread-safe function
    tsfn = Napi::ThreadSafeFunction::New(
        env,
        callback,
        "DisplaySleeperCallback",
        0,
        1,
        [](Napi::Env) {} // Finalizer
    );
    
    isRunning = true;
    
#ifdef __APPLE__
    // Register for display power notifications
    powerConnection = IORegisterForSystemPower(
        this,
        &notificationPort,
        PowerCallback,
        &notifier
    );
    
    if (powerConnection == IO_OBJECT_NULL) {
        Napi::Error::New(env, "Failed to register for power notifications")
            .ThrowAsJavaScriptException();
        return;
    }
    
    // Start run loop in a separate thread
    monitorThread = std::thread([this]() {
        runLoop = CFRunLoopGetCurrent();
        CFRunLoopAddSource(
            runLoop,
            IONotificationPortGetRunLoopSource(notificationPort),
            kCFRunLoopDefaultMode
        );
        
        CFRunLoopRun();
    });
#elif _WIN32
    // Create message window in a separate thread
    monitorThread = std::thread([this]() {
        // Register window class
        WNDCLASSEX wc = { 0 };
        wc.cbSize = sizeof(WNDCLASSEX);
        wc.lpfnWndProc = WindowProc;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.lpszClassName = L"DisplaySleeperMessageWindow";
        
        if (!RegisterClassEx(&wc)) {
            return;
        }
        
        // Create message-only window
        messageWindow = CreateWindowEx(
            0,
            L"DisplaySleeperMessageWindow",
            L"DisplaySleeper",
            0, 0, 0, 0, 0,
            HWND_MESSAGE,
            nullptr,
            GetModuleHandle(nullptr),
            nullptr
        );
        
        if (!messageWindow) {
            return;
        }
        
        // Register for power notifications
        HPOWERNOTIFY hNotify = RegisterPowerSettingNotification(
            messageWindow,
            &GUID_CONSOLE_DISPLAY_STATE,
            DEVICE_NOTIFY_WINDOW_HANDLE
        );
        
        // Message loop
        MSG msg;
        while (isRunning && GetMessage(&msg, nullptr, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        
        // Cleanup
        if (hNotify) {
            UnregisterPowerSettingNotification(hNotify);
        }
        
        UnregisterClass(L"DisplaySleeperMessageWindow", GetModuleHandle(nullptr));
    });
#endif
}

Napi::Value DisplaySleeper::IsDisplayAsleep(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    
#ifdef __APPLE__
    // First, return the tracked state if we're running
    if (isRunning) {
        return Napi::Boolean::New(env, isAsleep.load());
    }
    
    // Otherwise, try to query the system
    CFDictionaryRef assertionsStatus = nullptr;
    IOReturn result = IOPMCopyAssertionsStatus(&assertionsStatus);
    
    bool displayAsleep = false;
    
    if (result == kIOReturnSuccess && assertionsStatus) {
        CFNumberRef displaySleepValue = static_cast<CFNumberRef>(
            CFDictionaryGetValue(assertionsStatus, kIOPMAssertionTypeNoDisplaySleep)
        );
        
        if (displaySleepValue) {
            int value = 0;
            CFNumberGetValue(displaySleepValue, kCFNumberIntType, &value);
            displayAsleep = (value == 0);
        }
        
        CFRelease(assertionsStatus);
    }
    
    return Napi::Boolean::New(env, displayAsleep);
#elif _WIN32
    // Return tracked state if running
    if (isRunning) {
        return Napi::Boolean::New(env, isAsleep.load());
    }
    
    // Query current display state
    DWORD displayState = 0;
    SYSTEM_POWER_STATUS powerStatus;
    
    if (GetSystemPowerStatus(&powerStatus)) {
        // Check if display is likely off based on power status
        // This is a heuristic as Windows doesn't provide a direct API
        bool displayAsleep = false;
        
        // Try to get display state via DevicePowerState
        DISPLAY_DEVICE dd;
        ZeroMemory(&dd, sizeof(dd));
        dd.cb = sizeof(dd);
        
        if (EnumDisplayDevices(nullptr, 0, &dd, 0)) {
            // If we can enumerate, assume display is on
            displayAsleep = false;
        }
        
        return Napi::Boolean::New(env, displayAsleep);
    }
    
    return Napi::Boolean::New(env, false);
#else
    return Napi::Boolean::New(env, false);
#endif
}

Napi::Object DisplaySleeper::Init(Napi::Env env, Napi::Object exports) {
    Napi::Function func = DefineClass(env, "DisplaySleeper", {
        InstanceMethod("start", &DisplaySleeper::Start),
        InstanceMethod("isDisplayAsleep", &DisplaySleeper::IsDisplayAsleep)
    });
    
    constructor = Napi::Persistent(func);
    constructor.SuppressDestruct();
    
    exports.Set("DisplaySleeper", func);
    return exports;
}

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    return DisplaySleeper::Init(env, exports);
}

NODE_API_MODULE(displaysleeper, Init)