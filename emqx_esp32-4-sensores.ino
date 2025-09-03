#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <Q2HX711.h>


#define CLOCK_PIN 33           // SCK compartilhado
#define DATA_PIN_1 34          // DOUT sensor 1
#define DATA_PIN_2 35          // DOUT sensor 2
#define DATA_PIN_3 36          // DOUT sensor 3
#define DATA_PIN_4 39          // DOUT sensor 4

Q2HX711 s1(DATA_PIN_1, CLOCK_PIN);
Q2HX711 s2(DATA_PIN_2, CLOCK_PIN);
Q2HX711 s3(DATA_PIN_3, CLOCK_PIN);
Q2HX711 s4(DATA_PIN_4, CLOCK_PIN);


const float densidade_agua = 1000.0;
const float gravidade = 9.81;

//Calibração (um par por sensor) 
long raw_zero[4] = {
  16736722, 16736722, 16736722, 16736722
};
long raw_full[4] = {
  8941139, 8941139, 8941139, 8941139
};
// Span de pressão correspondente a (raw_full - raw_zero) em kPa
const float span_kPa = 0.16f;


const char* ssid = "";
const char* senha = "";

const char* mqtt_broker = "r22d4321.ala.us-east-1.emqxsl.com";
const int   mqtt_port   = 8883;
const char* mqtt_user   = "esp32_barragem";
const char* mqtt_pass   = "31999658258";
const char* topic_base  = "barragem/nivel";   // irá publicar em 4 subtopicos


const char* ca_cert =
"-----BEGIN CERTIFICATE-----\n"
"MIIDrzCCApegAwIBAgIQCDvgVpBCRrGhdWrJWZHHSjANBgkqhkiG9w0BAQUFADBh\n"
"MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3\n"
"d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBD\n"
"QTAeFw0wNjExMTAwMDAwMDBaFw0zMTExMTAwMDAwMDBaMGExCzAJBgNVBAYTAlVT\n"
"MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j\n"
"b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IENBMIIBIjANBgkqhkiG\n"
"9w0BAQEFAAOCAQ8AMIIBCgKCAQEA4jvhEXLeqKTTo1eqUKKPC3eQyaKl7hLOllsB\n"
"CSDMAZOnTjC3U/dDxGkAV53ijSLdhwZAAIEJzs4bg7/fzTtxRuLWZscFs3YnFo97\n"
"nh6Vfe63SKMI2tavegw5BmV/Sl0fvBf4q77uKNd0f3p4mVmFaG5cIzJLv07A6Fpt\n"
"43C/dxC//AH2hdmoRBBYMql1GNXRor5H4idq9Joz+EkIYIvUX7Q6hL+hqkpMfT7P\n"
"T19sdl6gSzeRntwi5m3OFBqOasv+zbMUZBfHWymeMr/y7vrTC0LUq7dBMtoM1O/4\n"
"gdW7jVg/tRvoSSiicNoxBN33shbyTApOB6jtSj1etX+jkMOvJwIDAQABo2MwYTAO\n"
"BgNVHQ8BAf8EBAMCAYYwDwYDVR0TAQH/BAUwAwEB/zAdBgNVHQ4EFgQUA95QNVbR\n"
"TLtm8KPiGxvDl7I90VUwHwYDVR0jBBgwFoAUA95QNVbRTLtm8KPiGxvDl7I90VUw\n"
"DQYJKoZIhvcNAQEFBQADggEBAMucN6pIExIK+t1EnE9SsPTfrgT1eXkIoyQY/Esr\n"
"hMAtudXH/vTBH1jLuG2cenTnmCmrEbXjcKChzUyImZOMkXDiqw8cvpOp/2PV5Adg\n"
"06O/nVsJ8dWO41P0jmP6P6fbtGbfYmbW0W5BjfIttep3Sp+dWOIrWcBAI+0tKIJF\n"
"PnlUkiaY4IBIqDfv8NZ5YBberOgOzW6sRBc4L0na4UU+Krk2U886UAb3LujEV0ls\n"
"YSEY1QSteDwsOoBrp+uvFRTp2InBuThs4pFsiv9kuXclVzDAGySj4dzp30d8tbQk\n"
"CAUw7C29C79Fv1C5qfPrmAESrciIxpg0X40KPMbp1ZWVbd4=\n"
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
    
    } else {
      Serial.print("Falha, rc=");
      Serial.print(client.state());
      Serial.println(" Tentando novamente...");
      delay(2000);
    }
  }
}

float rawToAlturaMM(long raw, long rz, long rf) {
  // fórmula agora utilizando valor de span em kpa
  float pressure_kPa = (raw - rz) * (span_kPa / (rf - rz));
  float pressure_Pa  = pressure_kPa * 1000.0f;
  float altura_m     = pressure_Pa / (densidade_agua * gravidade);
  return altura_m * 1000.0f;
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

  client.publish(topic_base, "ESP32 online - EMQX MQTT com TLS");
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // lendo os 4 sensores juntos 
  bool r1 = s1.readyToSend();
  bool r2 = s2.readyToSend();
  bool r3 = s3.readyToSend();
  bool r4 = s4.readyToSend();

  if (r1 && r2 && r3 && r4) {
    long raw[4];
    raw[0] = s1.read();
    raw[1] = s2.read();
    raw[2] = s3.read();
    raw[3] = s4.read();

    for (int i = 0; i < 4; i++) {
      float altura_mm = rawToAlturaMM(raw[i], raw_zero[i], raw_full[i]);

      // monta os 4 subtopicos
      char topic[64];
      snprintf(topic, sizeof(topic), "%s/%d", topic_base, i+1);

      // publica valor como string 
      char mensagem[24];
      dtostrf(altura_mm, 0, 2, mensagem);
      client.publish(topic, mensagem);

      Serial.print("S"); Serial.print(i+1);
      Serial.print(" mm="); Serial.print(mensagem);
      Serial.print("  raw="); Serial.println(raw[i]);
    }

    delay(2000);
  } else {
    Serial.println("Algum sensor nao pronto...");
    delay(500);
  }
}
