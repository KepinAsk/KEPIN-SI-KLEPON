#if __has_include(<Arduino.h>)
#include <Arduino.h>
#include <BluetoothSerial.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#define ESP32_ARDUINO 1
#else
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

#define F(text) (text)

class SerialCompat {
public:
  void begin(unsigned long) {}
  int available() const { return 0; }
  int read() { return -1; }

  template <typename T>
  void print(const T &value) { std::cout << value; }

  template <typename T>
  void println(const T &value) { std::cout << value << '\n'; }

  void println() { std::cout << '\n'; }
};

SerialCompat Serial;

class BluetoothCompat {
public:
  bool begin(const char *) { return true; }
  bool hasClient() const { return false; }
};

BluetoothCompat SerialBT;

unsigned long millis() {
  return static_cast<unsigned long>(
      std::chrono::duration_cast<std::chrono::milliseconds>(
          std::chrono::steady_clock::now().time_since_epoch())
          .count());
}

void delay(unsigned long milliseconds) {
  std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}
#endif

// Dashboard Bluetooth Classic dan BLE untuk ESP32 DevKit V1.
// Perintah dikirim melalui Serial Monitor.

const size_t MAX_LINE_LENGTH = 160;
const unsigned long SERIAL_BAUD_RATE = 115200;
const unsigned long LOOP_DELAY_MS = 10;
const char *BLUETOOTH_NAME = "ESP32_BT";
const char *BLE_DEVICE_NAME = "ESP32-BLE";

std::string inputBuffer;
bool discardCurrentLine = false;

void printDivider() {
  Serial.println(F("=================================================="));
}

void printSection(const char *title) {
  printDivider();
  Serial.println(title);
  printDivider();
}

void printLabelValue(const char *label, const char *value) {
  Serial.print(label);
  Serial.println(value);
}

std::string trimCopy(const std::string &text) {
  size_t first = 0;
  while (first < text.size() &&
         std::isspace(static_cast<unsigned char>(text[first]))) {
    ++first;
  }

  size_t last = text.size();
  while (last > first &&
         std::isspace(static_cast<unsigned char>(text[last - 1]))) {
    --last;
  }

  return text.substr(first, last - first);
}

std::string lowerCopy(std::string text) {
  std::transform(text.begin(), text.end(), text.begin(),
                 [](unsigned char character) {
                   return static_cast<char>(std::tolower(character));
                 });
  return text;
}

unsigned long uptimeSeconds() {
  return millis() / 1000UL;
}

void printUptime() {
  const unsigned long totalSeconds = uptimeSeconds();
  const unsigned long days = totalSeconds / 86400UL;
  const unsigned long hours = (totalSeconds % 86400UL) / 3600UL;
  const unsigned long minutes = (totalSeconds % 3600UL) / 60UL;
  const unsigned long seconds = totalSeconds % 60UL;

  Serial.print(F("Waktu aktif: "));
  Serial.print(days);
  Serial.print(F(" hari, "));
  Serial.print(hours);
  Serial.print(F(" jam, "));
  Serial.print(minutes);
  Serial.print(F(" menit, "));
  Serial.print(seconds);
  Serial.println(F(" detik"));
}

void printBanner() {
  printDivider();
  Serial.println(F("     ESP32 BLUETOOTH CLASSIC & BLE"));
  printDivider();
  Serial.println(F("Bluetooth Classic dan BLE siap digunakan."));
  Serial.println(F("Ketik 'bantuan' untuk melihat perintah."));
#if !defined(ESP32_ARDUINO)
  Serial.println(F("Mode desktop: status Bluetooth disimulasikan."));
#endif
  printDivider();
}

void printHelp() {
  printSection("DAFTAR PERINTAH");
  Serial.println(F("  bantuan   - tampilkan daftar perintah"));
  Serial.println(F("  info      - tampilkan ringkasan informasi"));
  Serial.println(F("  perangkat - tampilkan identitas dan spesifikasi chip"));
  Serial.println(F("  memori    - tampilkan informasi memori"));
  Serial.println(F("  uptime    - tampilkan lama perangkat menyala"));
  Serial.println(F("  bluetooth - tampilkan status Bluetooth Classic dan BLE"));
  Serial.println(F("  scan      - pindai perangkat BLE di sekitar"));
  Serial.println(F("  refresh   - tampilkan ulang ringkasan informasi"));
  Serial.println(F("Nama Bluetooth Classic: ESP32_BT"));
  printDivider();
}

void printDeviceInformation() {
  printSection("INFORMASI PERANGKAT");
#if defined(ESP32_ARDUINO)
  Serial.print(F("Model chip       : "));
  Serial.println(ESP.getChipModel());
  Serial.print(F("Revisi chip      : "));
  Serial.println(ESP.getChipRevision());
  Serial.print(F("Frekuensi CPU    : "));
  Serial.print(ESP.getCpuFreqMHz());
  Serial.println(F(" MHz"));
  Serial.print(F("Ukuran flash     : "));
  Serial.print(ESP.getFlashChipSize() / 1024UL);
  Serial.println(F(" KB"));
  Serial.print(F("Sketch terpakai  : "));
  Serial.print(ESP.getSketchSize() / 1024UL);
  Serial.println(F(" KB"));
  Serial.print(F("Ruang sketch sisa: "));
  Serial.print(ESP.getFreeSketchSpace() / 1024UL);
  Serial.println(F(" KB"));
#else
  Serial.println(F("Model chip       : ESP32 (simulasi)"));
  Serial.println(F("Revisi chip      : 1 (simulasi)"));
  Serial.println(F("Frekuensi CPU    : 240 MHz (simulasi)"));
  Serial.println(F("Ukuran flash     : 4096 KB (simulasi)"));
  Serial.println(F("Sketch terpakai  : 256 KB (simulasi)"));
  Serial.println(F("Ruang sketch sisa: 3840 KB (simulasi)"));
#endif
  Serial.println(F("Arsitektur       : ESP32"));
}

void printMemoryInformation() {
  printSection("INFORMASI MEMORI");
#if defined(ESP32_ARDUINO)
  const uint32_t freeHeap = ESP.getFreeHeap();
  const uint32_t totalHeap = ESP.getHeapSize();
  const uint32_t minimumFreeHeap = ESP.getMinFreeHeap();

  Serial.print(F("Heap total       : "));
  Serial.print(totalHeap);
  Serial.println(F(" byte"));
  Serial.print(F("Heap tersedia    : "));
  Serial.print(freeHeap);
  Serial.println(F(" byte"));
  Serial.print(F("Heap minimum     : "));
  Serial.print(minimumFreeHeap);
  Serial.println(F(" byte"));
  if (totalHeap > 0) {
    const unsigned long usedPercent =
        (static_cast<unsigned long>(totalHeap - freeHeap) * 100UL) / totalHeap;
    Serial.print(F("Heap terpakai    : "));
    Serial.print(usedPercent);
    Serial.println(F("%"));
  }
#else
  Serial.println(F("Heap total       : 327680 byte (simulasi)"));
  Serial.println(F("Heap tersedia    : 245760 byte (simulasi)"));
  Serial.println(F("Heap minimum     : 220000 byte (simulasi)"));
  Serial.println(F("Heap terpakai    : 25% (simulasi)"));
#endif
  Serial.println(F("Catatan: penggunaan heap berubah saat program berjalan."));
}

void printBluetoothInformation() {
  printSection("INFORMASI BLUETOOTH");
#if defined(ESP32_ARDUINO)
  Serial.println(SerialBT.hasClient()
                     ? F("Bluetooth Classic: TERHUBUNG ke perangkat")
                     : F("Bluetooth Classic: MENUNGGU koneksi"));
#else
  Serial.println(F("Bluetooth Classic: MENUNGGU koneksi (simulasi)"));
#endif
  Serial.print(F("Nama Classic     : "));
  Serial.println(BLUETOOTH_NAME);
  Serial.print(F("BLE              : aktif, nama perangkat "));
  Serial.println(BLE_DEVICE_NAME);
  Serial.println(F("Gunakan 'scan' untuk mencari perangkat BLE."));
}

void printDashboard() {
  printDivider();
  Serial.println(F("RINGKASAN INFORMASI ESP32"));
  printDivider();
  printUptime();
  printDeviceInformation();
  printMemoryInformation();
  printBluetoothInformation();
  printDivider();
}

void printUptimeInformation() {
  printSection("WAKTU AKTIF");
  printUptime();
  Serial.print(F("Millis sejak mulai: "));
  Serial.print(millis());
  Serial.println(F(" ms"));
}

void scanBleDevices() {
  printSection("PEMINDAIAN BLE");
#if defined(ESP32_ARDUINO)
  Serial.println(F("Memindai perangkat BLE selama 5 detik..."));
  BLEScan *scanner = BLEDevice::getScan();
  BLEScanResults results = scanner->start(5, false);
  const int deviceCount = results.getCount();

  if (deviceCount == 0) {
    Serial.println(F("Tidak ada perangkat BLE yang ditemukan."));
  } else {
    Serial.print(F("Perangkat ditemukan: "));
    Serial.println(deviceCount);
    for (int index = 0; index < deviceCount; ++index) {
      BLEAdvertisedDevice device = results.getDevice(index);
      Serial.print(index + 1);
      Serial.print(F(". "));
      Serial.print(device.getAddress().toString().c_str());
      if (device.haveName()) {
        Serial.print(F(" | "));
        Serial.print(device.getName().c_str());
      }
      Serial.print(F(" | "));
      Serial.print(device.getRSSI());
      Serial.println(F(" dBm"));
    }
  }
  scanner->clearResults();
#else
  Serial.println(F("Pemindaian BLE (simulasi)..."));
  Serial.println(F("1. Sensor_BLE | C4:DD:57:12:34:56 | -55 dBm"));
  Serial.println(F("2. Headset    | A1:B2:C3:D4:E5:F6 | -71 dBm"));
#endif
}

void printStatusSummary() {
  Serial.println(F("Gunakan 'info' untuk melihat semua informasi."));
  Serial.println(F("Gunakan 'scan' untuk mencari perangkat BLE."));
}

void handleCommand(const std::string &rawCommand) {
  const std::string line = trimCopy(rawCommand);
  if (line.empty()) {
    return;
  }

  std::istringstream input(line);
  std::string command;
  std::string extra;
  input >> command;
  command = lowerCopy(command);

  if (input >> extra) {
    Serial.println(F("Perintah ini tidak menerima argumen tambahan."));
    return;
  }

  if (command == "bantuan" || command == "help") {
    printHelp();
  } else if (command == "info" || command == "informasi") {
    printDashboard();
  } else if (command == "perangkat" || command == "device") {
    printDeviceInformation();
  } else if (command == "memori" || command == "memory") {
    printMemoryInformation();
  } else if (command == "uptime" || command == "waktu") {
    printUptimeInformation();
  } else if (command == "bluetooth" || command == "bt") {
    printBluetoothInformation();
  } else if (command == "scan" || command == "pindai") {
    scanBleDevices();
  } else if (command == "refresh" || command == "segarkan") {
    printDashboard();
  } else {
    Serial.println(F("Perintah tidak dikenal. Ketik 'bantuan'."));
    printStatusSummary();
  }
}

void processSerialInput() {
#if defined(ESP32_ARDUINO)
  while (Serial.available() > 0) {
    const char incoming = static_cast<char>(Serial.read());

    if (incoming == '\r') {
      continue;
    }

    if (incoming == '\n') {
      if (!discardCurrentLine) {
        handleCommand(inputBuffer);
      }
      inputBuffer.clear();
      discardCurrentLine = false;
      continue;
    }

    if (discardCurrentLine) {
      continue;
    }

    if (inputBuffer.size() < MAX_LINE_LENGTH) {
      inputBuffer += incoming;
    } else {
      Serial.println(F("Baris terlalu panjang; perintah diabaikan."));
      inputBuffer.clear();
      discardCurrentLine = true;
    }
  }
#endif
}

void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  delay(300);
  inputBuffer.reserve(MAX_LINE_LENGTH);
#if defined(ESP32_ARDUINO)
  if (!SerialBT.begin(BLUETOOTH_NAME)) {
    Serial.println(F("Gagal memulai Bluetooth Classic."));
  }
  BLEDevice::init(BLE_DEVICE_NAME);
  BLEDevice::getScan()->setActiveScan(true);
#else
  SerialBT.begin(BLUETOOTH_NAME);
#endif
  printBanner();
  printStatusSummary();
}

void loop() {
  processSerialInput();
  delay(LOOP_DELAY_MS);
}

#ifndef ESP32_ARDUINO
int main() {
  setup();
  std::string line;

  while (std::getline(std::cin, line)) {
    if (line.size() > MAX_LINE_LENGTH) {
      Serial.println(F("Baris terlalu panjang; perintah diabaikan."));
      continue;
    }
    handleCommand(line);
  }

  return 0;
}
#endif
