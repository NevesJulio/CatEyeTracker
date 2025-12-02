#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>

// Modelo da câmera
#define CAMERA_MODEL_AI_THINKER
#include "camera_pins.h"

// Rede própria
const char* ssid = "ESP32-CAM";
const char* password = "12345678";

// Servidor web
WebServer server(80);

// ---------------- Configuração da câmera ----------------
void setupCamera() {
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
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  // Resolução baixa para celular
  if (psramFound()) {
    config.frame_size = FRAMESIZE_QVGA; // 320x240
    config.jpeg_quality = 12;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Erro ao iniciar câmera: 0x%x\n", err);
    while(true); // trava aqui se falhar
  }

  // Configura o LED do flash como saída (GPIO 4)
  pinMode(4, OUTPUT);
}

// ---------------- Stream MJPEG ----------------
void handle_jpg_stream() {
  WiFiClient client = server.client();
  String head = "HTTP/1.1 200 OK\r\nContent-Type: multipart/x-mixed-replace; boundary=frame\r\n\r\n";
  client.print(head);

  while (client.connected()) {
    camera_fb_t * fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Falha ao capturar frame");
      continue;
    }

    client.printf("--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", fb->len);
    client.write(fb->buf, fb->len);
    client.print("\r\n");

    esp_camera_fb_return(fb);
    delay(50);
  }
}

// ---------------- Página inicial ----------------
void handle_root() {
  server.send(200, "text/html",
    "<html><body><h2>ESP32-CAM</h2><img src='/stream'></body></html>");
}

// ---------------- Setup ----------------
void setup() {
  Serial.begin(115200);
  Serial.println("Iniciando ESP32-CAM...");

  setupCamera();

  // Cria a rede própria
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("Rede criada: ");
  Serial.println(ssid);
  Serial.print("Senha: ");
  Serial.println(password);
  Serial.print("Acesse pelo navegador: http://");
  Serial.println(IP);

  // Configura rotas
  server.on("/", handle_root);
  server.on("/stream", handle_jpg_stream);
  server.begin();
  Serial.println("Servidor iniciado");
}

// ---------------- Loop ----------------
void loop() {
  // Pisca o LED do flash a cada 1 segundo
  digitalWrite(4, HIGH);
  delay(500);
  digitalWrite(4, LOW);
  delay(500);

  server.handleClient();
}
