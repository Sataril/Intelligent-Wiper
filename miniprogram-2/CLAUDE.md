# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

**智能雨刷控制器（Smart Wiper Controller）** — 基于 OneNet IoT 平台的远程雨量监测与雨刷控制微信小程序。ESP8266 硬件端采集传感器数据，小程序通过 OneNet REST API 远程监控雨量并控制雨刷电机。

- WeChat Mini Program with **glass-easel** component framework
- Target base library: **3.16.1**
- AppID: `wxa71a02797578ee4a`
- OneNet Product ID: `Amd4lzW5w8`, Device: `dev-001`
- Theme: **Blue (#3d77ff)** — navigation bar, accents, canvas chart, cards

## Development

All development happens inside **WeChat DevTools**. No CLI toolchain, no npm, no build scripts.

- **`urlCheck` must be `false`** in `project.private.config.json` — OneNet API requests require it.
- Bottom **tabBar** switches between the 3 pages — text-only tabs.

## Architecture

### Centralized Polling (app.js)

**Only `app.js` communicates with OneNet for data queries.** It runs a single `setInterval` every **5 seconds** (synced with the microcontroller's upload rate). Pages do NOT make their own API calls for reading data — they read from `app.globalData.latestData`.

- `app.fetchGlobalData()` — the single OneNet query entry point. Called automatically every 5s and on app resume (`onShow`).
- `app.globalData.latestData` — processed data ready for page consumption: `{rainRaw, rainPercent, rainLevel, motorStatus, motorStatusLabel, isAutoMode, ctrlSignal, isOnline, lastUpdateTime}`
- `app.globalData.latestProperties` — raw key-value property map
- App pauses polling in `onHide`, resumes in `onShow`

### How Pages Get Data

Pages run a **lightweight UI timer** (setInterval every 5s) that only reads `app.globalData.latestData` and calls `setData()` — no network requests. Manual refresh (`onRefresh` on the home page) calls `app.fetchGlobalData()` directly to force an immediate OneNet query.

**Exception:** The control page directly calls `onenet.setDeviceProperty()` when the user changes mode or speed — these are write operations, not read polling.

### OneNet Communication (`utils/onenet.js`)

| Function | Purpose |
|----------|---------|
| `queryDeviceProperty()` | GET latest device properties |
| `setDeviceProperty(identifier, value)` | POST a property change to hardware |
| `queryDeviceStatus(limit)` | GET device online/offline status history |
| `isDeviceOnline()` | Returns `true` if latest status is `1` |
| `valueConverter(rawValue, type)` | Cast string values to JS types |

Auth info / Product ID are in the `CONFIG` object.

### OneNet Device Properties

| Identifier | Type | Range | Description |
|------------|------|-------|-------------|
| `rain` | int32 | 0–4096 | 传感器原始潮湿度值 |
| `Motor_Status` | int32 | 0–3 | 硬件端电机速度: 0=停止, 1=低速, 2=中速, 3=高速 |
| `SwitchSignal` | bool | true/false | `true`=自动模式, `false`=手动模式 |
| `CtrlSignal` | int32 | 0–3 | 小程序手动设定的电机速度 |

### Rain Display Logic

`rain` is a raw int32 sensor value (0–4096). `util.mapRainToPercent()` converts to 0-100% for display on home/control pages. The history page shows raw sensor values directly.

- **Home/Control pages**: Big text = percentage, small text = raw sensor value
- **History page**: Chart Y-axis = 0–4096, list = raw value, stats = raw max

Rain level thresholds (percent): <20% 无雨, 20–40% 小雨, 40–70% 中雨, >70% 大雨.

### Pages

| Page | Route | Purpose |
|------|-------|---------|
| 首页 | `pages/index/index` | Blue gradient hero card with big rain %, raw sensor value, rain level badge, progress bar. Device status card below. |
| 控制 | `pages/control/control` | Rain data (percent + raw), auto/manual mode switch, 4-speed slider + quick buttons. Sends write commands to OneNet. |
| 历史 | `pages/history/history` | Canvas 2D line chart (Y=0–4096 raw values), statistics (total/max raw/auto/manual), record list showing raw sensor values, clear confirmation modal. Max 50 records. |

### History Records

Stored in `wx.Storage` under key `'wiper_history'`. Each record: `{id, time, timeStr, rainRaw, motorStatus, isAutoMode, ctrlSignal}`. Deduplication: only skips records with the exact same `time` value (same millisecond). Max 50 entries.

### Navigation

Bottom `tabBar` in `app.json` with 3 text-only tabs. Navigation bar is blue (`#3d77ff`) with white text.

### Data Flow

```
ESP8266 + Sensors
  │  uploads rain (0-4096), Motor_Status, SwitchSignal periodically
  ▼
OneNet IoT Platform (iot-api.heclouds.com)
  │  REST API — ONE call every 5s from app.js
  ▼
app.js ── fetchGlobalData() every 5s
  │  stores in globalData.latestData
  ▼
Pages ── syncFromGlobal() (lightweight, no network)
  │  setData() → updates UI
  ▼
History page ── wx.setStorageSync('wiper_history') on each visit
```
