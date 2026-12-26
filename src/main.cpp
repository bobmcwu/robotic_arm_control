/*********
  這個程式，原始創作，來自：
  Rui Santos
  Complete project details at http://randomnerdtutorials.com  
*********/

// 匯入 Arduino WiFi.h  library 程式庫，用 Arduino 語言，開設一個網路伺服器 web server
#include <Arduino.h>
#include <WiFi.h>
//#include <Servo.h>
#include <ESP32Servo.h>

const char* ssid = "SSID";       // 雙引號內，修改為你要 ESP32 連上的 WiFi 網路名稱 SSID
const char* password = "password";   // 雙引號內，鍵入此網路的密碼

Servo myservo;  // create servo object to control a servo
WiFiServer server(80);  //設定網路伺服器 port number 為 80

// Variable to store the HTTP request
String header;


// Assign output variables to GPIO pins

// Current time
unsigned long currentTime = millis();
// Previous time
unsigned long previousTime = 0; 
// Define timeout time in milliseconds (example: 2000ms = 2s)
const long timeoutTime = 2000;
int a,i=0,angle[3];
void setup() {
  Serial.begin(115200);        //設定序列埠螢幕顯示的 baud rate 為 115200
  myservo.attach(13);  // attaches the servo on pin 13 to the servo object

  Serial.print("Connecting to ");  // 連上你所指定的Wi-Fi，並在序列埠螢幕中，印出 ESP32 web server 的 IP address
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  // Print local IP address and start web server
  Serial.println("");
  Serial.println("WiFi connected.");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
  server.begin();
}

void loop(){
  WiFiClient client = server.available();   // 看有沒有外部裝置 client (如手機)，藉著瀏覽器 browser 連上 ESP32 web server

  if (client) {                             // If a new client connects,
    currentTime = millis();
    previousTime = currentTime;
    Serial.println("New Client.");          // print a message out in the serial port
    String currentLine = "";                // make a String to hold incoming data from the client
    while (client.connected() && currentTime - previousTime <= timeoutTime) {  // loop while the client's connected
      currentTime = millis();
      if (client.available()) {             // if there's bytes to read from the client,
        char c = client.read();             // read a byte, then
        Serial.write(c);                    // print it out the serial monitor
        header += c;
        if (c == '\n') {                    // if the byte is a newline character
          // if the current line is blank, you got two newline characters in a row.
          // that's the end of the client HTTP request, so send a response:
          if (currentLine.length() == 0) {
            // HTTP headers always start with a response code (e.g. HTTP/1.1 200 OK)
            // and a content-type so the client knows what's coming, then a blank line:
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println("Connection: close");
            client.println();
            
            // 接收 client  的指令，點亮或關閉 連上 GPIO 的 LED。瀏覽器上，不同的按鈕，會發出不同的指令 (URLs requests)
            if(header.indexOf("GET /join") >= 0) {
              Serial.println("join");
              angle[i]=a;
              i++;
            }else if (header.indexOf("GET /45") >= 0) {
              Serial.println("45");
              myservo.write(45);
              a=45;
            }else if (header.indexOf("GET /90") >= 0) {
              Serial.println("90");
              myservo.write(90);
              a=90;
            }else if (header.indexOf("GET /135") >= 0) {
              Serial.println("135");
              myservo.write(135);
              a=135;
            }else if (header.indexOf("GET /start") >= 0) {
              Serial.println("start");
              myservo.write(angle[0]);
              delay(500);
              myservo.write(angle[1]);
              delay(500);
              myservo.write(angle[2]);
            }
            
            // 設計 client 上的瀏覽器網頁格式，包括顏色、字型大小、有無邊框、字元等，這一部分是用 HTML 的語言寫成的
            client.println("<!DOCTYPE html><html>");
            client.println("<head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
            client.println("<link rel=\"icon\" href=\"data:,\">");
            // CSS to style the on/off buttons 
            // Feel free to change the background-color and font-size attributes to fit your preferences
            client.println("<style>html { font-family: Helvetica; display: inline-block; margin: 0px auto; text-align: center;}");
            client.println(".button { background-color: #4CAF50; border: none; color: white; padding: 16px 40px;");
            client.println("text-decoration: none; font-size: 30px; margin: 2px; cursor: pointer;}");
            client.println(".button2 {background-color: #555555;}</style></head>");
            
            // Web Page Heading
            client.println("<body><h1>ESP32 Web Server</h1>");
            if(i<3)
            client.println("<p><a href=\"/join\"><button class=\"button\">join</button></a></p>");
            client.println("<p><a href=\"/45\"><button class=\"button\">45</button></a></p>");
            client.println("<p><a href=\"/90\"><button class=\"button\">90</button></a></p>");
            client.println("<p><a href=\"/135\"><button class=\"button\">135</button></a></p>");
            if(i==3)
            client.println("<p><a href=\"/start\"><button class=\"button\">start</button></a></p>");
               
            client.println("</body></html>");
            
            // The HTTP response ends with another blank line
            client.println();
            // Break out of the while loop
            break;
          } else { // if you got a newline, then clear currentLine
            currentLine = "";
          }
        } else if (c != '\r') {  // if you got anything else but a carriage return character,
          currentLine += c;      // add it to the end of the currentLine
        }
      }
    }
    // Clear the header variable
    header = "";
    // Close the connection
    client.stop();
    Serial.println("Client disconnected.");
    Serial.println("");
  }
}