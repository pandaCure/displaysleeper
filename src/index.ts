import { EventEmitter } from "events";
import bindings from "bindings";

/**
 * @interface DisplaySleeperNative
 * @description Defines the shape of the native C++ addon.
 */
interface DisplaySleeperNative {
  /**
   * Starts the native listeners for display power events.
   * @param callback - The function to call when a power event occurs.
   */
  start(callback: (isAsleep: boolean) => void): void;

  /**
   * Synchronously queries the current display power state.
   * @returns {boolean} - True if the display is asleep, false otherwise.
   */
  isDisplayAsleep(): boolean;
}

// Load the compiled native addon
const native: DisplaySleeperNative = bindings("displaysleeper.node");

// This uses declaration merging to add strongly-typed event listeners
// to our DisplaySleeper class. This gives users autocompletion and
// type checking for 'sleep' and 'wake' events.
declare interface DisplaySleeper {
  on(event: "sleep", listener: () => void): this;
  on(event: "wake", listener: () => void): this;

  addListener(event: "sleep", listener: () => void): this;
  addListener(event: "wake", listener: () => void): this;

  once(event: "sleep", listener: () => void): this;
  once(event: "wake", listener: () => void): this;

  removeListener(event: "sleep", listener: () => void): this;
  removeListener(event: "wake", listener: () => void): this;

  emit(event: "sleep"): boolean;
  emit(event: "wake"): boolean;
}

/**
 * @class DisplaySleeper
 * @extends EventEmitter
 * @description Provides an interface to detect display sleep and wake events.
 */
class DisplaySleeper extends EventEmitter {
  private isInitialized = false;

  /**
   * Starts the native listeners. This is called automatically
   * when the first event listener is added.
   * @private
   */
  private initialize(): void {
    if (this.isInitialized) {
      return;
    }

    // This callback is passed to the C++ addon.
    // It will be invoked from a background thread via a ThreadSafeFunction.
    const eventCallback = (isAsleep: boolean): void => {
      if (isAsleep) {
        this.emit("sleep");
      } else {
        this.emit("wake");
      }
    };

    native.start(eventCallback);
    this.isInitialized = true;
  }

  // We override addListener to automatically start the native listeners
  // on demand, preventing the addon from running when not needed.
  public addListener(eventName: "sleep" | "wake", listener: () => void): this {
    this.initialize();
    super.addListener(eventName, listener);
    return this;
  }

  // 'on' is an alias for 'addListener' in EventEmitter.
  public on(eventName: "sleep" | "wake", listener: () => void): this {
    return this.addListener(eventName, listener);
  }

  /**
   * Asynchronously checks if the display is currently asleep.
   * * @remarks
   * On Windows, this state is based on the last received event.
   * On macOS, this queries the system IOKit service directly.
   * * @returns {Promise<boolean>} A promise that resolves to true if the display is asleep.
   */
  public async isDisplayAsleep(): Promise<boolean> {
    // Wrap the synchronous native call in a Promise to maintain a consistent async API.
    return Promise.resolve(native.isDisplayAsleep());
  }
}

// Export a singleton instance so that the native listeners are only ever
// set up once for the entire application.
const displaySleeper = new DisplaySleeper();
export default displaySleeper;
