# MFC Mangrove Telemetry & Data Logger

Sistem *data logger* dan telemetri berbasis **ESP32** untuk memantau karakteristik kelistrikan **MFC (Microbial Fuel Cell) Mangrove** (tegangan, arus, dan daya) menggunakan sensor **INA226**, lengkap dengan penyimpanan lokal LittleFS/JSON, publikasi MQTT, sinkronisasi waktu offline via Serial, skrip *time feeder* Python, serta skrip visualisasi dan ekspor ke Excel/PNG.

---

## Ringkasan Fitur

- **Akuisisi Daya Real-Time:** Membaca tegangan bus dan tegangan shunt dari sensor INA226, lalu menghitung arus dan daya.
- **Penyimpanan Lokal (LittleFS + JSON):** Mengelola data JSON melalui `JSON_Manager` dengan dukungan cek kapasitas dan penghapusan/reset data.
- **Telemetri MQTT:** Mengirimkan payload JSON (`Tegangan`, `Arus`, `Daya`) ke broker MQTT secara berkala.
- **Manajemen Waktu Offline (`Time_Manager`):** Zona waktu `WIB-7`, proteksi memori ganda (RTC RAM untuk *soft-restart* dan NVS untuk *cold-boot*), serta sinkronisasi epoch via Serial.
- **Kontrol Perintah Serial Non-Blocking (`Serial_Manager`):** Parser argumen berbasis delimiter untuk kontrol logging saat runtime.
- **Analisis & Visualisasi (`plot.py`):** Membuat grafik tegangan per plot/spesies mangrove (`.png`) dan menulis data ke workbook Excel (`.xlsx`).

---

## Struktur Proyek

| File / Modul | Bahasa | Peran |
| :--- | :--- | :--- |
| `main.cpp` | C++ (Arduino/ESP32) | Orkestrasi sensor INA226, WiFi, MQTT, penjadwalan tugas, dan perintah Serial. |
| `JSON_Manager.h` / `.cpp` | C++ | Wrapper `ArduinoJson` + `LittleFS` untuk baca/tulis, parse, dan info penyimpanan. |
| `Serial_Manager.h` / `.cpp` | C++ | Pembacaan Serial non-blocking dan pemecahan argumen (`Parsed_Args`). |
| `Time_Manager.h` / `.cpp` | C++ | Manajemen waktu `WIB-7`, RTC RAM + NVS, dan handler sinkronisasi Serial. |
| `Time_Manager_time_feeder.py` | Python | Auto-detect port USB-Serial ESP32 dan mengirim UNIX epoch untuk validasi ACK. |
| `plot.py` | Python | Dataset pengukuran, pembuatan grafik Matplotlib, dan ekspor ke Excel via `Sheets_Manager`. |

---

## Dependensi & Perangkat Keras

### Perangkat Keras
- **Mikrokontroler:** ESP32 (I2C default di kode: `SDA = GPIO 21`, `SCL = GPIO 22`; indikator/PWM di `GPIO 2`).
- **Sensor:** INA226 (alamat I2C `0x44`, resistor shunt default `0.1` $\Omega$).

### Library C++ / Arduino
- `Wire.h`, `WiFi.h`
- `INA226.h`
- `ArduinoJson.h`
- `LittleFS.h`
- `Preferences.h`
- Library lokal/kustom: `JSON_Manager.h`, `Time_Manager.h`, `Serial_Manager.h`, `Step_Runner.h`, `MQTT_Manager.h`, `I2C_Scanner.cpp`

### Dependensi Python
- `pyserial` (`serial`, `serial.tools.list_ports`)
- `matplotlib`
- Modul lokal/kustom: `Sheets_Manager` (`Sheets_Manager_openpyxl`), `mplstyle`

---

## Konfigurasi

### Firmware (`main.cpp`)
Sesuaikan parameter jaringan dan broker sebelum *flash*:
- `WIFI_SSID` & `WIFI_PASSWORD`
- `MQTT_SERVER`, `MQTT_PORT`, `MQTT_USERNAME`, `MQTT_PASSWORD`
- `MQTT_CLIENT_ID` & `MQTT_TOPIC`
- Interval simpan default: `save_interval = 1000UL * 60UL * 5UL` (5 menit)
- Interval baca default: `1000` ms

### Time Feeder (`Time_Manager_time_feeder.py`)
- `BAUD_RATE = 115200`
- Pencocokan port otomatis mencari kata kunci: `cp210`, `ch340`, `ch341`, `esp32`, `usb serial`, `usb-serial`.

---

## Cara Penggunaan

### 1. Build & Upload Firmware ESP32
1. Pastikan seluruh library pendukung dan file *manager* berada di *include path* proyek.
2. Periksa alamat I2C INA226 (`0x44`) dan nilai `r_shunt` (`0.1`).
3. Kompilasi dan unggah `main.cpp` ke ESP32, lalu buka Serial Monitor di `115200` baud.

### 2. Perintah Serial Runtime
Kirim perintah diakhiri `\n`:
- `reset` — menghapus data tersimpan, menyimpan ulang file kosong, lalu me-restart ESP32.
- `start` — mengaktifkan `save_task`.
- `stop` — menghentikan `save_task`.
- `print` — memuat/mencetak isi JSON tersimpan ke Serial.
- `set <interval_ms>` — mengubah `save_interval` (pastikan argumen nilai disertakan dan `> 0`).

### 3. Sinkronisasi Waktu dari PC
Jalankan *time feeder* saat ESP32 terhubung:

```bash
python Time_Manager_time_feeder.py

```

Skrip akan mengirim `[Time_Manager]<epoch>\n` dan memverifikasi balasan `[Time_Manager] Sinkronisasi via Serial sukses! epoch:<epoch>`.

### 4. Plotting & Ekspor Excel

```bash
python plot.py

```

Skrip akan menyimpan grafik ke `../../data/<nama_key>.png` dan menulis data ke `../../data/data.xlsx`.