#include <Arduino.h>

#include <OneWire.h>
#include <DallasTemperature.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <EEPROM.h>

//#include <loginPage.h>
#include <indexPage.h>

#define FAN 13
#define TEMP 23
#define EEPROM_SIZE 200


String ssid, password, webTemp, webFan;
const char* ap_ssid = "ESP32_Config";
bool fanStat;
float temp;


OneWire oneWire(TEMP);
DallasTemperature sensors(&oneWire);

WebServer server(80);


float getTemp() {
  sensors.requestTemperatures();
  delay(750);
  temp = sensors.getTempCByIndex(0);
  return temp;
}

void fanON() {
  fanStat = true;
  digitalWrite(FAN, fanStat);
}

void fanOFF() {
  fanStat = false;
  digitalWrite(FAN, fanStat);
}


void clearEEPROM() {
    for (int i = 0; i < 512; i++) EEPROM.write(i, '\0');
    EEPROM.commit();
}


String readStringFromEEPROM(int startAddr) {
  String data = "";
  char c;
  for (int i = startAddr; i < startAddr + 50; i++) {
    c = EEPROM.read(i);
    if (c == '\0') break;
    data += c;
  }
  return data;
}


void writeStringToEEPROM(int startAddr, String data) {
  for (int i = 0; i < 50; i++) {
    if (i < data.length()) EEPROM.write(startAddr + i, data[i]);
    else EEPROM.write(startAddr + i, '\0');
  }
  EEPROM.commit();
}


void eraseCredentials() {
    for (int i = 0; i < 100; i++) EEPROM.write(i, '\0');
    EEPROM.commit();
    server.send(200, "text/html", "<h3> Credentials Erased! Rebooting...</h3>");
    delay(2000);
    ESP.restart();
}


bool connectWiFi() {
  if (ssid == "" || password == "") return false;

  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid.c_str(), password.c_str());

  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 20) {
    delay(500);
    Serial.print(".");
    retry++;
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("✅ Connected to WiFi!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    return true;
  } else {
    Serial.println("❌ Connection Failed!");
    return false;
  }
}


void handleDashboard() {
    String html = "<html><head><title>ESP32 WiFi Dashboard</title>";
    html += "<style>body{font-family:Arial;text-align:center;background:#101010;color:#00FF99;}</style></head><body>";
    html += "<h2>ESP32 Wi-Fi Manager Dashboard</h2>";

    if (WiFi.status() == WL_CONNECTED) {
      html += "<p><b>Network:</b> " + WiFi.SSID() + "</p>";
      html += "<p><b>IP Address:</b> " + WiFi.localIP().toString() + "</p>";
      html += "<p><b>Signal Strength:</b> " + String(WiFi.RSSI()) + " dBm</p>";
      html += "<p><b>Status:</b>Connected</p>";
    } else {
      html += "<p><b>Status:</b>Disconnected</p>";
    }

    html += "<br><button onclick=\"location.href='/'\">Change Wi-Fi</button>";
    html += "<button onclick=\"location.href='/reset'\">Erase Credentials</button>";
    html += "</body></html>";

    server.send(200, "text/html", html);
}


void handleRoot() {
    String html = "<html><head><title>WiFi Setup</title></head><body>";
    html += "<h2>ESP32 WiFi Setup</h2>";
    html += "<form action='/save' method='POST'>";
    html += "SSID:<br><input type='text' name='ssid'><br>";
    html += "Password:<br><input type='password' name='pass'><br><br>";
    html += "<input type='submit' value='Save Wi-Fi'>";
    html += "</form>";
    html += "<br><a href='/dashboard'>Go to Dashboard</a>";
    html += "</body></html>";
    server.send(200, "text/html", html);
}


void handleSave() {
  String newSSID = server.arg("ssid");
  String newPass = server.arg("pass");

  if (newSSID.length() > 0 && newPass.length() > 0) {
    writeStringToEEPROM(0, newSSID);
    writeStringToEEPROM(50, newPass);
    server.send(200, "text/html", "<h3>✅ Saved! Rebooting...</h3>");
    delay(2000);
    ESP.restart();
  } else {
    server.send(200, "text/html", "<h3>❌ Invalid Input! Try Again.</h3>");
  }
}


void startAPMode() {

    WiFi.mode(WIFI_AP);
    WiFi.softAP("ESP32_Setup");
    IPAddress IP = WiFi.softAPIP();
    Serial.print("Access Point started at: ");
    Serial.println(IP);

    server.on("/", handleRoot);
    server.on("/dashboard", handleDashboard);
    server.on("/reset", eraseCredentials);
    server.on("/save", handleSave);
    server.begin();

    Serial.println("Configuration Portal is active!");
}


void handle() {
  webTemp = temp;

  if (fanStat) {
    webFan = "Включен";
  }
  else {
    webFan = "Выключен";
  }

  String page = String(HTML_CONTENT);
  page.replace("%ESP_IP%", WiFi.localIP().toString());
  server.send(200, "text/html; charset=utf-8", page);
}


void dataSend() {
  StaticJsonDocument<200> doc;
        doc["temperature"] = temp;
        doc["fan"] = fanStat;
        
        String response;
        serializeJson(doc, response);
        server.send(200, "application/json", response);
}


void switchFan() {
  if (server.hasArg("state")) {
            String state = server.arg("state");
            if (state == "on") {
                fanON();
                Serial.println("Вентилятор ВКЛ");
            } else if (state == "off") {
                fanOFF();
                Serial.println("Вентилятор ВЫКЛ");
            }
            server.send(200, "text/plain", "OK");
        } else {
            server.send(400, "text/plain", "Неверный запрос");
        }
}


void setup() {
  pinMode(FAN, OUTPUT);
  Serial.begin(9600);
  sensors.begin();
  EEPROM.begin(EEPROM_SIZE);

  ssid = readStringFromEEPROM(0);
  password = readStringFromEEPROM(50);

  Serial.println("Stored SSID: " + ssid);
  Serial.println("Stored Password: " + password);

  if (!connectWiFi()) {
    startAPMode();
  }
  
  Serial.print("Connected to WiFi, IP: ");
  Serial.println(WiFi.localIP());

  server.on("/", handle);
  server.on("/data", dataSend);
  server.on("/fan", switchFan);

  server.begin();
  Serial.println("HTTP server started");
}


void loop() {
  temp = getTemp();
  Serial.println(temp);
  server.handleClient();
  delay(1000);
}
