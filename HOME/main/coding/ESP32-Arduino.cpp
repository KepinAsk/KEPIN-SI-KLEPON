#if __has_include(<Arduino.h>)
#include <Arduino.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

// Change this if your ESP32 board uses a different built-in LED pin.
#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

constexpr int LED_PIN = LED_BUILTIN;
constexpr unsigned long DEFAULT_INTERVAL_MS = 500;
constexpr unsigned long MIN_INTERVAL_MS = 50;
constexpr unsigned long MAX_INTERVAL_MS = 60000;
constexpr unsigned long STATUS_INTERVAL_MS = 5000;
constexpr size_t COMMAND_BUFFER_SIZE = 80;

bool ledOn = false;
bool blinkEnabled = true;
unsigned long blinkIntervalMs = DEFAULT_INTERVAL_MS;
unsigned long lastBlinkMs = 0;
unsigned long lastStatusMs = 0;
char commandBuffer[COMMAND_BUFFER_SIZE];
size_t commandLength = 0;
bool discardingLongCommand = false;

void printLedState() {
    Serial.print(ledOn ? F("\033[32mLED ON\033[0m") : F("\033[31mLED OFF\033[0m"));
    Serial.println(blinkEnabled ? F(" (blink mode)") : F(" (manual mode)"));
}

void setLed(bool on) {
    ledOn = on;
    digitalWrite(LED_PIN, ledOn ? HIGH : LOW);
    printLedState();
}

void printHelp() {
    Serial.println(F("Commands: help, status, on, off, toggle, blink, rate <50..60000>"));
}

void printStatus() {
    Serial.println(F("--- ESP32 LED controller ---"));
    Serial.print(F("LED pin: "));
    Serial.println(LED_PIN);
    Serial.print(F("Mode: "));
    Serial.println(blinkEnabled ? F("blink") : F("manual"));
    Serial.print(F("State: "));
    Serial.println(ledOn ? F("on") : F("off"));
    Serial.print(F("Blink interval: "));
    Serial.print(blinkIntervalMs);
    Serial.println(F(" ms"));
    Serial.print(F("Uptime: "));
    Serial.print(millis() / 1000);
    Serial.println(F(" s"));
}

void handleCommand(char* line) {
    while (*line && isspace(static_cast<unsigned char>(*line))) ++line;
    char* end = line + strlen(line);
    while (end > line && isspace(static_cast<unsigned char>(end[-1]))) *--end = '\0';
    for (char* p = line; *p; ++p) *p = static_cast<char>(tolower(static_cast<unsigned char>(*p)));

    if (strcmp(line, "help") == 0) {
        printHelp();
    } else if (strcmp(line, "status") == 0) {
        printStatus();
    } else if (strcmp(line, "on") == 0) {
        blinkEnabled = false;
        setLed(true);
    } else if (strcmp(line, "off") == 0) {
        blinkEnabled = false;
        setLed(false);
    } else if (strcmp(line, "toggle") == 0) {
        blinkEnabled = false;
        setLed(!ledOn);
    } else if (strcmp(line, "blink") == 0) {
        blinkEnabled = true;
        lastBlinkMs = millis();
        Serial.println(F("Blink mode enabled."));
    } else if (strncmp(line, "rate ", 5) == 0) {
        char* valueEnd = nullptr;
        const unsigned long requested = strtoul(line + 5, &valueEnd, 10);
        if (valueEnd == line + 5 || *valueEnd != '\0' ||
            requested < MIN_INTERVAL_MS || requested > MAX_INTERVAL_MS) {
            Serial.println(F("Rate must be between 50 and 60000 ms."));
        } else {
            blinkIntervalMs = requested;
            Serial.print(F("Blink interval set to "));
            Serial.print(blinkIntervalMs);
            Serial.println(F(" ms."));
        }
    } else if (*line != '\0') {
        Serial.println(F("Unknown command. Type 'help' for commands."));
    }
}

void readSerialCommands() {
    while (Serial.available() > 0) {
        const char incoming = static_cast<char>(Serial.read());
        if (incoming == '\r') continue;
        if (incoming == '\n') {
            if (discardingLongCommand) {
                Serial.println(F("Command too long; ignored."));
                discardingLongCommand = false;
            } else {
                commandBuffer[commandLength] = '\0';
                handleCommand(commandBuffer);
            }
            commandLength = 0;
        } else if (!discardingLongCommand) {
            if (commandLength < COMMAND_BUFFER_SIZE - 1) {
                commandBuffer[commandLength++] = incoming;
            } else {
                commandLength = 0;
                discardingLongCommand = true;
            }
        }
    }
}

void setup() {
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    Serial.begin(115200);
    lastBlinkMs = millis();
    lastStatusMs = millis();

    Serial.println(F("ESP32 LED controller ready."));
    Serial.println(F("Boot mode: blink. Type 'help' for serial commands."));
}

void loop() {
    readSerialCommands();

    const unsigned long now = millis();
    if (blinkEnabled && now - lastBlinkMs >= blinkIntervalMs) {
        lastBlinkMs = now;
        setLed(!ledOn);
    }

    if (now - lastStatusMs >= STATUS_INTERVAL_MS) {
        lastStatusMs = now;
        Serial.print(F("System heartbeat | uptime: "));
        Serial.print(now / 1000);
        Serial.println(F(" s"));
    }
}
#else
#include <cctype>
#include <iostream>
#include <string>

// Host preview: reads one command per input line; it does not control ESP32 hardware.
namespace {
constexpr unsigned long MIN_INTERVAL_MS = 50;
constexpr unsigned long MAX_INTERVAL_MS = 60000;

bool ledOn = false;
bool blinkEnabled = true;
unsigned long blinkIntervalMs = 500;

std::string trimAndLower(std::string text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = text.find_last_not_of(" \t\r\n");
    text = text.substr(first, last - first + 1);
    for (char& ch : text) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return text;
}

void printState() {
    std::cout << "LED " << (ledOn ? "ON" : "OFF")
              << " (" << (blinkEnabled ? "blink" : "manual") << " mode; host preview)\n";
}

void printHelp() {
    std::cout << "Commands: help, status, on, off, toggle, blink, rate <50..60000>\n"
                 "Enter one command per line. End input to exit.\n";
}

void handleCommand(const std::string& line) {
    if (line.empty()) return;
    if (line == "help") {
        printHelp();
    } else if (line == "status") {
        std::cout << "--- Host LED preview (no hardware) ---\n"
                  << "Mode: " << (blinkEnabled ? "blink" : "manual") << '\n'
                  << "State: " << (ledOn ? "on" : "off") << '\n'
                  << "Blink interval: " << blinkIntervalMs << " ms\n";
    } else if (line == "on" || line == "off" || line == "toggle") {
        blinkEnabled = false;
        if (line == "on") ledOn = true;
        else if (line == "off") ledOn = false;
        else ledOn = !ledOn;
        printState();
    } else if (line == "blink") {
        blinkEnabled = true;
        std::cout << "Blink mode selected. The host preview does not toggle a physical LED.\n";
    } else if (line.rfind("rate ", 0) == 0) {
        const std::string value = line.substr(5);
        bool valid = !value.empty();
        unsigned long requested = 0;
        for (const char ch : value) {
            if (ch < '0' || ch > '9') {
                valid = false;
                break;
            }
            const unsigned digit = static_cast<unsigned>(ch - '0');
            if (requested > (MAX_INTERVAL_MS - digit) / 10) {
                valid = false;
                break;
            }
            requested = requested * 10 + digit;
        }
        if (!valid || requested < MIN_INTERVAL_MS || requested > MAX_INTERVAL_MS) {
            std::cout << "Rate must be a whole number between 50 and 60000 ms.\n";
        } else {
            blinkIntervalMs = requested;
            std::cout << "Blink interval set to " << blinkIntervalMs << " ms.\n";
        }
    } else {
        std::cout << "Unknown command. Type 'help' for commands.\n";
    }
}
} // namespace

int main() {
    std::cout << "LED controller host preview (simulation only; no ESP32 hardware).\n";
    printHelp();

    std::string input;
    while (std::getline(std::cin, input)) {
        handleCommand(trimAndLower(input));
    }
    return 0;
}
#endif
//edit
