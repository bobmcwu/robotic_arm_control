/*********
  This program is inspired by：
  Rui Santos
  Complete project details at http://randomnerdtutorials.com  
*********/

// 匯入 Arduino WiFi.h  library 程式庫，用 Arduino 語言，開設一個網路伺服器 web server
#include <Arduino.h>
#include <WiFi.h>
#include <ESP32Servo.h>

const char* ssid = "SSID";       // 雙引號內，修改為你要 ESP32 連上的 WiFi 網路名稱 SSID
const char* password = "password";   // 雙引號內，鍵入此網路的密碼

Servo myservo;  // create servo object to control a servo
WiFiServer server(80);  //設定網路伺服器 port number 為 80

// Variable to store the HTTP request
String header;

enum ServoCmdType {
  CMD_SET_ANGLE,
  CMD_RUN_SEQUENCE,
  CMD_STOP_SEQUENCE
};

struct ServoCommand{
  ServoCmdType type;
  int angle;
};

QueueHandle_t servoQueue;
SemaphoreHandle_t angleMutex;

// Assign output variables to GPIO pins

unsigned long currentTime = millis();
unsigned long previousTime = 0; 
const unsigned long timeoutTime = 2000;

int currentAngle = 90;
int angleIdx = 0;
int angle[3] = {90, 90, 90};

// --------------------------------------------------
// 任務 1：伺服馬達控制任務
// --------------------------------------------------
void TaskServo(void *pvParameters) {
  ServoCommand cmd;
  int localAngles[3];

  bool isPlaying = false;
  int sequenceIdx = 0;

  while (true) {

    // 播放中：每 500ms 等待下一個角度
    // 未播放：持續等待新的指令
    TickType_t waitTime = isPlaying ? pdMS_TO_TICKS(500) : portMAX_DELAY;

    if (xQueueReceive(servoQueue, &cmd, waitTime) == pdPASS) {

      if (cmd.type == CMD_SET_ANGLE) {
        // 手動控制時停止自動播放
        isPlaying = false;

        myservo.write(cmd.angle);
        Serial.printf("[ServoTask] Move to %d\n", cmd.angle);
      }

      else if (cmd.type == CMD_RUN_SEQUENCE) {

        if (xSemaphoreTake(angleMutex, portMAX_DELAY) == pdTRUE) {

          // 複製記錄的角度
          for (int k = 0; k < 3; k++) {
            localAngles[k] = angle[k];
          }

          // 重設記錄數量，讓使用者可以重新記錄
          angleIdx = 0;

          xSemaphoreGive(angleMutex);
        }

        sequenceIdx = 0;
        isPlaying = true;

        myservo.write(localAngles[sequenceIdx]);
        Serial.println("[ServoTask] Sequence started.");
      }

      else if (cmd.type == CMD_STOP_SEQUENCE) {
        isPlaying = false;
        Serial.println("[ServoTask] Sequence stopped.");
      }
    }

    else if (isPlaying) {

      // 等待 500ms 後切換到下一個角度
      sequenceIdx = (sequenceIdx + 1) % 3;

      myservo.write(localAngles[sequenceIdx]);

      Serial.printf("[ServoTask] Sequence angle: %d\n", localAngles[sequenceIdx]);
    }
  }
}

// --------------------------------------------------
// 任務 2：Web Server 處理任務
// --------------------------------------------------
void TaskWebServer(void *pvParameters) {
  String header = "";

  while (true) {
    WiFiClient client = server.available();

    if (client) {
      unsigned long currentTime = millis();
      unsigned long previousTime = currentTime;
      Serial.println("[WebTask] New Client.");
      String currentLine = "";

      while (client.connected() && currentTime - previousTime <= timeoutTime) {
        currentTime = millis();
        if (client.available()) {
          char c = client.read();
          header += c;

          if (c == '\n') {
            if (currentLine.length() == 0) {
              // HTTP Response Header
              client.println("HTTP/1.1 200 OK");
              client.println("Content-type:text/html");
              client.println("Connection: close");
              client.println();

              // 解析 HTTP 指令並發送至 Queue / 更新共用變數
              if (header.indexOf("GET /join") >= 0) {
                Serial.println("[WebTask] join");
                if (xSemaphoreTake(angleMutex, portMAX_DELAY) == pdTRUE) {
                  if (angleIdx < 3) {
                    angle[angleIdx] = currentAngle;
                    angleIdx++;
                  }
                  xSemaphoreGive(angleMutex);
                }
              } 
              else if (header.indexOf("GET /45") >= 0) {
                if (xSemaphoreTake(angleMutex, portMAX_DELAY) == pdTRUE) {
                  currentAngle = 45;
                  xSemaphoreGive(angleMutex);
                }
                ServoCommand cmd = {CMD_SET_ANGLE, 45};
                xQueueSend(servoQueue, &cmd, portMAX_DELAY);
              } 
              else if (header.indexOf("GET /90") >= 0) {
                if (xSemaphoreTake(angleMutex, portMAX_DELAY) == pdTRUE) {
                  currentAngle = 90;
                  xSemaphoreGive(angleMutex);
                }
                ServoCommand cmd = {CMD_SET_ANGLE, 90};
                xQueueSend(servoQueue, &cmd, portMAX_DELAY);
              } 
              else if (header.indexOf("GET /135") >= 0) {
                if (xSemaphoreTake(angleMutex, portMAX_DELAY) == pdTRUE) {
                  currentAngle = 135;
                  xSemaphoreGive(angleMutex);
                }
                ServoCommand cmd = {CMD_SET_ANGLE, 135};
                xQueueSend(servoQueue, &cmd, portMAX_DELAY);
              } 
              else if (header.indexOf("GET /start") >= 0) {
                ServoCommand cmd = {CMD_RUN_SEQUENCE, 0};
                xQueueSend(servoQueue, &cmd, portMAX_DELAY);
              }
              else if (header.indexOf("GET /stop ") >= 0) {
                ServoCommand cmd = {CMD_STOP_SEQUENCE, 0};
                xQueueSend(servoQueue, &cmd, portMAX_DELAY);
              }

              // 讀取目前的 angleIdx 以決定要顯示 join 還是 start 按鈕
              int localIdx = 0;
              if (xSemaphoreTake(angleMutex, portMAX_DELAY) == pdTRUE) {
                localIdx = angleIdx;
                xSemaphoreGive(angleMutex);
              }

              // 輸出 HTML 頁面
              client.println("<!DOCTYPE html><html>");
              client.println("<head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
              client.println("<link rel=\"icon\" href=\"data:,\">");
              client.println("<style>html { font-family: Helvetica; display: inline-block; margin: 0px auto; text-align: center;}");
              client.println(".button { background-color: #4CAF50; border: none; color: white; padding: 16px 40px;");
              client.println("text-decoration: none; font-size: 30px; margin: 2px; cursor: pointer;}");
              client.println(".button2 {background-color: #555555;}</style></head>");

              client.println("<body><h1>ESP32 Web Server (FreeRTOS)</h1>");
              if (localIdx < 3) {
                client.println("<p><a href=\"/join\"><button class=\"button\">join</button></a></p>");
              }
              client.println("<p><a href=\"/45\"><button class=\"button\">45</button></a></p>");
              client.println("<p><a href=\"/90\"><button class=\"button\">90</button></a></p>");
              client.println("<p><a href=\"/135\"><button class=\"button\">135</button></a></p>");
              if (localIdx == 3) {
                client.println("<p><a href=\"/start\"><button class=\"button\">start</button></a></p>");
              }
              client.println("<p><a href=\"/stop\"><button class=\"button button2\">STOP</button></a></p>");
              client.println("</body></html>");
              client.println();
              break;
            } else {
              currentLine = "";
            }
          } else if (c != '\r') {
            currentLine += c;
          }
        }
        // 避免在等待資料時長時間佔用 CPU
        vTaskDelay(pdMS_TO_TICKS(1));
      }
      header = "";
      client.stop();
      Serial.println("[WebTask] Client disconnected.\n");
    }

    // 讓出 CPU，防止 Watchdog 觸發重置
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void setup() {
  Serial.begin(115200);
  myservo.attach(13);

  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected.");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  server.begin();

  // 建立 Queue 與 Mutex
  servoQueue = xQueueCreate(10, sizeof(ServoCommand));
  angleMutex = xSemaphoreCreateMutex();
  if (servoQueue == NULL || angleMutex == NULL) {
    Serial.println("Failed to create Queue or Mutex!");
    while (true) {
        delay(1000);
    }
  }

  // 建立 FreeRTOS 任務
  // ESP32 雙核心建議：將 WiFi/WebServer 放在 Core 0 或交給排程器，Servo 放在 Core 1
  xTaskCreatePinnedToCore(
    TaskServo,      // 任務函式
    "ServoTask",    // 任務名稱
    2048,           // Stack 大小
    NULL,           // 傳入參數
    2,              // 優先權 (高於 WebTask，確保動作即時)
    NULL,           // Task Handle
    1               // 執行核心 Core 1
  );

  xTaskCreatePinnedToCore(
    TaskWebServer,  // 任務函式
    "WebTask",      // 任務名稱
    8192,           // WebServer 需要較大的 Stack 處理 String 與 WiFiClient
    NULL,           // 傳入參數
    1,              // 優先權
    NULL,           // Task Handle
    1               // 執行核心 Core 1
  );
}

void loop(){
 vTaskDelay(pdMS_TO_TICKS(1000));
}