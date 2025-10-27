#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <Q2HX711.h>


// #define USE_NETWORK 1  


#define DATA_PIN_1 14
#define DATA_PIN_2 35   
#define DATA_PIN_3 32   
#define DATA_PIN_4 34   

#define CLOCK_PIN_1 27
#define CLOCK_PIN_2 25
#define CLOCK_PIN_3 26
#define CLOCK_PIN_4 14

Q2HX711 s1(DATA_PIN_1, CLOCK_PIN_1);
Q2HX711 s2(DATA_PIN_2, CLOCK_PIN_2);
Q2HX711 s3(DATA_PIN_3, CLOCK_PIN_3);
Q2HX711 s4(DATA_PIN_4, CLOCK_PIN_4);

// CALIBRAÇÃO 
long  raw_zero[4] = {10855089, 16712275, 16736722, 16736722};
long  raw_full[4] = { 11461334,  8908434,  8941139,  8941139};
float H_FULL_MM[4]= { 200.0f,    200.0f,    200.0f,    200.0f};

//  LEITURA média/timeout simples 
long readRawAvg(Q2HX711 &dev, int N = 6, int timeout_ms = 1000) {
  long soma = 0; int n = 0;
  unsigned long t0 = millis();
  while (n < N) {
    if (millis() - t0 > (unsigned long)timeout_ms) break;
    if (dev.readyToSend()) { soma += dev.read(); n++; }
    delay(1);
  }
  if (n == 0) return LONG_MIN;
  return soma / n;
}

// CONVERSÃO 2-PONTOS -> mm 
float rawToMM(long raw, long rz, long rf, float hfull_mm) {
  float den = float(rf - rz);
  if (den == 0.0f) return NAN;
  float mm = (float)(raw - rz) * (hfull_mm / den);
  if (mm < 0) mm = 0;
  return mm;
}


#if USE_NETWORK
const char* ssid       = "LABCAM";
const char* senha      = "labcam2020";

const char* mqtt_broker = "r22d4321.ala.us-east-1.emqxsl.com";
const int   mqtt_port   = 8883;
const char* mqtt_user   = "esp32_barragem";
const char* mqtt_pass   = "31999658258";
const char* topic_base  = "barragem/nivel";

// DigiCert Global Root CA
static const char* ca_cert =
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

void mqttReconnect() {
  while (!client.connected()) {
    Serial.print("MQTT...");
    String cid = String("esp32-") + String((uint32_t)esp_random(), HEX);
    if (client.connect(cid.c_str(), mqtt_user, mqtt_pass)) {
      Serial.println("ok");
      client.publish(topic_base, "online");
    } else {
      Serial.printf("fail rc=%d\n", client.state());
      delay(1500);
    }
  }
}
#endif

void setup() {
  Serial.begin(115200);
  Serial.println("\n== ESP32 + 4x HX711 (simples) ==");

#if USE_NETWORK
  Serial.printf("WiFi SSID:%s...\n", ssid);
  WiFi.begin(ssid, senha);
  int t = 0;
  while (WiFi.status() != WL_CONNECTED && t < 40) { delay(500); Serial.print("."); t++; }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("IP: "); Serial.println(WiFi.localIP());
    secureClient.setCACert(ca_cert);
    client.setServer(mqtt_broker, mqtt_port);
    mqttReconnect();
  } else {
    Serial.println("WiFi falhou; seguindo só no Serial.");
  }
#endif
}

void loop() {
  Q2HX711* devs[4] = { &s1, &s2, &s3, &s4 };

#if USE_NETWORK
  if (WiFi.status() == WL_CONNECTED) {
    if (!client.connected()) mqttReconnect();
    client.loop();
  }
#endif

  for (int i = 0; i < 4; i++) {
    long raw = readRawAvg(*devs[i], 6, 1000);
    if (raw == LONG_MIN) {
      Serial.printf("S%d timeout\n", i+1);
      continue;
    }

    float mm = rawToMM(raw, raw_zero[i], raw_full[i], H_FULL_MM[i]);

    //Serial: raw e mm 
    Serial.printf("S%d raw=%ld  mm=%s\n", i+1, raw,
                  isnan(mm) ? "NaN" : String(mm, 2).c_str());

#if USE_NETWORK
    if (WiFi.status() == WL_CONNECTED && client.connected()) {
      // publica mm
      char topic_mm[64], payload[24];
      snprintf(topic_mm, sizeof(topic_mm), "%s/%d", topic_base, i+1);
      if (isnan(mm)) snprintf(payload, sizeof(payload), "NaN");
      else           dtostrf(mm, 0, 2, payload);
      client.publish(topic_mm, payload);

      
    }
#endif

    delay(250); 
  }

  delay(1000);
}
