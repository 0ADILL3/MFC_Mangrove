#include <Wire.h>
#include <INA226.h>
#include <JSON_Manager.h>
#include <Time_Manager.h>
#include <Serial_Manager.h>
#include <Step_Runner.h>
#include <WiFi.h>
#include <MQTT_Manager.h>
#include "I2C_Scanner.cpp"

#define WIFI_SSID      "Realme Note 50"
#define WIFI_PASSWORD  ""

#define MQTT_SERVER    "broker.emqx.io"
#define MQTT_PORT      1883
#define MQTT_USERNAME  ""
#define MQTT_PASSWORD  ""
#define MQTT_CLIENT_ID "probolinggo sonneratia 1"
#define MQTT_TOPIC     "MFC_Mangrove/probolinggo sonneratia 1"

INA226 ina226(0x44);
I2C_Scanner scanner;
JSON_Manager doc;
Time_Manager now;
Step_Runner read_task;
Step_Runner save_task;
Serial_Manager serial;
WiFiClient wifi_client;
MQTT_Manager mqtt_client(wifi_client);
JSON_Manager doc_mqtt;

float r_shunt               = 0.1;

float voltage               = 0;
float v_r_shunt_mv          = 0;
float current               = 0;
float power                 = 0;

bool start_saving           = true;
unsigned long save_interval = 1000UL * 60UL * 5UL;

void reset_saved()
{
  doc.clear();
  (doc.save_to_file()) ? Serial.println("Data berhasil dihapus!") : Serial.println("Gagal menghapus data!");
  delay(1000);
  ESP.restart();
}

void print_saved()
{
  doc.load_from_file();
  Serial.print("data = ");
  doc.print();
  Serial.println();
}

void save()
{
  doc.set<String>("Tanggal", now.get_time_f("%Y-%m-%d"));
  doc.add_array("Waktu", now.get_time_f("%H:%M"));
  doc.add_array("Tegangan", voltage);
  doc.add_array("Arus", fabs(current));
  doc.add_array("Daya", fabs(power));

  (doc.save_to_file()) ? Serial.println("Data berhasil disimpan!") : Serial.println("Gagal menyimpan data!");

  doc_mqtt.set<float>("Tegangan", voltage);
  doc_mqtt.set<float>("Arus", fabs(current));
  doc_mqtt.set<float>("Daya", fabs(power));

  mqtt_client.publish(MQTT_TOPIC, doc_mqtt.stringify().c_str());
}

void read()
{
  voltage = ina226.getBusVoltage();
  v_r_shunt_mv = ina226.getShuntVoltage_mV();
  current = (v_r_shunt_mv / 1000.0) / r_shunt;
  power = voltage * current;

  analogWrite(2, min(1023, int(voltage/3.3*1023)));
  Serial.println(now.get_time_f());
  Serial.printf("save interval : %d\n", save_interval);
  Serial.printf("saving status : %d\n", start_saving);
  
  Serial.print("Tegangan      : ");
  Serial.print(voltage, 3);
  Serial.println(" V");
  Serial.print("Arus          : ");
  Serial.print(current, 6); 
  Serial.println(" A");
  Serial.print("Daya          : ");
  Serial.print(power, 6);
  Serial.println(" W");
  Serial.println("-----------------------");
  doc.storage_info();
}

void parse_serial()
{
  String raw = serial.raw_serial();

  const Parsed_Args &data = serial.get_args(raw);
  
  if (!data.available) {return;}

  const String &cmd = data.args[0];
  const String &value = data.args[1];
  
  now.serial_feed_handler(raw);

  if      (cmd == "reset") {Serial.println("reseting..."); reset_saved();}
  else if (cmd == "start") {Serial.println("starting..."); start_saving = true;}
  else if (cmd == "stop") {Serial.println("stoping..."); start_saving = false;}
  else if (cmd == "print") {Serial.println("printing..."); print_saved();}
  else if (cmd == "set") {save_interval = strtoul(value.c_str(), NULL, 10); Serial.printf("save_interval: %ld", save_interval);}
}

void WiFi_connect()
{
  Serial.println();
  Serial.print("Menghubungkan ke: ");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED)
  {
    digitalWrite(2, 0);
    delay(500);
    digitalWrite(2, 1);
    delay(500);
  }

  Serial.println("");
  Serial.println("WiFi Berhasil Terhubung!");
  Serial.print("Alamat IP ESP32: ");
  Serial.println(WiFi.localIP());
}

void WiFi_reconnect()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("Koneksi WiFi terputus. Menghubungkan kembali...");
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    delay(5000);
  }
}

void setup()
{
  pinMode(2, OUTPUT);
  digitalWrite(2, 1);

  serial.begin(115200);
  
  Wire.begin(21, 22);
  scanner.scan();
  
  if (!ina226.begin())
  {
    Serial.println("INA226 not available!");
    while (true) {digitalWrite(2, 0);delay(500);digitalWrite(2, 1);delay(500);}
  }
  ina226.setMaxCurrentShunt(3.2, r_shunt);
  
  doc.begin();
  doc.load_from_file();

  now.begin();

  WiFi_connect();

  mqtt_client.begin(MQTT_SERVER, MQTT_PORT, MQTT_USERNAME, MQTT_PASSWORD, MQTT_CLIENT_ID, MQTT_TOPIC);
}

void loop()
{
  parse_serial();

  WiFi_reconnect();

  mqtt_client.loop_start();

  read_task.run(read, 1000);
  if (start_saving) {save_task.run(save, save_interval);}
}