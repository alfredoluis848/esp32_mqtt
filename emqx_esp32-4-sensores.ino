#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <Q2HX711.h>

#define USE_NETWORK 1  


#define DATA_PIN_1 33
#define DATA_PIN_2 32   
#define DATA_PIN_3 35
#define DATA_PIN_4 34   

#define CLOCK_PIN_1 25
#define CLOCK_PIN_2 26
#define CLOCK_PIN_3 27
#define CLOCK_PIN_4 14

Q2HX711 s1(DATA_PIN_1, CLOCK_PIN_1);
Q2HX711 s2(DATA_PIN_2, CLOCK_PIN_2);
Q2HX711 s3(DATA_PIN_3, CLOCK_PIN_3);
Q2HX711 s4(DATA_PIN_4, CLOCK_PIN_4);

// CALIBRAÇÃO 
/*long  raw_zero[4] = {10855089, 10875056, 16736722, 16736722};
long  raw_full[4] = { 11461334,  11401597,  8941139,  8941139};
float H_FULL_MM[4]= { 200.0f,    190.0f,    200.0f,    200.0f};*/

float coef_a[4] = {1, 3.311e-5, 3.471e-5, 3.302e-5};
float coef_b[4] = { 0, -357.6, - 315.4,  -272.4};              // intercepto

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
/*float rawToMM(long raw, long rz, long rf, float hfull_mm) {
  float den = float(rf - rz);
  if (den == 0.0f) return NAN;
  float mm = (float)(raw - rz) * (hfull_mm / den);
  if (mm < 0) mm = 0;
  return mm;
}*/


// Conversão usando os coeficientes da regressão
float rawToMM(long raw, float a, float b) {
  float mm = a * raw + b;
  if (mm < 0) mm = 0;
  return mm;
}


#if USE_NETWORK
const char* ssid       = "LABCAM";
const char* senha      = "labcam2020";

const char* mqtt_broker = "v6bf51fb.ala.us-east-1.emqxsl.com";
const int   mqtt_port   = 8883;
const char* mqtt_user   = "esp32_barragem";
const char* mqtt_pass   = "31999658258";
const char* topic_base  = "barragem/nivel";

// DigiCert Global Root CA
static const char* ca_cert =
"-----BEGIN CERTIFICATE-----\n"
"MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh\n"
"MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3\n"
"d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH\n"
"MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT\n"
"MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j\n"
"b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG\n"
"9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI\n"
"2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx\n"
"1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ\n"
"q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz\n"
"tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ\n"
"vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP\n"
"BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV\n"
"5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY\n"
"1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4\n"
"NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG\n"
"Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91\n"
"8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe\n"
"pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl\n"
"MrY=\n"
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

    float mm = rawToMM(raw, coef_a[i], coef_b[i]);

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
