/*
  ESP32-CAM with servo control
  Servo on GPIO 13, HTTP endpoints for capture
*/

#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// Wi-Fi credentials - update these before uploading
const char *WIFI_SSID = "YOUR_WIFI_SSID";
const char *WIFI_PASS = "YOUR_WIFI_PASSWORD";

// Servo setup
static const int SERVO_PIN = 13;
static const int SERVO_MIN_US = 500;
static const int SERVO_MAX_US = 2500;
static const int SERVO_START_ANGLE = 0;

// Camera pin config for AI Thinker board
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

WebServer server(80);
Servo g_servo;

static uint32_t g_boot_ms = 0;

static void send_json(int code, const String &json) {
  server.send(code, "application/json", json);
}

static int clamp_angle(int angle) {
  if (angle < 0) return 0;
  if (angle > 180) return 180;
  return angle;
}

static void handle_health() {
  IPAddress ip = WiFi.localIP();
  uint32_t up_ms = millis() - g_boot_ms;
  String json = "{";
  json += "\"ok\":true,";
  json += "\"ip\":\"" + ip.toString() + "\",";
  json += "\"uptime_ms\":" + String(up_ms) + ",";
  json += "\"free_heap\":" + String(ESP.getFreeHeap());
  json += "}";
  send_json(200, json);
}

static void handle_servo() {
  if (!server.hasArg("angle")) {
    send_json(400, "{\"ok\":false,\"error\":\"missing angle\"}");
    return;
  }
  int angle = server.arg("angle").toInt();
  angle = clamp_angle(angle);
  g_servo.write(angle);
  String json = "{\"ok\":true,\"angle\":" + String(angle) + "}";
  send_json(200, json);
}

static void handle_jpg() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    server.send(500, "text/plain", "Camera capture failed");
    return;
  }
  server.setContentLength(fb->len);
  server.send(200, "image/jpeg", "");
  WiFiClient client = server.client();
  client.write(fb->buf, fb->len);
  esp_camera_fb_return(fb);
}

static void handle_stream() {
  WiFiClient client = server.client();
  String boundary = "frame";
  server.sendHeader("Content-Type", "multipart/x-mixed-replace; boundary=" + boundary);
  server.send(200);

  while (client.connected()) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
      break;
    }
    client.print("--" + boundary + "\r\n");
    client.print("Content-Type: image/jpeg\r\n");
    client.print("Content-Length: " + String(fb->len) + "\r\n\r\n");
    client.write(fb->buf, fb->len);
    client.print("\r\n");
    esp_camera_fb_return(fb);
    delay(50);
  }
}

static bool init_camera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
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
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  // Keeping it simple - VGA works on boards without PSRAM
  config.frame_size = FRAMESIZE_VGA;
  config.jpeg_quality = 12;
  config.fb_count = psramFound() ? 2 : 1;
  config.fb_location = psramFound() ? CAMERA_FB_IN_PSRAM : CAMERA_FB_IN_DRAM;
  config.grab_mode = CAMERA_GRAB_LATEST;

  esp_err_t err = esp_camera_init(&config);
  return (err == ESP_OK);
}

void setup() {
  g_boot_ms = millis();
  Serial.begin(115200);
  delay(200);

  g_servo.setPeriodHertz(50);
  g_servo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  g_servo.write(SERVO_START_ANGLE);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
  }
  Serial.print("WiFi connected, IP: ");
  Serial.println(WiFi.localIP());

  if (!init_camera()) {
    while (true) { delay(1000); }
  }

  server.on("/health", HTTP_GET, handle_health);
  server.on("/servo", HTTP_GET, handle_servo);
  server.on("/jpg", HTTP_GET, handle_jpg);
  server.on("/stream", HTTP_GET, handle_stream);
  server.begin();
}

void loop() {
  server.handleClient();
}
