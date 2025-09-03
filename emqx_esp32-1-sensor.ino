#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <Q2HX711.h>

#define CLOCK_PIN 33
#define DATA_PIN 34

Q2HX711 sensor(DATA_PIN, CLOCK_PIN);
  
const float densidade_agua = 1000.0;
const float gravidade = 9.81;

const long raw_zero = 16736722;
const long raw_full = 8941139;

const char* ssid = "Fulecao";
const char* senha = "12309091";


const char* mqtt_broker = "r22d4321.ala.us-east-1.emqxsl.com";
const int mqtt_port = 8883;
const char* mqtt_user = "esp32_barragem";     
const char* mqtt_pass = "31999658258";     
const char* mqtt_topic = "barragem/nivel";


const char* ca_cert = \
"-----BEGIN CERTIFICATE-----\n" \
"MIIDrzCCApegAwIBAgIQCDvgVpBCRrGhdWrJWZHHSjANBgkqhkiG9w0BAQUFADBh\n" \
"MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3\n" \
"d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBD\n" \
"QTAeFw0wNjExMTAwMDAwMDBaFw0zMTExMTAwMDAwMDBaMGExCzAJBgNVBAYTAlVT\n" \
"MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j\n" \
"b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IENBMIIBIjANBgkqhkiG\n" \
"9w0BAQEFAAOCAQ8AMIIBCgKCAQEA4jvhEXLeqKTTo1eqUKKPC3eQyaKl7hLOllsB\n" \
"CSDMAZOnTjC3U/dDxGkAV53ijSLdhwZAAIEJzs4bg7/fzTtxRuLWZscFs3YnFo97\n" \
"nh6Vfe63SKMI2tavegw5BmV/Sl0fvBf4q77uKNd0f3p4mVmFaG5cIzJLv07A6Fpt\n" \
"43C/dxC//AH2hdmoRBBYMql1GNXRor5H4idq9Joz+EkIYIvUX7Q6hL+hqkpMfT7P\n" \
"T19sdl6gSzeRntwi5m3OFBqOasv+zbMUZBfHWymeMr/y7vrTC0LUq7dBMtoM1O/4\n" \
"gdW7jVg/tRvoSSiicNoxBN33shbyTApOB6jtSj1etX+jkMOvJwIDAQABo2MwYTAO\n" \
"BgNVHQ8BAf8EBAMCAYYwDwYDVR0TAQH/BAUwAwEB/zAdBgNVHQ4EFgQUA95QNVbR\n" \
"TLtm8KPiGxvDl7I90VUwHwYDVR0jBBgwFoAUA95QNVbRTLtm8KPiGxvDl7I90VUw\n" \
"DQYJKoZIhvcNAQEFBQADggEBAMucN6pIExIK+t1EnE9SsPTfrgT1eXkIoyQY/Esr\n" \
"hMAtudXH/vTBH1jLuG2cenTnmCmrEbXjcKChzUyImZOMkXDiqw8cvpOp/2PV5Adg\n" \
"06O/nVsJ8dWO41P0jmP6P6fbtGbfYmbW0W5BjfIttep3Sp+dWOIrWcBAI+0tKIJF\n" \
"PnlUkiaY4IBIqDfv8NZ5YBberOgOzW6sRBc4L0na4UU+Krk2U886UAb3LujEV0ls\n" \
"YSEY1QSteDwsOoBrp+uvFRTp2InBuThs4pFsiv9kuXclVzDAGySj4dzp30d8tbQk\n" \
"CAUw7C29C79Fv1C5qfPrmAESrciIxpg0X40KPMbp1ZWVbd4=\n" \
"-----END CERTIFICATE-----\n";


WiFiClientSecure secureClient;
PubSubClient client(secureClient);

void reconnect() {
  while (!client.connected()) {
    Serial.print("Conectando ao MQTT...");
    String client_id = "esp32-nivel-";
    client_id += String(random(0xffff), HEX);
    if (client.connect(client_id.c_str(), mqtt_user, mqtt_pass)) {
      Serial.println("Conectado!");
      client.subscribe("barragem/nivel"); 
    } else {
      Serial.print("Falha, rc=");
      Serial.print(client.state());
      Serial.println(" Tentando novamente...");
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);


  Serial.print("Conectando ao Wi-Fi...");
  WiFi.begin(ssid, senha);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi conectado!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  secureClient.setCACert(ca_cert);


  client.setServer(mqtt_broker, mqtt_port);

  reconnect();


  client.publish(mqtt_topic, "ESP32 online - EMQX MQTT com TLS");
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  

  if (sensor.readyToSend()){
    long raw_value = sensor.read();

    float pressure_kPa = (raw_value - raw_zero) * (0.16 / (raw_full - raw_zero));
    float pressure_Pa = pressure_kPa * 1000.0;
    float altura_m = pressure_Pa / (densidade_agua * gravidade);
    float altura_mm = altura_m * 1000.0;

    char mensagem[20];
    dtostrf(altura_mm, 0, 2, mensagem);
    client.publish(mqtt_topic, mensagem);

    client.publish(mqtt_topic, mensagem);
    Serial.print("Publicado no MQTT (TLS): ");
    Serial.println(mensagem);
    Serial.println(raw_value);
    delay(2000);

  } else {
    Serial.println("Sensor nao pronto...");
    delay(1000);
  }
    
}
  


