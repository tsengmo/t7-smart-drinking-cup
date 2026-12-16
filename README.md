# T7 智慧秤重杯墊：飲水量自動紀錄

## 簡介

本專案為教育部 115 智慧雨林產業創生人才育成計畫 Capstone 專題，對應痛點 13：長輩飲水量紀錄（耳順、梓官、濟興場域提及）。系統以 ESP32 搭配 HX711 荷重元放大模組與 0.96 吋 OLED 顯示器製成智慧杯墊：杯子放回杯墊時，若重量比上次變輕，減輕的重量即為喝掉的飲水量（1 g 水 ≈ 1 ml），自動累計當日飲水量，顯示於 OLED 並經 Wi-Fi / MQTT 每 10 秒上傳一次，後端可據此製作儀表板、於未達目標時提醒。本專案另附 MQTT 網頁儀表板 `index.html`，以 T12 儀表板為範本製作。

## 網頁儀表板

- 線上儀表板（須先開 GitHub Pages）：https://tsengmo.github.io/t7-smart-drinking-cup/
- 訂閱 MQTT Topic `t7/drink/cup01`（`wss://broker.emqx.io:8084/mqtt`），即時顯示當日累計飲水量與今日目標進度；無資料時顯示 `--`。
- 注意：韌體預設 Broker 是區網 `192.168.0.100`，須把 `T7.ino` 的 `MQTT_IP` 改為 `broker.emqx.io` 後重新上傳，儀表板才收得到資料。韌體只上傳累計飲水量 `{"ml": N}`，不傳即時重量。

> 注意：本系統只做飲水量紀錄，不做醫療判斷。加水、打翻、換杯等例外情形需另行處理。

## 檔案說明

| 檔案 | 說明 |
| --- | --- |
| `T7/T7.ino` | ESP32 主程式（Arduino IDE 開啟、編譯、上傳） |
| `docs/程式及步驟.md` | 原始程式及步驟說明文件：零件清單、接線表、設定、測試方法與常見問題 |
| `README.md` | 本說明文件 |

## 硬體接線

### 零件清單

| 零件 | 數量 | 備註 |
| --- | --- | --- |
| ESP32 DevKit V1 開發板 | 1 | USB 供電即可 |
| HX711 荷重元放大模組 | 1 | 黑色小板 |
| 單點荷重元 Load Cell（10~30 kg） | 1 | 4 線：白 E+、藍 E-、綠 A+、黑 A- |
| 0.96 吋 OLED 顯示模組 128×64（I2C SSD1306） | 1 | 4 針：VCC、GND、SCL、SDA |
| 麵包板與跳線 | 1 組 | 母對母 / 公對母各 5 條以上 |
| 杯墊底板（壓克力或木片） | 1 | 中央固定荷重元，選配 |

### 接線腳位表

| 零件端 | 接到 ESP32 / HX711 | 說明 |
| --- | --- | --- |
| 荷重元 白線 E+ | HX711 E+ | 依模組標示為準 |
| 荷重元 藍線 E- | HX711 E- | — |
| 荷重元 綠線 A+ | HX711 A+ | — |
| 荷重元 黑線 A- | HX711 A- | — |
| HX711 DT | GPIO 32 | 資料腳 |
| HX711 SCK | GPIO 33 | 時脈腳 |
| HX711 VCC | 5V | HX711 可用 5V |
| HX711 GND | GND | 與 ESP32 共地 |
| OLED VCC | 3.3V | **勿接 5V** |
| OLED GND | GND | — |
| OLED SCL | GPIO 22 | I2C 時脈 |
| OLED SDA | GPIO 21 | I2C 資料 |

### 接線步驟

1. 荷重元 4 線對接 HX711：白→E+、藍→E-、綠→A+、黑→A-（以模組上標示為準）。
2. HX711：DT→GPIO 32、SCK→GPIO 33、VCC→5V、GND→GND。
3. OLED：VCC→3.3V、GND→GND、SCL→GPIO 22、SDA→GPIO 21。
4. 將荷重元固定在杯墊底板中央，放杯子試壓，受力要均勻。

### 程式邏輯與關鍵參數

- 開機流程：OLED 初始化 → 連 Wi-Fi → HX711 空載歸零 → 連 MQTT 伺服器。
- 重量 > 50 g 視為杯子在杯墊上；杯子放回時比上次輕 5 g 以上，差值累加入當日飲水量（1 g ≈ 1 ml）。
- 校準係數：`scale.set_scale(2280.0f)`。若重量不準，放已知重量（如 100 g），將係數改為「100 × 2280 ÷ 顯示值」再重新開機。
- OLED 顯示：`ID`（杯墊編號）、`Now(g)`（目前重量）、`Drink(ml)`（當日累計飲水量）。I2C 位址預設 `0x3C`，不亮時改為 `0x3D`。
- MQTT 上傳：每 10 秒發佈一次，Topic 為 `t7/drink/<DEVICE_ID>`（預設 `t7/drink/cup01`），Payload 為 JSON，例如 `{"ml":250}`。
- 遠端歸零：後端發送 `reset` 到 Topic `t7/cmd/<DEVICE_ID>`（預設 `t7/cmd/cup01`），可清空當日累計飲水量。

## 使用方式 / 安裝步驟

### 1. 安裝 Arduino IDE 與 ESP32 開發板支援

1. 安裝 Arduino IDE。
2. 加入 ESP32 開發板支援後，於「工具 → 開發板」選擇「ESP32 Dev Module」。
3. 插入 USB 後選擇正確連接埠（Port）；上傳速度（Upload Speed）設 115200。

### 2. 安裝必要函式庫

於 Arduino IDE 函式庫管理員（Library Manager）搜尋並安裝：

- `HX711`
- `Adafruit SSD1306`
- `Adafruit GFX Library`
- `PubSubClient`

### 3. 修改必改設定（上傳前務必完成）

開啟 `T7/T7.ino`，修改檔案上方「必改設定」區：

```cpp
const char* WIFI_SSID = "YOUR_WIFI_SSID";      // 改成你的 Wi-Fi 名稱
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";           // 改成你的 Wi-Fi 密碼
const char* MQTT_IP   = "192.168.0.100"; // 改成你的 MQTT 伺服器 IP
const char* DEVICE_ID = "cup01";         // 杯墊編號＝長輩代號
```

> ⚠️ 注意事項：
>
> - ESP32 **只支援 2.4 GHz Wi-Fi**，不支援 5 GHz。Wi-Fi 連不上時，請先確認連到 2.4 GHz 網路，且 SSID 與密碼正確。
> - `WIFI_SSID`、`WIFI_PASS`、`MQTT_IP` 請填入真實值；**切勿將含有真實密碼的程式碼上傳到公開儲存庫**。本目錄內的檔案目前僅含佔位符（`"YOUR_WIFI_SSID"`、`"YOUR_WIFI_PASSWORD"`、`192.168.0.100`），無真實密碼。
> - 每位長輩使用不同的 `DEVICE_ID`（如 `cup01`、`cup02`），以區分各杯墊的上傳資料。

### 4. 上傳並測試

1. 用 Arduino IDE 開啟 `T7/T7.ino`，編譯並上傳到 ESP32。
2. 開機後 OLED 應出現 ID，空載時 `Now(g)` 接近 0。
3. 放一杯水（約 250 g）→ `Now(g)` 顯示約 250。
4. 倒掉約 100 ml 再放回 → `Drink(ml)` 增加約 100。
5. 序列監視器（115200 baud）應出現「WiFi 連線成功」；MQTT 後端（如 EMQX Dashboard、Node-RED）應收到 `t7/drink/cup01` 資料。

### 常見問題

| 問題 | 解法 |
| --- | --- |
| 重量數字不準或一直跳動 | 放已知重量（如 100 g），將 `set_scale(2280.0f)` 改為「100 × 2280 ÷ 顯示值」再重新開機 |
| OLED 不亮 | 檢查 VCC 是否接 3.3V；I2C 位址可能為 0x3D，把程式中 `0x3C` 改成 `0x3D` |
| Wi-Fi 連不上 | ESP32 只支援 2.4 GHz 網路；確認 SSID 與密碼正確 |
| 喝水數字異常增加 / 變負 | 屬誤偵測（如碰杯、打翻），可將「變輕 5 g」門檻調大 |

## 技術棧

- **微控制器**：ESP32（ESP32 DevKit V1）
- **感測**：HX711 荷重元放大模組 + 單點荷重元 Load Cell（10~30 kg）
- **顯示**：0.96 吋 OLED 128×64，SSD1306，I2C
- **開發環境**：Arduino IDE，ESP32 Dev Module，上傳速度 115200
- **函式庫**：HX711、Adafruit SSD1306、Adafruit GFX Library、PubSubClient
- **連線**：Wi-Fi 2.4 GHz、MQTT（預設 Port 1883，Broker 如 EMQX）
- **資料格式**：MQTT Topic `t7/drink/<DEVICE_ID>`，JSON Payload `{"ml":<當日累計毫升>}`；指令 Topic `t7/cmd/<DEVICE_ID>`，訊息 `reset`
