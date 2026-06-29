#include <WiFi.h> 
#include <Wire.h> 
#include <Adafruit_GFX.h> 
#include <Adafruit_SSD1306.h> 
#include "time.h" 
#include <WiFiManager.h> 
#include <FastLED.h>          

// --- CẤU HÌNH LED RGB BAN ĐẦU ---
#define LED_PIN     2         
#define MAX_LEDS    100       
#define LED_TYPE    WS2812B   
#define COLOR_ORDER GRB       
#define BRIGHTNESS  60        

CRGB leds[MAX_LEDS];          
uint8_t gHue = 0;             

// --- CÁC BIẾN CẤU HÌNH LƯU TỪ WIFI ---
char led_num[4]  = "1";   
char led_mode[2] = "1";   
char led_r[4]    = "255";
char led_g[4]    = "0";
char led_b[4]    = "0";

const char* ntpServer = "pool.ntp.org"; 
const long  gmtOffset_sec = 7 * 3600; 
const int   daylightOffset_sec = 0; 

#define SCREEN_WIDTH 128 
#define SCREEN_HEIGHT 64 
#define OLED_RESET    -1 
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET); 

#define I2C_SDA 3   
#define I2C_SCL 4   

const char* daysOfWeek[] = {"Chu Nhat", "Thu Hai", "Thu Ba", "Thu Tu", "Thu Nam", "Thu Sau", "Thu Bay"}; 

String scrollingText = "diy by Giangdz"; 
int textX = 128; 

void saveConfigCallback () {
  Serial.println("Da luu cau hinh moi tu WiFi!");
}

void setup() {
  setCpuFrequencyMhz(80); 
  
  Serial.begin(115200); 
  Wire.begin(I2C_SDA, I2C_SCL); 

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    for(;;); 
  }
  
  display.clearDisplay(); 
  display.setTextSize(1); 
  display.setTextColor(SSD1306_WHITE); 

  WiFiManager wm; 
  wm.setSaveConfigCallback(saveConfigCallback);

  WiFiManagerParameter custom_led_num("num", "So luong LED (1-100)", led_num, 4);
  WiFiManagerParameter custom_led_mode("mode", "Che do LED (0: Co dinh, 1: Rainbow)", led_mode, 2);
  WiFiManagerParameter custom_led_r("R", "Mau Red (0-255)", led_r, 4);
  WiFiManagerParameter custom_led_g("G", "Mau Green (0-255)", led_g, 4);
  WiFiManagerParameter custom_led_b("B", "Mau Blue (0-255)", led_b, 4);

  wm.addParameter(&custom_led_num);
  wm.addParameter(&custom_led_mode);
  wm.addParameter(&custom_led_r);
  wm.addParameter(&custom_led_g);
  wm.addParameter(&custom_led_b);

  // ÉP BUỘC CỔNG CẤU HÌNH PHẢI CHỜ ĐỦ 60 GIÂY
  wm.setConfigPortalTimeout(60); 

  display.setCursor(0, 5);
  display.println("Dang mo cong cai dat");
  display.println("Hay ket noi WiFi:");
  display.println("'Dong Ho Wifi'");
  display.println("Thoi gian cho: 60s");
  display.display(); 

  // Thay vì tự động kết nối, ta ép buộc mở cổng cấu hình On-Demand ngay từ đầu
  wm.startConfigPortal("Dong Ho Wifi");

  // Sau khi hết 60s hoặc bấm Save, đọc dữ liệu ra
  strcpy(led_num, custom_led_num.getValue());
  strcpy(led_mode, custom_led_mode.getValue());
  strcpy(led_r, custom_led_r.getValue());
  strcpy(led_g, custom_led_g.getValue());
  strcpy(led_b, custom_led_b.getValue());

  int current_total_leds = atoi(led_num);
  if (current_total_leds > MAX_LEDS) current_total_leds = MAX_LEDS; 
  if (current_total_leds < 1) current_total_leds = 1;

  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, current_total_leds).setCorrection(TypicalLEDStrip);
  FastLED.setBrightness(BRIGHTNESS);

  display.clearDisplay(); 
  display.setCursor(0, 25); 
  display.println("Dang ket noi WiFi nha..."); 
  display.display(); 

  // Giờ mới tiến hành kết nối vào WiFi nhà để lấy giờ
  WiFi.begin(); 
  int c_timeout = 0;
  while (WiFi.status() != WL_CONNECTED && c_timeout < 20) { 
    delay(500);
    c_timeout++;
  }

  if(WiFi.status() == WL_CONNECTED) {
    display.clearDisplay(); 
    display.setCursor(20, 25); 
    display.println("WiFi Connected!"); 
    display.display(); 
    delay(1000); 
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer); 
  }
}

void loop() {
  struct tm timeinfo; 
  
  if(!getLocalTime(&timeinfo)){ 
    display.clearDisplay(); 
    display.setCursor(10, 25); 
    display.println("Dang tai gio..."); 
    display.display(); 
    
    leds[0] = CRGB::Red; FastLED.show(); delay(200);
    leds[0] = CRGB::Black; FastLED.show(); delay(200);
    return; 
  }

  // --- XỬ LÝ HIỂN THỊ MÀN HÌNH OLED ---
  display.clearDisplay(); 

  display.setTextSize(1); 
  String thuTiengViet = daysOfWeek[timeinfo.tm_wday]; 
  char dateBuffer[20]; 
  strftime(dateBuffer, sizeof(dateBuffer), "%d/%m/%Y", &timeinfo); 
  String fullDate = thuTiengViet + ", " + String(dateBuffer); 
  int startX = (128 - (fullDate.length() * 6)) / 2; 
  if (startX < 0) startX = 0; 
  display.setCursor(startX, 4); 
  display.println(fullDate); 

  display.drawFastHLine(0, 16, 128, SSD1306_WHITE); 

  display.setTextSize(2); 
  char timeBuffer[10]; 
  strftime(timeBuffer, sizeof(timeBuffer), "%H:%M:%S", &timeinfo); 
  display.setCursor(16, 25); 
  display.println(timeBuffer); 

  display.drawFastHLine(0, 48, 128, SSD1306_WHITE); 

  display.setTextSize(1); 
  display.setCursor(textX, 54); 
  display.print(scrollingText); 

  textX -= 1; 
  int textWidth = scrollingText.length() * 6; 
  if (textX < -textWidth) { 
    textX = 128; 
  }

  // --- ĐIỀU KHIỂN ĐỔI MÀU LED ---
  int active_leds = atoi(led_num);
  if (active_leds > MAX_LEDS) active_leds = MAX_LEDS;
  if (active_leds < 1) active_leds = 1;

  if (atoi(led_mode) == 1) {
    fill_rainbow(leds, active_leds, gHue, 18); 
    gHue += 1; 
  } else {
    CRGB customColor = CRGB(atoi(led_r), atoi(led_g), atoi(led_b));
    for (int i = 0; i < active_leds; i++) {
      leds[i] = customColor;
    }
  }
  FastLED.show(); 

  display.display(); 
  delay(30); 
}
