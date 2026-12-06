#if __has_include(<Arduino.h>)
#include <Arduino.h>
#include <WiFi.h>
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
  void print(const T &value) {
    std::cout << value;
  }

  template <typename T>
  void println(const T &value) {
    std::cout << value << '\n';
  }

  void println() { std::cout << '\n'; }
};

SerialCompat Serial;

class IPAddressCompat {
public:
  std::string toString() const { return "192.168.1.42"; }
};

class WiFiCompat {
public:
  int status() const { return connected ? 3 : 6; }
  int scanNetworks() const { return 4; }

  std::string SSID(int index) const {
    static const char *names[] = {
        "Rumah_WiFi", "Kafe_Free_WiFi", "ESP32_Test", "Jaringan_Tetangga"};
    return index >= 0 && index < 4 ? names[index] : "";
  }

  int RSSI(int index) const {
    static const int signals[] = {-42, -61, -73, -88};
    return index >= 0 && index < 4 ? signals[index] : -100;
  }

  int encryptionType(int) const { return 3; }
  void mode(int) {}

  void begin(const char *name, const char *) {
    connected = false;
    for (int index = 0; index < scanNetworks(); ++index) {
      if (SSID(index) == name) {
        connected = true;
        activeName = name;
        break;
      }
    }
  }

  void disconnect() {
    connected = false;
    activeName.clear();
  }

  std::string SSID() const { return activeName; }
  int RSSI() const { return connected ? -42 : 0; }
  IPAddressCompat localIP() const { return IPAddressCompat(); }
  std::string macAddress() const { return "24:6F:28:AB:CD:EF"; }

  static constexpr int WIFI_STA = 1;
  static constexpr int WL_CONNECTED = 3;
  static constexpr int WL_DISCONNECTED = 6;

private:
  bool connected = false;
  std::string activeName;
};

WiFiCompat WiFi;
static const int WIFI_STA = WiFiCompat::WIFI_STA;
static const int WL_CONNECTED = WiFiCompat::WL_CONNECTED;
static const int WL_DISCONNECTED = WiFiCompat::WL_DISCONNECTED;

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

// Dashboard informasi untuk ESP32 DevKit V1.
// Semua informasi ditampilkan melalui Serial Monitor.

const size_t MAX_LINE_LENGTH = 160;
const unsigned long SERIAL_BAUD_RATE = 115200;
const unsigned long LOOP_DELAY_MS = 10;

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

void printLabelNumber(const char *label, unsigned long value) {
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
  Serial.println(F("       ESP32 INFORMATION DASHBOARD"));
  printDivider();
  Serial.println(F("Informasi perangkat ditampilkan melalui Serial."));
  Serial.println(F("Ketik 'bantuan' untuk melihat perintah."));
#if !defined(ESP32_ARDUINO)
  Serial.println(F("Mode desktop: beberapa data perangkat disimulasikan."));
#endif
  printDivider();
}

void printHelp() {
  printSection("DAFTAR PERINTAH");
  Serial.println(F("  bantuan   - tampilkan daftar perintah"));
  Serial.println(F("  info      - tampilkan ringkasan seluruh informasi"));
  Serial.println(F("  perangkat - tampilkan identitas dan spesifikasi chip"));
  Serial.println(F("  memori    - tampilkan informasi memori dan ruang program"));
  Serial.println(F("  uptime    - tampilkan lama perangkat menyala"));
  Serial.println(F("  jaringan  - tampilkan status Wi-Fi dan alamat jaringan"));
  Serial.println(F("  scan      - pindai jaringan Wi-Fi di sekitar"));
  Serial.println(F("  refresh   - tampilkan ulang ringkasan informasi"));
  Serial.println(F(""));
  Serial.println(F("Pada mode desktop, data chip dan jaringan bersifat simulasi."));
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
  printLabelValue("Model chip       : ", "ESP32 (simulasi)");
  printLabelValue("Revisi chip      : ", "1 (simulasi)");
  printLabelValue("Frekuensi CPU    : ", "240 MHz (simulasi)");
  printLabelValue("Ukuran flash     : ", "4096 KB (simulasi)");
  printLabelValue("Sketch terpakai  : ", "256 KB (simulasi)");
  printLabelValue("Ruang sketch sisa: ", "3840 KB (simulasi)");
#endif
  Serial.print(F("Arsitektur       : "));
  Serial.println(F("ESP32"));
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
  printLabelValue("Heap total       : ", "327680 byte (simulasi)");
  printLabelValue("Heap tersedia    : ", "245760 byte (simulasi)");
  printLabelValue("Heap minimum     : ", "220000 byte (simulasi)");
  printLabelValue("Heap terpakai    : ", "25% (simulasi)");
#endif
  Serial.println(F("Catatan: penggunaan heap berubah saat program berjalan."));
}

void printNetworkInformation() {
  printSection("INFORMASI JARINGAN");
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(F("Status Wi-Fi     : TERHUBUNG"));
    Serial.print(F("Nama jaringan    : "));
    Serial.println(WiFi.SSID().c_str());
    Serial.print(F("Kekuatan sinyal  : "));
    Serial.print(WiFi.RSSI());
    Serial.println(F(" dBm"));
    Serial.print(F("Alamat IP        : "));
    Serial.println(WiFi.localIP().toString().c_str());
  } else {
    Serial.println(F("Status Wi-Fi     : BELUM TERHUBUNG"));
    Serial.println(F("Alamat IP        : tidak tersedia"));
  }

  Serial.print(F("Alamat MAC       : "));
  Serial.println(WiFi.macAddress().c_str());
}

void printDashboard() {
  printDivider();
  Serial.println(F("RINGKASAN INFORMASI ESP32"));
  printDivider();
  printUptime();
  printDeviceInformation();
  printMemoryInformation();
  printNetworkInformation();
  printDivider();
}

void printUptimeInformation() {
  printSection("WAKTU AKTIF");
  printUptime();
  Serial.print(F("Millis sejak mulai: "));
  Serial.print(millis());
  Serial.println(F(" ms"));
}

void printSignalQuality(int signal) {
  if (signal >= -50) {
    Serial.println(F("Kualitas sinyal  : sangat kuat"));
  } else if (signal >= -65) {
    Serial.println(F("Kualitas sinyal  : kuat"));
  } else if (signal >= -75) {
    Serial.println(F("Kualitas sinyal  : cukup"));
  } else {
    Serial.println(F("Kualitas sinyal  : lemah"));
  }
}

void scanNetworks() {
  printSection("PEMINDAIAN WI-FI");
  Serial.println(F("Memindai jaringan di sekitar..."));
  const int networkCount = WiFi.scanNetworks();

  if (networkCount < 0) {
    Serial.println(F("Pemindaian gagal. Coba lagi beberapa saat."));
    return;
  }

  if (networkCount == 0) {
    Serial.println(F("Tidak ada jaringan yang ditemukan."));
    return;
  }

  Serial.print(F("Jaringan ditemukan: "));
  Serial.println(networkCount);
  for (int index = 0; index < networkCount; ++index) {
    Serial.print(index + 1);
    Serial.print(F(". "));
    Serial.print(WiFi.SSID(index).c_str());
    Serial.print(F(" | "));
    Serial.print(WiFi.RSSI(index));
    Serial.print(F(" dBm | keamanan: "));
    Serial.println(WiFi.encryptionType(index) == 0 ? F("terbuka")
                                                   : F("aktif"));
  }
#if defined(ESP32_ARDUINO)
  WiFi.scanDelete();
#endif
}

void printStatusSummary() {
  Serial.println(F("Gunakan 'info' untuk melihat semua informasi."));
  Serial.println(F("Gunakan 'scan' untuk memindai jaringan Wi-Fi."));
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
  } else if (command == "jaringan" || command == "network") {
    printNetworkInformation();
  } else if (command == "scan" || command == "pindai") {
    scanNetworks();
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
  WiFi.mode(WIFI_STA);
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
