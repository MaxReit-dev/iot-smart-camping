#if defined(ARDUINO_ARCH_ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#elif defined(ARDUINO_ARCH_ESP32)
#include <WiFi.h>
#include <WebServer.h>
#endif
#include <time.h>
#include <AutoConnect.h>
#include <PubSubClient.h>

#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <FS.h>
#include "SPIFFS.h"

//#define SEALEVELPRESSURE_HPA (1013.25)
Adafruit_BME280 bme;

#if defined(ARDUINO_ARCH_ESP8266)
ESP8266WebServer Server;
#elif defined(ARDUINO_ARCH_ESP32)
WebServer Server;
#endif


AutoConnect       Portal(Server);
AutoConnectConfig Config;       // Enable autoReconnect supported on v0.9.4
AutoConnectAux    Timezone;

const char* TemperatureTopicSpiff = "/TemperatureTopic.txt";
const char* PressureTopicSpiff = "/PressureTopic.txt";
const char* HumidityTopicSpiff = "/HumidityTopic.txt";
const char* LightTopicSpiff = "/LightTopic.txt";
const char* MoveTopicSpiff = "/MoveTopic.txt";
const char* TimeTopicSpiff = "/TimeTopic.txt";

const char* MqttServerSpiff = "/MqttServer.txt";
const char* MqttUsernameSpiff = "/MqttUsername.txt";
const char* MqttDeviceIdSpiff = "/MqttDeviceId.txt";
const char* MqttPasswordSpiff = "/MqttPasswordTopic.txt";

char* mqttServer = "iotmqtt.htl-klu.at";
char* mqttUsername = "htl-IoT";
char* mqttDeviceId = "SmartCamping";
char* mqttPassword = "iot..2015";


char temperatureTopic[] = "htl/SmartCamping/temperature";
char pressureTopic[] = "htl/SmartCamping/pressure";
char humidityTopic[] = "htl/SmartCamping/humidity";

char lightTopic[] = "htl/SmartCamping/light";

char moveTopic[] = "htl/SmartCamping/move";

char timeTopic[] = "htl/SmartCamping/time";

bool MqttConnecterBool = true;



WiFiClient wifiClient;
PubSubClient client(wifiClient);

long lastMsg = 0;
char msg[50];

static const char AUX_TIMEZONE[] PROGMEM = R"(
{
  "title": "TimeZone",
  "uri": "/timezone",
  "menu": true,
  "element": [
    {
      "name": "caption",
      "type": "ACText",
      "value": "Sets the time zone to get the current local time.",
      "style": "font-family:Arial;font-weight:bold;text-align:center;margin-bottom:10px;color:DarkSlateBlue"
    },
    {
      "name": "timezone",
      "type": "ACSelect",
      "label": "Select TZ name",
      "option": [],
      "selected": 10
    },
    {
      "name": "newline",
      "type": "ACElement",
      "value": "<br>"
    },
    {
      "name": "start",
      "type": "ACSubmit",
      "value": "OK",
      "uri": "/start"
    }
  ]
}
)";

typedef struct {
  const char* zone;
  const char* ntpServer;
  int8_t      tzoff;
} Timezone_t;

static const Timezone_t TZ[] = {
  { "Europe/London", "europe.pool.ntp.org", 0 },
  { "Europe/Berlin", "europe.pool.ntp.org", 1 },
  { "Europe/Helsinki", "europe.pool.ntp.org", 2 },
  { "Europe/Moscow", "europe.pool.ntp.org", 3 },
  { "Asia/Dubai", "asia.pool.ntp.org", 4 },
  { "Asia/Karachi", "asia.pool.ntp.org", 5 },
  { "Asia/Dhaka", "asia.pool.ntp.org", 6 },
  { "Asia/Jakarta", "asia.pool.ntp.org", 7 },
  { "Asia/Manila", "asia.pool.ntp.org", 8 },
  { "Asia/Tokyo", "asia.pool.ntp.org", 9 },
  { "Australia/Brisbane", "oceania.pool.ntp.org", 10 },
  { "Pacific/Noumea", "oceania.pool.ntp.org", 11 },
  { "Pacific/Auckland", "oceania.pool.ntp.org", 12 },
  { "Atlantic/Azores", "europe.pool.ntp.org", -1 },
  { "America/Noronha", "south-america.pool.ntp.org", -2 },
  { "America/Araguaina", "south-america.pool.ntp.org", -3 },
  { "America/Blanc-Sablon", "north-america.pool.ntp.org", -4},
  { "America/New_York", "north-america.pool.ntp.org", -5 },
  { "America/Chicago", "north-america.pool.ntp.org", -6 },
  { "America/Denver", "north-america.pool.ntp.org", -7 },
  { "America/Los_Angeles", "north-america.pool.ntp.org", -8 },
  { "America/Anchorage", "north-america.pool.ntp.org", -9 },
  { "Pacific/Honolulu", "north-america.pool.ntp.org", -10 },
  { "Pacific/Samoa", "oceania.pool.ntp.org", -11 }
};



String temperatureMQTT(){
  String bmeTemperature = String(bme.readTemperature());
  return bmeTemperature + "C°";
}
String pressureMQTT(){
  String bmePressure = String(bme.readPressure() / 100.0F);
  return bmePressure + "hpA";
}
String humidityMQTT(){
  String bmeHumidity = String(bme.readHumidity());
  return bmeHumidity + "%";
}
String lightMQTT(){
  int lightVal = analogRead(32);
  float lightPercent = lightVal*100.0/4095.0;
  String lightValuesString = String(lightPercent);
  if(lightPercent <= 30.0){
    lightValuesString = lightValuesString + ": Dunkel";
  }else if(lightPercent > 30.0 && lightPercent <= 50.0){
    lightValuesString = lightValuesString + ": Duester";;
  }else if(lightPercent > 50.0 && lightPercent <= 70.0){
    lightValuesString = lightValuesString + ": Hell";
  }else if(lightPercent > 70.0){
    lightValuesString = lightValuesString + ": Zu Hell";
  }
  return lightValuesString;
}
String moveMQTT(){
  int movePin = 33;
  pinMode(movePin, INPUT);
  String moveString = "Bewegung: ";
  boolean moveS = digitalRead(movePin);
  if(moveS){
    moveString = moveString+"JA";
  }else{
    moveString = moveString+"NEIN";
  }
  return moveString;
}
String timeMQTT(){
  static const char *wd[7] = { "Sun","Mon","Tue","Wed","Thr","Fri","Sat" };
  struct tm *tm;
  time_t  t;
  char  dateTime[26];

  t = time(NULL);
  tm = localtime(&t);
  sprintf(dateTime, "%04d/%02d/%02d(%s) %02d:%02d:%02d.",
    tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday,
    wd[tm->tm_wday],
    tm->tm_hour, tm->tm_min, tm->tm_sec);
    String zeit = dateTime;
    return zeit;
}
String weatherHTML(){
  String Temperatur = String(bme.readTemperature());
  String Pressure = String(bme.readPressure() / 100.0F);
  String readHumidity = String(bme.readHumidity());
  //String bmereadAltitiude = String(bme.readAltitude(SEALEVELPRESSURE_HPA));

  String weathersValuesHTML="Derzeitige Temperatur: "+Temperatur+"*C<br>"
  +"Luftdruck: "+Pressure+"hPa<br>"
  +"Lueftfeuchtigkeit: "+readHumidity+"%<br>";
  //+"Hoehenmeter: "+bmereadAltitiude+"m<br>";

  return weathersValuesHTML;
}
String lightHTML(){
  int lightVal = analogRead(32);
  float lightPercent = lightVal*100.0/4095.0;
  String lightValuesString = String(lightPercent);

  String lightHTML = "Derzeitige Helligkeit (in Prozent%) :"+lightValuesString;
 
  if(lightPercent <= 30.0){
    lightHTML = lightHTML + "<br>Dunkel";
  }else if(lightPercent > 30.0 && lightPercent <= 50.0){
    lightHTML = lightHTML + "<br>Duester";;
  }else if(lightPercent > 50.0 && lightPercent <= 70.0){
    lightHTML = lightHTML + "<br>Hell";
  }else if(lightPercent > 70.0){
    lightHTML = lightHTML + "<br>Zu Hell";
  }
  return lightHTML;
}
String moveHTML(){
  int movePin = 33;
  pinMode(movePin, INPUT);
  String moveHTML = "Bewegung: ";
  boolean moveS = digitalRead(movePin);
  if(moveS){
    moveHTML = moveHTML+"JA<br>";
  }else{
    moveHTML = moveHTML+"NEIN<br>";
  }
  return moveHTML;
}

void rootPage() {
  String  content =
    "<html>"
    "<head>"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
    "<script type=\"text/javascript\">"
    "setTimeout(\"location.reload()\", 1000);"
    "</script>"
    "</head>"
    "<body>"
    "<h2 align=\"center\" style=\"color:green;margin:20px;\">"+weatherHTML()+"</h2>"
    "<h2 align=\"center\" style=\"color:orange;margin:20px;\">"+lightHTML()+"</h2>"
    "<h2 align=\"center\" style=\"color:red;margin:20px;\">"+moveHTML()+"</h2>"
    "<h3 style=\"text-align:center;margin:10px;\">{{DateTime}}</h3>"
    "<p align=\"center\" style=\"color:gray;\">Aktualisieren sie die Website falls Fehler bei der Aktualisierung auftreten!</p>"
    "<p></p><p style=\"padding-top:15px;text-align:center\">" AUTOCONNECT_LINK(COG_24) "</p>"
    "</body>"
    "</html>";
  
  static const char *wd[7] = { "Sun","Mon","Tue","Wed","Thr","Fri","Sat" };
  struct tm *tm;
  time_t  t;
  char    dateTime[26];

  t = time(NULL);
  tm = localtime(&t);
  sprintf(dateTime, "%04d/%02d/%02d(%s) %02d:%02d:%02d.",
    tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday,
    wd[tm->tm_wday],
    tm->tm_hour, tm->tm_min, tm->tm_sec);
  content.replace("{{DateTime}}", String(dateTime));
  Server.send(200, "text/html", content);
}

void startPage() {
  // Retrieve the value of AutoConnectElement with arg function of WebServer class.
  // Values are accessible with the element name.
  String  tz = Server.arg("timezone");

  for (uint8_t n = 0; n < sizeof(TZ) / sizeof(Timezone_t); n++) {
    String  tzName = String(TZ[n].zone);
    if (tz.equalsIgnoreCase(tzName)) {
      configTime(TZ[n].tzoff * 3600, 0, TZ[n].ntpServer);
      Serial.println("Time zone: " + tz);
      Serial.println("ntp server: " + String(TZ[n].ntpServer));
      break;
    }
  }

  // The /start page just constitutes timezone,
  // it redirects to the root page without the content response.
  Server.sendHeader("Location", String("http://") + Server.client().localIP().toString() + String("/"));
  Server.send(302, "text/plain", "");
  Server.client().flush();
  Server.client().stop();
}

void reconnect(){
  Serial.println();
  Serial.print("Verbinde zu dem MQTT-Broker");
  
  if (!client.connected()) 
  {
    if (client.connect(mqttDeviceId, mqttUsername, mqttPassword)) 
    {
      Serial.println("...Verbunden!!");
      Serial.println();
     // client.subscribe(subTopic);
    } else 
    {
      Serial.print("...Fehlgeschlagen, rc=");
      Serial.print(client.state());
      Serial.println("...Geben sie in der Konsole reconnectMqtt ein um neuzustarten!");
      Serial.println();
      delay(5000);
    }
  }
}

void MqttConfigurator(){
  delay(50);
  char command[50];
    
  int i = 0;
  while(Serial.available() > 0){
    char inchar=Serial.read();
    command[i]=inchar; 
    i++;
    command[i]='\0'; 
    }
              
  char* ptr = strtok(command, " ");
  String befehl[4];
  befehl[0] = ptr;

  if(befehl[0].equals("help")){
    Serial.println("Um die derzeitige Autoconnect IP auszugeben: showIP");
    Serial.println("Um das SPIFF Dateisystem zu formatieren: formatSpiff");
    Serial.println("Zum Stoppen des MQTT-Brokers für die Konfiguration: stopMqtt");
    Serial.println("Zum Starten des MQTT-Brokers nach der Konfiguration: reconnectMqtt");
    Serial.println("Zum Ändern des MQTT Protokolles: set (IhrTopic ihreÄnderung)");
    Serial.println("Zum Wiederherstellen der STANDARD-Einstellungen des MQTT Protokolles: reset MqttTopics/MqttServerSettings");
    Serial.println();
  }else if(befehl[0].equals("showIP")){
    Serial.println("Derzeitige Autoconnect IP: ");
    Serial.print(WiFi.localIP().toString());
    Serial.println();
  }else if(befehl[0].equals("formatSpiff")){
    if(SPIFFS.format())
    {
      Serial.println("Datei-System formatiert");
    }
    else
    {
      Serial.println("Datei-System formatiert Error");
    }
  }else if(befehl[0].equals("reconnectMqtt")){
    Serial.println("MQTT-Broker wird reconnected");
    Serial.println();
    MqttConnecterBool = true;
  }else if(befehl[0].equals("stopMqtt")){
    Serial.println("MQTT-Broker wird gestoppt");
    Serial.println();
    MqttConnecterBool = false;
  }else if(befehl[0].equals("set")){
    ptr = strtok(NULL, " ");
    befehl[1] = ptr;
    if(befehl[1].equals("TemperatureTopic")){
      ptr = strtok(NULL, " ");
      strcpy(temperatureTopic, ptr); 
      File SpiffTemperatureWrite = SPIFFS.open(TemperatureTopicSpiff, "w");
      SpiffTemperatureWrite.print(temperatureTopic);
      SpiffTemperatureWrite.close();  
      Serial.print("TemperatureTopic geändert zu: ");
      Serial.println(temperatureTopic);
      Serial.println();
      }else if(befehl[1].equals("PressureTopic")){
      ptr = strtok(NULL, " ");
      strcpy(pressureTopic, ptr);
      File SpiffPressureWrite = SPIFFS.open(PressureTopicSpiff, "w");
      SpiffPressureWrite.print(pressureTopic);
      SpiffPressureWrite.close();
      Serial.print("PressureTopic geändert zu: ");
      Serial.println(pressureTopic);
      Serial.println();
      }else if(befehl[1].equals("HumidityTopic")){
      ptr = strtok(NULL, " ");
      strcpy(humidityTopic, ptr);
      File SpiffHumidityWrite = SPIFFS.open(HumidityTopicSpiff, "w");
      SpiffHumidityWrite.print(humidityTopic);
      SpiffHumidityWrite.close();
      Serial.print("HumidityTopic geändert zu: ");
      Serial.println(humidityTopic);      
      Serial.println();
      }else if(befehl[1].equals("LightTopic")){
      ptr = strtok(NULL, " ");
      strcpy(lightTopic, ptr);
      File SpiffLightWrite = SPIFFS.open(LightTopicSpiff, "w");
      SpiffLightWrite.print(lightTopic);
      SpiffLightWrite.close();
      Serial.print("LightTopic geändert zu: ");
      Serial.println(lightTopic);      
      Serial.println();
      }else if(befehl[1].equals("MoveTopic")){
      ptr = strtok(NULL, " ");
      strcpy(moveTopic, ptr);
      File SpiffMoveWrite = SPIFFS.open(MoveTopicSpiff, "w");      
      SpiffMoveWrite.print(moveTopic);
      SpiffMoveWrite.close();
      Serial.print("MoveTopic geändert zu: ");
      Serial.println(moveTopic);      
      Serial.println();
      }else if(befehl[1].equals("TimeTopic")){
      ptr = strtok(NULL, " ");
      strcpy(timeTopic, ptr);
      File SpiffTimeWrite = SPIFFS.open(TimeTopicSpiff, "w");      
      SpiffTimeWrite.print(timeTopic);
      SpiffTimeWrite.close();
      Serial.print("TimeTopic geändert zu: ");
      Serial.println(timeTopic);      
      Serial.println();
      }else if(befehl[1].equals("MqttServer")){
      ptr = strtok(NULL, " ");
      mqttServer = ptr;
      client.setServer(mqttServer, 1883);
      File SpiffMqttServerWrite = SPIFFS.open(MqttServerSpiff, "w");    
      SpiffMqttServerWrite.print(mqttServer);
      SpiffMqttServerWrite.close();
      Serial.print("MqttServer geändert zu: ");
      Serial.println(mqttServer);      
      Serial.println();
      }else if(befehl[1].equals("MqttUsername")){
      ptr = strtok(NULL, " ");
      mqttUsername = ptr;
      File SpiffMqttUsernameWrite = SPIFFS.open(MqttUsernameSpiff, "w");      
      SpiffMqttUsernameWrite.print(mqttUsername);
      SpiffMqttUsernameWrite.close();
      Serial.print("MqttUsername geändert zu: ");
      Serial.println(mqttUsername);     
      Serial.println();
      }else if(befehl[1].equals("MqttDeviceId")){
      ptr = strtok(NULL, " ");
      mqttDeviceId = ptr;
      File SpiffMqttDeviceIdWrite = SPIFFS.open(MqttDeviceIdSpiff, "w");  
      SpiffMqttDeviceIdWrite.print(mqttDeviceId);
      SpiffMqttDeviceIdWrite.close();
      Serial.print("MqttDeviceId geändert zu: ");
      Serial.println(mqttDeviceId);      
      Serial.println();
      }else if(befehl[1].equals("MqttPassword")){
      ptr = strtok(NULL, " ");
      mqttPassword = ptr;
      File SpiffMqttPasswordWrite = SPIFFS.open(MqttPasswordSpiff, "w");
      SpiffMqttPasswordWrite.print(mqttPassword);
      SpiffMqttPasswordWrite.close();
      Serial.print("MqttPassword geändert zu: ");
      Serial.println(mqttPassword);      
      Serial.println();
    }else{
      Serial.println("Unbekannter 'set' Befehl!");
    }
  }else if(befehl[0].equals("reset")){
    ptr = strtok(NULL, " ");
    befehl[1] = ptr;
     if(befehl[1].equals("MqttTopics")){
       ptr="htl/SmartCamping/temperature";
       strcpy(temperatureTopic, ptr);       
       File SpiffTemperatureWrite = SPIFFS.open(TemperatureTopicSpiff, "w");
       SpiffTemperatureWrite.print(temperatureTopic);
       SpiffTemperatureWrite.close(); 
       ptr="htl/SmartCamping/pressure";
       strcpy(pressureTopic, ptr);
       File SpiffPressureWrite = SPIFFS.open(PressureTopicSpiff, "w");
       SpiffPressureWrite.print(pressureTopic);
       SpiffPressureWrite.close(); 
       ptr="htl/SmartCamping/humidity";
       strcpy(humidityTopic, ptr);
       File SpiffHumidityWrite = SPIFFS.open(HumidityTopicSpiff, "w");
       SpiffHumidityWrite.print(humidityTopic);
       SpiffHumidityWrite.close();
       ptr="htl/SmartCamping/light";
       strcpy(lightTopic, ptr);
       File SpiffLightWrite = SPIFFS.open(LightTopicSpiff, "w");
       SpiffLightWrite.print(lightTopic);
       SpiffLightWrite.close();
       ptr="htl/SmartCamping/move";
       strcpy(moveTopic, ptr);
       File SpiffMoveWrite = SPIFFS.open(MoveTopicSpiff, "w");      
       SpiffMoveWrite.print(moveTopic);
       SpiffMoveWrite.close();
       ptr="htl/SmartCamping/time";
       strcpy(timeTopic, ptr);
       File SpiffTimeWrite = SPIFFS.open(TimeTopicSpiff, "w");      
       SpiffTimeWrite.print(timeTopic);
       SpiffTimeWrite.close();
   
       Serial.println("Die MQTT-Topics werden zu den STANDARD-Einstellungen geändert:");
       Serial.print("TemperatureTopic: ");
       Serial.println(temperatureTopic);
       Serial.print("PressureTopic: ");
       Serial.println(pressureTopic);
       Serial.print("HumidityTopic: ");
       Serial.println(humidityTopic);
       Serial.print("LightTopic: ");
       Serial.println(lightTopic);
       Serial.print("MoveTopic: ");
       Serial.println(moveTopic);
       Serial.print("TimeTopic: ");
       Serial.println(timeTopic);
       Serial.println();
      }else if(befehl[1].equals("MqttServerSettings")){
       mqttServer = "iotmqtt.htl-klu.at";
       File SpiffMqttServerWrite = SPIFFS.open(MqttServerSpiff, "w");    
       SpiffMqttServerWrite.print(mqttServer);
       SpiffMqttServerWrite.close();
       mqttUsername = "htl-IoT";
       File SpiffMqttUsernameWrite = SPIFFS.open(MqttUsernameSpiff, "w");      
       SpiffMqttUsernameWrite.print(mqttUsername);
       SpiffMqttUsernameWrite.close();
       mqttDeviceId = "SmartCamping";
       File SpiffMqttDeviceIdWrite = SPIFFS.open(MqttDeviceIdSpiff, "w");  
       SpiffMqttDeviceIdWrite.print(mqttDeviceId);
       SpiffMqttDeviceIdWrite.close();
       mqttPassword = "iot..2015";
       File SpiffMqttPasswordWrite = SPIFFS.open(MqttPasswordSpiff, "w");
       SpiffMqttPasswordWrite.print(mqttPassword);
       SpiffMqttPasswordWrite.close();
       Serial.println("Die MQTT-Server-Settings werden zu STANDARD-Einstellungen geändert:");
       Serial.print("MqttServer: ");
       Serial.println(mqttServer);
       Serial.print("MqttUsername: ");
       Serial.println(mqttUsername);
       Serial.print("MqttDeviceId: ");
       Serial.println(mqttDeviceId);
       Serial.print("MqttPassword: ");
       Serial.println(mqttPassword);
       Serial.println();
      }else{
      Serial.println("Unbekannter 'reset' Befehl!");
     }
  }else{
   Serial.println("Unbekannter Befehl: 'help' für eine Liste der Befehle!");
  }
}

void MqttSpiff(){
  //Initialize File System
  if(SPIFFS.begin())
  {
    Serial.println("SPIFFS Initialisierung....OK");
  }
  else
  {
    Serial.println("SPIFFS Initialisierung...Fehler!");
  }

  //Auskommentieren um den MQTT Spiff Speicher zu formatieren
  //Format File System
  //if(SPIFFS.format())
  //{
  //  Serial.println("Datei-System formatiert");
  //}
  //else
  //{
  //  Serial.println("Datei-System formatiert Error");
  //}

  File SpiffTemperatureRead = SPIFFS.open(TemperatureTopicSpiff, "r");
  String SpiffTemperatureReadString = SpiffTemperatureRead.readStringUntil('\n');
  const char* SpiffTemperatureReadPointer = SpiffTemperatureReadString.c_str();

  if(SpiffTemperatureReadString == ""){
  }else{
    strcpy(temperatureTopic, SpiffTemperatureReadPointer);
  }

  File SpiffPressureRead = SPIFFS.open(PressureTopicSpiff, "r");
  String SpiffPressureReadString = SpiffPressureRead.readStringUntil('\n');
  const char* SpiffPressureReadPointer = SpiffPressureReadString.c_str();

  if(SpiffPressureReadString == ""){
  }else{
    strcpy(pressureTopic, SpiffPressureReadPointer);
  }

  File SpiffHumidityRead = SPIFFS.open(HumidityTopicSpiff, "r");
  String SpiffHumidityReadString = SpiffHumidityRead.readStringUntil('\n');
  const char* SpiffHumidityReadPointer = SpiffHumidityReadString.c_str();

  if(SpiffHumidityReadString == ""){
  }else{
    strcpy(humidityTopic, SpiffHumidityReadPointer);
  }

  File SpiffLightRead = SPIFFS.open(LightTopicSpiff, "r");
  String SpiffLightReadString = SpiffLightRead.readStringUntil('\n');
  const char* SpiffLightReadPointer = SpiffLightReadString.c_str();

  if(SpiffLightReadString == ""){
  }else{
    strcpy(lightTopic, SpiffLightReadPointer);
  }
 
  File SpiffMoveRead = SPIFFS.open(MoveTopicSpiff, "r");
  String SpiffMoveReadString = SpiffMoveRead.readStringUntil('\n');
  const char* SpiffMoveReadPointer = SpiffMoveReadString.c_str();

  if(SpiffMoveReadString == ""){
  }else{
    strcpy(moveTopic, SpiffMoveReadPointer);
  }

  File SpiffTimeRead = SPIFFS.open(TimeTopicSpiff, "r");
  String SpiffTimeReadString = SpiffTimeRead.readStringUntil('\n');
  const char* SpiffTimeReadPointer = SpiffTimeReadString.c_str();
  if(SpiffTimeReadString == ""){
  }else{
    strcpy(timeTopic, SpiffTimeReadPointer);
  }


  File SpiffMqttServerRead = SPIFFS.open(MqttServerSpiff, "r");
  String SpiffMqttServerReadString = SpiffMqttServerRead.readStringUntil('\n');
  const char* SpiffMqttServerReadPointer = SpiffMqttServerReadString.c_str();

  if(SpiffMqttServerReadString == ""){
  }else{
    strcpy(mqttServer, SpiffMqttServerReadPointer);
  }

  File SpiffMqttUsernameRead = SPIFFS.open(MqttUsernameSpiff, "r");
  String SpiffMqttUsernameReadString = SpiffMqttUsernameRead.readStringUntil('\n');
  const char* SpiffMqttUsernameReadPointer = SpiffMqttUsernameReadString.c_str();

  if(SpiffMqttUsernameReadString == ""){
  }else{
    strcpy(mqttUsername, SpiffMqttUsernameReadPointer);
  }

  File SpiffMqttDeviceIdRead = SPIFFS.open(MqttDeviceIdSpiff, "r");
  String SpiffMqttDeviceIdReadString = SpiffMqttDeviceIdRead.readStringUntil('\n');
  const char* SpiffMqttDeviceIdReadPointer = SpiffMqttDeviceIdReadString.c_str();

  if(SpiffMqttDeviceIdReadString == ""){
  }else{
    strcpy(mqttDeviceId, SpiffMqttDeviceIdReadPointer);
  }

  File SpiffMqttPasswordRead = SPIFFS.open(MqttPasswordSpiff, "r");
  String SpiffMqttPasswordReadString = SpiffMqttPasswordRead.readStringUntil('\n');
  const char* SpiffMqttPasswordReadPointer = SpiffMqttPasswordReadString.c_str();

  if(SpiffMqttPasswordReadString == ""){
  }else{
    strcpy(mqttPassword, SpiffMqttPasswordReadPointer);
  }

  Serial.println("Derzeit eingestellte MQTT Topics:");
  Serial.println(temperatureTopic);
  Serial.println(pressureTopic);
  Serial.println(humidityTopic);
  Serial.println(lightTopic);
  Serial.println(moveTopic);
  Serial.println(timeTopic);
  Serial.println();
  Serial.println("Derzeit eingestellte MQTT-Server Settings");
  Serial.println(mqttServer);
  Serial.println(mqttUsername);
  Serial.println(mqttDeviceId);
  Serial.println(mqttPassword);
  Serial.println();
}

void setup() {
  delay(1000);
  Serial.begin(115200);
  Serial.println();

  //Setup AutoConnect
  Config.autoReconnect = true;
  Config.hostName = "Smart_Camping_Konfigurator";
  
  Portal.config(Config);

  Timezone.load(AUX_TIMEZONE);
  
  AutoConnectSelect&  tz = Timezone["timezone"].as<AutoConnectSelect>();
  for (uint8_t n = 0; n < sizeof(TZ) / sizeof(Timezone_t); n++) {
    tz.add(String(TZ[n].zone));
  }

  Portal.join({ Timezone });        // Register aux. page

  Server.on("/", rootPage);
  Server.on("/start", startPage);   // Set NTP server trigger handler

  //Start WIFI Connection
  Serial.println("Erstelle Netzwerk und versuche zu verbinden...");
  // Establish a connection with an autoReconnect option.
  if (Portal.begin()) {
    Serial.println("WiFi verbunden: " + WiFi.localIP().toString());
    #if defined(ARDUINO_ARCH_ESP8266)
    Serial.println(WiFi.hostname());
    #elif defined(ARDUINO_ARCH_ESP32)
    Serial.println(WiFi.getHostname());
    #endif
  }

  //Sensor Test
  Serial.println("-- Testen der Sensoren --");

  bool status;
  
  status = bme.begin(0x76);  
  if (!status) {
    Serial.println("Es konnte keine Sensoren gefunden werden, überprüfen sie die Anschlüsse");
    while (1);
  }

  Serial.println("Alle Sensoren gefunden");
  Serial.println();

  //Start Mqtt Spiff
  MqttSpiff();
  
  //Set MQTT Server
  client.setServer(mqttServer, 1883);
  //client.setCallback(callback);

  long lastMsg = 0;
  char msg[50];

  //Start Message for MQTT Configurator
  Serial.println("--------Smart-Camping MQTT KONFIGURATOR--------");
  Serial.println("Um ein MQTT Topic, oder den MQTT Broker, zu konfigurieren beginnen sie mit set!");
  Serial.println("Tippen sie help für eine Liste aller Befehle");
  


}

void loop() {
  //AutoConnectLoop
  Portal.handleClient();

  //MQTT Configurator
  if(Serial.available() > 0){
    MqttConfigurator();
  }

  if(MqttConnecterBool){
    if (!client.connected()) 
    { 
    reconnect();
    }
  }

     //MQTT Sending Data
  client.loop();

  if(MqttConnecterBool){
    long now = millis();
    if (now - lastMsg > 10000) 
    {
      lastMsg = now;
      client.publish(temperatureTopic, String(temperatureMQTT()).c_str());
      client.publish(pressureTopic, String(pressureMQTT()).c_str());
      client.publish(humidityTopic, String(humidityMQTT()).c_str());
   
      client.publish(lightTopic, String(lightMQTT()).c_str());
    
      client.publish(moveTopic, String(moveMQTT()).c_str());

      client.publish(timeTopic, String(timeMQTT()).c_str());
  
    }
  } 
}
