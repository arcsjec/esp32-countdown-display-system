# ARC SJEC - 36-Hour Countdown Display System (ESP32 + Dual P10 Matrix)
## Project Documentation

---

## 1. Project Title Page

| Field | Details |
|---|---|
| **Project Title** | 36-Hour Event Countdown Display Using ESP32 and 2x P10 Matrix |
| **Developed By** | Members of ARC-SJEC |
| **Club** | Automation and Robotics Club (ARC-SJEC) |
| **Institution** | St. Joseph Engineering College (SJEC), Mangaluru |
| **Department** | Electronics / Robotics |
| **Year** | 2025-2026 |

---

## 2. Abstract

This project implements a large-format **36-hour countdown timer** using an ESP32 and **two P10 LED matrix display panels**. The system is intended for hackathons, competitions, and institutional events where a highly visible live countdown is required.

The timer starts from 36:00:00 and updates in real time on dual P10 panels. It supports command-based control through both USB serial and Bluetooth serial (HC-05 on `Serial2`) with commands such as `START`, `STOP`, and `RESET`. The ESP32 synchronizes system time through NTP over Wi-Fi and stores state in non-volatile preferences memory so countdown data persists across restarts.

Additional command support is provided for Wi-Fi credential configuration, credential clearing, and SSID viewing, making the system practical for repeated deployment across different event venues.

---

## 3. Problem Statement

Event organizers often need a clear and reliable long-duration countdown display, but common limitations include:

- Small displays that are not visible in large halls.
- Lack of remote control for quick timer operations.
- Loss of timer state during accidental reboot or power fluctuation.
- Manual reconfiguration effort when Wi-Fi networks change by venue.

A robust countdown system was needed to provide high visibility, easy control, and reliable operation for time-bound events.

---

## 4. Objectives

1. Build a real-time countdown system starting from **36 hours**.
2. Display timer on **2 P10 matrix panels** for high visibility.
3. Provide remote command interface via Bluetooth and Serial.
4. Synchronize clock through NTP for accurate time base.
5. Persist countdown start state using ESP32 Preferences memory.
6. Allow Wi-Fi credential update without firmware reflashing.
7. Make the system reusable for hackathons and similar events.

---

## 5. System Overview

```
┌──────────────────────────────────────────────────────────────────┐
│                             INPUTS                               │
│  ┌─────────────────────────────┐   ┌───────────────────────────┐ │
│  │ USB Serial Commands         │   │ Bluetooth Commands (HC-05)│ │
│  │ START / STOP / RESET / WIFI │   │ START / STOP / RESET / ...│ │
│  └──────────────┬──────────────┘   └─────────────┬─────────────┘ │
└─────────────────┼──────────────────────────────────┼───────────────┘
                  │                                  │
                  └────────────────┬─────────────────┘
                                   ▼
┌──────────────────────────────────────────────────────────────────┐
│                      CONTROLLER / PROCESSING                     │
│                               ESP32                              │
│                                                                  │
│ - Wi-Fi connect + NTP time sync                                  │
│ - Preferences storage (timer + Wi-Fi credentials)                │
│ - Countdown state machine                                         │
│ - DMD scan interrupt for smooth P10 refresh                      │
└────────────────────────────────┬─────────────────────────────────┘
                                 │
┌────────────────────────────────▼─────────────────────────────────┐
│                              OUTPUT                              │
│                    2x P10 LED Matrix Display (HH:MM:SS)          │
│                      Large-format event countdown                 │
└───────────────────────────────────────────────────────────────────┘
```

| Layer | Components |
|---|---|
| Input | USB Serial, Bluetooth serial commands |
| Controller | ESP32 application logic |
| Time Source | NTP (`pool.ntp.org`) + Unix time |
| Storage | Preferences (`wifi`, `timer` namespaces) |
| Display | 2 P10 panels driven via DMD32 |

---

## 6. Components Used

### 6.1 Hardware

| # | Component | Quantity | Purpose |
|---|---|---:|---|
| 1 | ESP32 Dev Board | 1 | Main controller and communication hub |
| 2 | P10 LED Matrix Panel | 2 | Real-time countdown display |
| 3 | HC-05 Bluetooth Module | 1 | Wireless command interface |
| 4 | 5V Regulated Power Supply | 1 | Power for ESP32 and P10 panels |
| 5 | Interconnect wiring / headers | As needed | Signal and power routing |
| 6 | Mounting frame / enclosure | 1 | Event-ready setup and protection |

### 6.2 Software / Libraries

| # | Library | Purpose |
|---|---|---|
| 1 | `WiFi.h` | Network connectivity |
| 2 | `time.h` | NTP and time handling |
| 3 | `Preferences.h` | Non-volatile key-value storage |
| 4 | `DMD32.h` | P10 matrix control |
| 5 | `Arial_black_16.h` | Display font rendering |

---

## 7. Hardware Setup

### 7.1 Display Configuration

| Parameter | Value |
|---|---|
| Horizontal panels (`PANELS_X`) | 2 |
| Vertical panels (`PANELS_Y`) | 1 |
| Display format | `HH:MM:SS` |
| Countdown duration | 36 hours (`129600` seconds) |

### 7.2 Bluetooth Interface Configuration

| Parameter | Value |
|---|---|
| Serial port | `Serial2` |
| RX pin | GPIO16 |
| TX pin | GPIO17 |
| Baud rate | 9600 |

### 7.3 Timer Refresh Mechanism

- A hardware timer interrupt repeatedly calls `dmd.scanDisplayBySPI()`.
- This ensures stable multiplexing and smooth display output.
- Timer alarm period in firmware is configured at 300 microseconds.

---

## 8. Software / Code Structure

### 8.1 Important Constants and State

| Name | Value / Type | Purpose |
|---|---|---|
| `COUNTDOWN_SECONDS` | `36 * 60 * 60` | Total countdown duration |
| `startTime` | `time_t` | Unix timestamp at countdown start |
| `isRunning` | `bool` | Countdown active/inactive state |
| `shouldReset` | `bool` | Deferred safe reset flag |
| `wifiSSID`, `wifiPassword` | `String` | Active Wi-Fi credentials |
| `customWiFiConfigured` | `bool` | Whether custom Wi-Fi is stored |

### 8.2 Core Functions

| Function | Description |
|---|---|
| `setupWiFi()` | Loads stored/default credentials and attempts Wi-Fi connection |
| `syncTime()` | Synchronizes system clock using NTP |
| `loadStoredTime()` | Restores countdown start timestamp from preferences |
| `storeStartTime()` | Stores countdown start time safely |
| `safeClearStoredTime()` | Clears saved timer state safely |
| `dmdTime()` | Formats and displays remaining time |
| `blinkZero()` | Blinks `00:00:00` after countdown completion |
| `processCommand()` | Parses and executes control/configuration commands |

### 8.3 Command Interface

| Command | Function |
|---|---|
| `START` | Starts countdown from current synchronized time |
| `STOP` | Stops active countdown |
| `RESET` | Clears start state and restores 36-hour display |
| `WIFI ssid,password` | Stores custom Wi-Fi credentials |
| `CLEARWIFI` | Removes custom credentials and restores defaults |
| `SSID VIEW` | Shows active SSID currently in use |

Unknown commands receive an `Unknown Command.` response.

---

## 9. Working Principle

### 9.1 Boot and Initialization Sequence

1. ESP32 starts Serial and Bluetooth serial channels.
2. Device loads Wi-Fi credentials from preferences (custom or default).
3. ESP32 attempts Wi-Fi connection.
4. On network availability, clock is synchronized via NTP.
5. Stored timer start time is loaded from preferences.
6. DMD scanning interrupt is enabled for continuous display refresh.

### 9.2 Countdown Logic

1. On `START`, system stores current Unix time in `startTime`.
2. Remaining time is computed as:
   `COUNTDOWN_SECONDS - (currentTime - startTime)`
3. Remaining value is displayed in `HH:MM:SS` format.
4. When elapsed time reaches 36 hours, display enters blinking `00:00:00` mode.

### 9.3 Reset and Persistence

- `RESET` clears running state and removes saved `startTime`.
- On restart/power cycle, if `startTime` exists in storage, countdown resumes automatically.
- This behavior prevents event timer loss after accidental reset.

### 9.4 Multi-Interface Control

- USB Serial and Bluetooth share the same command processor.
- Bluetooth messages are acknowledged back over `Serial2`.
- Command queueing via `btCommandPending` avoids conflicting reads.

---

## 10. Results / Output

### 10.1 Functional Verification

| Test Case | Expected Behavior | Outcome |
|---|---|---|
| Initial power-on | Display shows `36:00:00` when not running | Successful |
| START command | Countdown begins and updates every second | Successful |
| STOP command | Countdown pauses | Successful |
| RESET command | Timer state cleared; display reset to 36 hours | Successful |
| Countdown completion | `00:00:00` blinking indication | Successful |
| Reboot during running timer | Countdown resumes from stored state | Successful |
| Bluetooth command control | Commands processed and acknowledged | Successful |
| Wi-Fi credential update | New credentials saved for next boot | Successful |

### 10.2 Deployment Suitability

The system is suitable for:

- Hackathons (36-hour continuous countdown)
- Coding competitions
- Innovation events
- Workshops requiring a central visible timer

---

## 11. Technical Review - Correctness Assessment

| # | Observation | Status |
|---|---|---|
| 1 | Timebase logic correctly uses Unix timestamps for robust elapsed-time math | Correct |
| 2 | Countdown state persistence via preferences supports recovery after reboot | Correct |
| 3 | Shared command processor for Serial and Bluetooth simplifies maintenance | Correct |
| 4 | Hardware timer ISR ensures stable P10 refresh behavior | Correct |
| 5 | Wi-Fi credential management commands improve field configurability | Correct |
| 6 | NTP sync loop waits until time is available, which is reliable but can block if network is unavailable | Minor improvement note |

**Overall verdict:** The implementation is reliable, event-ready, and well-suited for long-duration countdown display use cases.

---

## 12. Applications

- 24/36/48-hour hackathons.
- Technical fest event timers.
- Stage countdowns for competitions.
- Examination or workshop timed displays.
- Industrial shift or maintenance countdown boards.

---

## 13. Future Improvements

| # | Improvement | Description |
|---|---|---|
| 1 | Offline RTC Backup | Add DS3231 module for fallback when Wi-Fi/NTP is unavailable |
| 2 | Web Dashboard | Add ESP32 web UI for start/stop/reset and status monitoring |
| 3 | Multi-Preset Durations | Support selectable durations (12h, 24h, 36h, custom) |
| 4 | Audible Alert | Add buzzer/alarm when countdown ends |
| 5 | Auto-Reconnect Strategy | Improve non-blocking Wi-Fi/NTP retry logic |
| 6 | Brightness Control | Auto-adjust panel brightness based on ambient light |
| 7 | Event Label Display | Alternate between event name and countdown timer |
| 8 | OTA Firmware Update | Simplify maintenance across repeated deployments |

---

## 14. Conclusion

The 36-hour countdown system using ESP32 and dual P10 matrix displays was successfully developed and validated for hackathons and event environments. The project delivers a clear, high-visibility timer with robust control options via Bluetooth and Serial, along with persistent state storage for operational reliability.

By combining NTP-based time synchronization, non-volatile configuration storage, and interrupt-driven display refresh, the system provides a practical and scalable platform for professional event timing applications.

---

*Documentation prepared for ARC-SJEC project records | St. Joseph Engineering College, Mangaluru*