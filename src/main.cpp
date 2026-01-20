#include <Arduino.h>

#include <OneWire.h>
#include <DallasTemperature.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>

#include <indexPage.h>

#define FAN 13
#define TEMP 23


const char* ssid = "dracula";
const char* password = "28122007";

String webTemp, webFan;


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


void handle() {
  webTemp = temp;

  if (fanStat) {
    webFan = "Включен";
  }
  else {
    webFan = "Выключен";
  }
  //json_gen_arr_set_string();
  
  String page = String(HTML_CONTENT);
  page.replace("%ESP_IP%", WiFi.localIP().toString());
  server.send(200, "text/html; charset=utf-8", page);

  //server.send(200, "text/html", HTML_CONTENT);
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

  WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
      delay(1000);
      Serial.println("Connecting to WiFi...");
    }
  
  Serial.print("Connected to WiFi, IP: ");
  Serial.println(WiFi.localIP());

  server.on("/", handle);
  server.on("/data", dataSend);
  server.on("/fan", switchFan);
  //server.on("/fan/on", fanON);
  //server.on("/fan/off", fanOFF);

  server.begin();
  Serial.println("HTTP server started");

}


void loop() {
  temp = getTemp();
  Serial.println(temp);
  server.handleClient();
  delay(1000);
}


