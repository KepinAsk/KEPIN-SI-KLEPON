#if __has_include(<Arduino.h>)
#include <Arduino.h>
#include <WiFi.h>
#define ESP32_ARDUINO 1
#else
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#define F(text) (text)

class SerialCompat {
public:
  void begin(unsigned long) {}
  int available() const { return 0; }
  int read() { return -1; }
  template <typename T> void print(const T &value) { std::cout << value; }
  template <typename T> void println(const T &value) { std::cout << value << '\n'; }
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
      "Rumah_WiFi", "Kafe_Free_WiFi", "ESP32_Test", "Jaringan_Tetangga"
    };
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
    for (int i = 0; i < scanNetworks(); ++i) {
      if (SSID(i) == name) {
        connected = true;
        activeName = name;
        break;
      }
    }
  }
  void disconnect() { connected = false; activeName.clear(); }
  std::string SSID() const { return activeName; }
  int RSSI() const { return connected ? -42 : 0; }
  IPAddressCompat localIP() const { return IPAddressCompat(); }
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
          std::chrono::steady_clock::now().time_since_epoch()).count());
}
void delay(unsigned long milliseconds) {
  std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}
#endif

// Konektor Wi-Fi interaktif untuk ESP32 DevKit V1.
// Di board, gunakan Serial Monitor dengan line ending Newline.

const size_t MAX_LINE_LENGTH = 160;
const unsigned long CONNECT_TIMEOUT_MS = 15000;
const unsigned long CONNECT_POLL_INTERVAL_MS = 300;

std::string inputBuffer;
std::string savedSSID;
std::string savedPassword;
bool connectionAttemptActive = false;
bool inputWasTooLong = false;

void printDivider() {
  Serial.println(F("--------------------------------------------------"));
}

void printPrompt() {
  Serial.print(F("wifi> "));
}

void printBanner() {
  printDivider();
  Serial.println(F("             ESP32 WI-FI CONNECTOR"));
  printDivider();
  Serial.println(F("Kelola koneksi Wi-Fi ESP32 DevKit V1 lewat perintah."));
  Serial.println(F("Ketik 'bantuan' untuk daftar perintah."));
#if !defined(ESP32_ARDUINO)
  Serial.println(F("Mode desktop: pemindaian dan koneksi menggunakan simulasi."));
#endif
  printDivider();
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

bool isConnected() {
  return WiFi.status() == WL_CONNECTED;
}

void printConnectionStatus() {
  if (isConnected()) {
    Serial.println(F("Status koneksi: TERHUBUNG"));
    Serial.print(F("SSID           : "));
    Serial.println(WiFi.SSID().c_str());
    Serial.print(F("Kekuatan sinyal: "));
    Serial.print(WiFi.RSSI());
    Serial.println(F(" dBm"));
    Serial.print(F("Alamat IP      : "));
    Serial.println(WiFi.localIP().toString().c_str());
  } else {
    Serial.println(F("Status koneksi: BELUM TERHUBUNG"));
  }
}

void printHelp() {
  printDivider();
  Serial.println(F("DAFTAR PERINTAH"));
  Serial.println(F("  bantuan                         - tampilkan daftar perintah"));
  Serial.println(F("  scan                            - pindai jaringan di sekitar"));
  Serial.println(F("  hubungkan <SSID> <password>     - sambungkan ke jaringan"));
  Serial.println(F("  hubungkan <SSID> -              - sambungkan ke Wi-Fi terbuka"));
  Serial.println(F("  putus                           - putuskan koneksi Wi-Fi"));
  Serial.println(F("  status                          - lihat status dan alamat IP"));
  Serial.println(F("  sinyal                          - lihat kekuatan sinyal saat ini"));
  Serial.println(F("  simpan                          - tampilkan SSID yang disimpan di RAM"));
  Serial.println(F("  lupakan                         - hapus kredensial dari RAM"));
  Serial.println(F("  reset                           - putuskan dan mulai ulang konektor"));
  Serial.println(F(""));
  Serial.println(F("SSID tidak boleh mengandung spasi pada format perintah ini."));
  Serial.println(F("Password peka huruf besar-kecil; gunakan '-' untuk Wi-Fi terbuka."));
  printDivider();
}

void printStatus() {
  printDivider();
  Serial.println(F("STATUS WI-FI"));
  printConnectionStatus();
  if (!savedSSID.empty()) {
    Serial.print(F("SSID tersimpan : "));
    Serial.println(savedSSID.c_str());
  }
  printDivider();
}

void printSignal() {
  if (!isConnected()) {
    Serial.println(F("Belum terhubung. Gunakan 'scan' lalu 'hubungkan'."));
    return;
  }

  int signal = WiFi.RSSI();
  Serial.print(F("Sinyal Wi-Fi: "));
  Serial.print(signal);
  Serial.println(F(" dBm"));

  if (signal >= -50) {
    Serial.println(F("Kualitas sinyal: sangat kuat."));
  } else if (signal >= -65) {
    Serial.println(F("Kualitas sinyal: kuat."));
  } else if (signal >= -75) {
    Serial.println(F("Kualitas sinyal: cukup."));
  } else {
    Serial.println(F("Kualitas sinyal: lemah; coba lebih dekat ke access point."));
  }
}

void scanNetworks() {
  Serial.println(F("Memindai jaringan Wi-Fi..."));
  int networkCount = WiFi.scanNetworks();

  if (networkCount < 0) {
    Serial.println(F("Pemindaian gagal. Coba lagi beberapa saat."));
    return;
  }

  if (networkCount == 0) {
    Serial.println(F("Tidak ada jaringan yang ditemukan."));
    return;
  }

  Serial.print(F("Ditemukan "));
  Serial.print(networkCount);
  Serial.println(F(" jaringan:"));

  for (int index = 0; index < networkCount; ++index) {
    Serial.print(index + 1);
    Serial.print(F(". "));
    Serial.print(WiFi.SSID(index).c_str());
    Serial.print(F(" | "));
    Serial.print(WiFi.RSSI(index));
    Serial.println(F(" dBm | keamanan tersedia"));
  }
}

void printSavedCredentials() {
  if (savedSSID.empty()) {
    Serial.println(F("Belum ada SSID tersimpan di memori program."));
    Serial.println(F("Gunakan 'hubungkan <SSID> <password>' untuk memulai."));
    return;
  }

  Serial.print(F("SSID yang tersimpan di RAM: "));
  Serial.println(savedSSID.c_str());
  Serial.println(F("Password tidak ditampilkan demi keamanan."));
  Serial.println(F("Data ini hilang saat board dimulai ulang."));
}

void forgetCredentials() {
  savedSSID.clear();
  savedPassword.clear();
  Serial.println(F("Kredensial telah dihapus dari memori program."));
  Serial.println(F("Koneksi aktif tidak diputus. Gunakan 'putus' bila perlu."));
}

void disconnectWiFi() {
  if (!isConnected()) {
    Serial.println(F("ESP32 memang sedang tidak terhubung."));
    return;
  }

  WiFi.disconnect();
  Serial.println(F("Koneksi Wi-Fi telah diputus."));
}

bool waitForConnection() {
  unsigned long startTime = millis();
  while (!isConnected() && millis() - startTime < CONNECT_TIMEOUT_MS) {
    delay(CONNECT_POLL_INTERVAL_MS);
#if defined(ESP32_ARDUINO)
    Serial.print(F("."));
#endif
  }
#if defined(ESP32_ARDUINO)
  Serial.println();
#endif
  return isConnected();
}

void connectToWiFi(const std::string &ssid, const std::string &password) {
  if (ssid.empty()) {
    Serial.println(F("SSID tidak boleh kosong."));
    return;
  }

  if (password != "-" && password.size() < 8) {
    Serial.println(F("Password Wi-Fi harus minimal 8 karakter, atau '-' untuk jaringan terbuka."));
    return;
  }

  savedSSID = ssid;
  savedPassword = password;
  connectionAttemptActive = true;

  if (isConnected()) {
    WiFi.disconnect();
    delay(200);
  }

  WiFi.mode(WIFI_STA);
  Serial.print(F("Mencoba terhubung ke: "));
  Serial.println(ssid.c_str());

  if (password == "-") {
    WiFi.begin(ssid.c_str(), "");
  } else {
    WiFi.begin(ssid.c_str(), password.c_str());
  }

  if (waitForConnection()) {
    Serial.println(F("Koneksi berhasil!"));
    printConnectionStatus();
  } else {
    Serial.println(F("Koneksi gagal atau waktu tunggu habis."));
    Serial.println(F("Periksa SSID, password, dan jangkauan access point."));
#if !defined(ESP32_ARDUINO)
    Serial.println(F("Simulasi hanya menerima SSID yang muncul pada perintah 'scan'."));
#endif
  }

  connectionAttemptActive = false;
}

void resetConnector() {
  if (isConnected()) {
    WiFi.disconnect();
  }
  savedSSID.clear();
  savedPassword.clear();
  connectionAttemptActive = false;
  Serial.println(F("Konektor direset. Semua kredensial sementara telah dihapus."));
}

void showUnknownCommand() {
  Serial.println(F("Perintah tidak dikenal. Ketik 'bantuan' untuk melihat pilihan."));
}

void handleCommand(const std::string &rawCommand) {
  const std::string line = trimCopy(rawCommand);
  if (line.empty()) {
    return;
  }

  std::istringstream input(line);
  std::string command;
  input >> command;
  command = lowerCopy(command);

  if (command == "bantuan" || command == "help") {
    printHelp();
  } else if (command == "scan" || command == "pindai") {
    scanNetworks();
  } else if (command == "status") {
    printStatus();
  } else if (command == "sinyal") {
    printSignal();
  } else if (command == "putus" || command == "disconnect") {
    disconnectWiFi();
  } else if (command == "simpan") {
    printSavedCredentials();
  } else if (command == "lupakan") {
    forgetCredentials();
  } else if (command == "reset") {
    resetConnector();
  } else if (command == "hubungkan" || command == "connect") {
    std::string ssid;
    std::string password;
    std::string extra;

    if (!(input >> ssid >> password) || (input >> extra)) {
      Serial.println(F("Format: hubungkan <SSID> <password>"));
      Serial.println(F("Untuk Wi-Fi terbuka, gunakan: hubungkan <SSID> -"));
      return;
    }

    connectToWiFi(ssid, password);
  } else {
    showUnknownCommand();
  }
}

void readSerialInput() {
  while (Serial.available() > 0) {
    char incoming = static_cast<char>(Serial.read());

    if (incoming == '\r') {
      continue;
    }

    if (incoming == '\n') {
      handleCommand(inputBuffer);
      inputBuffer.clear();
      inputWasTooLong = false;
      printPrompt();
      continue;
    }

    if (inputBuffer.size() < MAX_LINE_LENGTH) {
      inputBuffer += incoming;
    } else if (!inputWasTooLong) {
      Serial.println(F("Perintah terlalu panjang; baris ini akan diabaikan."));
      inputWasTooLong = true;
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  inputBuffer.reserve(MAX_LINE_LENGTH);
  WiFi.mode(WIFI_STA);
  printBanner();
  printPrompt();
}

void loop() {
  readSerialInput();
  delay(10);
}

#ifndef ESP32_ARDUINO
int main() {
  setup();
  std::string line;

  while (std::getline(std::cin, line)) {
    handleCommand(line);
    printPrompt();
  }

  return 0;
}
#endif
