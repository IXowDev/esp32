// auto_capture_esp32cam_hx711.ino
// Requirements: HX711 library (e.g. bogde/HX711), ESP32 board package
#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include "HX711.h"

// --- WIFI / Server ---
const char* WIFI_SSID = "YOUR_SSID";
const char* WIFI_PASS = "YOUR_PASS";
// URL endpoint that receives POST image (Content-Type: image/jpeg)
// example: "http://192.168.1.100:8000/upload"
const char* POST_URL = "http://YOUR_SERVER/upload";

// --- HX711 pins (adjust if needed) ---
const int HX711_DOUT = 33; // DT
const int HX711_SCK  = 32; // SCK

HX711 scale;

// --- Threshold and calibration ---
const float THRESHOLD_GRAM = 60.0;   // trigger threshold (grams)
const float HYSTERESIS = 5.0;        // hysteresis (grams) before can trigger again
float calibration_factor = 2280.0;   // example calibration factor -> adjust after calibration

// --- Camera config for AI-Thinker ---
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

bool wifiConnected = false;

void startCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_VGA; // 640x480
  config.jpeg_quality = 12;          // 0-63 lower -> better quality
  config.fb_count = 1;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x\n", err);
    while (true) { delay(1000); }
  }
}

void connectWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting WiFi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\\nWiFi connected!");
    Serial.print("IP: "); Serial.println(WiFi.localIP());
    wifiConnected = true;
  } else {
    Serial.println("\\nWiFi failed to connect.");
    wifiConnected = false;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("ESP32-CAM Auto Capture with HX711");

  // Initialize HX711
  scale.begin(HX711_DOUT, HX711_SCK);
  scale.set_scale(calibration_factor); // set per calibration
  scale.tare(); // zero

  // Camera
  startCamera();

  // WiFi
  connectWiFi();

  Serial.println("Setup done. Waiting for weight >= threshold...");
}

float readWeightGrams(int samples = 5) {
  float val = scale.get_units(samples);
  if (val < 0) val = 0;
  return val;
}

bool sendImageToServer(uint8_t * buf, size_t len) {
  if (!wifiConnected) {
    connectWiFi();
    if (!wifiConnected) return false;
  }

  HTTPClient http;
  http.begin(POST_URL);
  http.addHeader("Content-Type", "image/jpeg");
  int httpCode = http.POST(buf, len);
  if (httpCode > 0) {
    Serial.printf("HTTP POST code: %d\\n", httpCode);
    String resp = http.getString();
    Serial.println("Response: " + resp);
    http.end();
    return (httpCode >= 200 && httpCode < 300);
  } else {
    Serial.printf("HTTP POST failed, error: %s\\n", http.errorToString(httpCode).c_str());
    http.end();
    return false;
  }
}

void loop() {
  static bool triggered = false;
  float weight = readWeightGrams(5);
  Serial.printf("Weight: %.2f g\\n", weight);

  if (!triggered && weight >= THRESHOLD_GRAM) {
    Serial.println("Threshold reached -> capture photo");
    camera_fb_t * fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture failed");
    } else {
      bool ok = sendImageToServer(fb->buf, fb->len);
      if (ok) Serial.println("Image sent successfully");
      else Serial.println("Failed to send image");
      esp_camera_fb_return(fb);
    }
    triggered = true;
  }

  if (triggered && weight < (THRESHOLD_GRAM - HYSTERESIS)) {
    Serial.println("Weight dropped below hysteresis -> ready to trigger again");
    triggered = false;
  }

  delay(400);
}
