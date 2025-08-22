#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// Khai báo cảm biến DHT
#define DHTPIN 4          // Pin cảm biến DHT
#define DHTTYPE DHT22      // Loại cảm biến DHT22
DHT dht(DHTPIN, DHTTYPE);

// Khai báo cảm biến độ ẩm đất và mưa
#define SOIL_MOISTURE_PIN 34  // Chân cảm biến độ ẩm đất
#define RAIN_SENSOR_PIN 27    // Chân cảm biến mưa
#define RELAY_PIN 18          // Chân relay điều khiển bơm

// Khai báo LCD (địa chỉ thường là 0x27 hoặc 0x3F)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Biến trạng thái
bool autoMode = true;         // Chế độ tự động
bool pumpState = false;       // Trạng thái bơm
int upperThreshold = 60;      // Ngưỡng trên
int lowerThreshold = 30;      // Ngưỡng dưới

// Dữ liệu cảm biến
float temperature = 0;
float humidity = 0;
int soilMoisturePercent = 0;
bool isRaining = false;

// Task Handles


// task đọc cảm biến
void taskReadSensors(void *pvParameters) {
  while (1) {
    temperature = dht.readTemperature();
    humidity = dht.readHumidity();
    int soilMoisture = analogRead(SOIL_MOISTURE_PIN);
    soilMoisturePercent = map(soilMoisture, 4095, 0, 0, 100);
    soilMoisturePercent = constrain(soilMoisturePercent, 0, 100);
    isRaining = digitalRead(RAIN_SENSOR_PIN) == LOW; // LOW = Đang mưa

    Serial.print("Temp: ");
    Serial.print(temperature);
    Serial.print(" °C, Hum: ");
    Serial.print(humidity);
    Serial.print(" %, Soil: ");
    Serial.print(soilMoisturePercent);
    Serial.print(" %, Rain: ");
    Serial.println(isRaining ? "Yes" : "No");

    vTaskDelay(2000 / portTICK_PERIOD_MS); // Delay 2 giây
  }
}

// task cập nhật LCD
void taskUpdateLCD(void *pvParameters) {
  while (1) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Temp:");
    lcd.print(temperature);
    lcd.print("C");
    lcd.setCursor(0, 1);
    lcd.print("Soil:");
    lcd.print(soilMoisturePercent);
    lcd.print("% ");
    lcd.print(isRaining ? "Rain" : "NoRain");

    vTaskDelay(1000 / portTICK_PERIOD_MS); // Delay 1 giây
  }
}

// task điều khiển bơm
void taskControlPump(void *pvParameters) {
  while (1) {
    if (autoMode) { // Chế độ tự động
      if (!isRaining && soilMoisturePercent < lowerThreshold) {
        pumpState = true;
      } else if (soilMoisturePercent > upperThreshold || isRaining) {
        pumpState = false;
      }
    }

    digitalWrite(RELAY_PIN, pumpState ? HIGH : LOW);
    vTaskDelay(1000 / portTICK_PERIOD_MS); // Delay 1 giây
  }
}

// task xử lý đầu vào
void taskHandleInput(void *pvParameters) {
  pinMode(13, INPUT_PULLUP); // Nút nhấn chuyển đổi chế độ
  pinMode(12, INPUT_PULLUP); // Nút nhấn bật/tắt bơm thủ công

  while (1) {
    if (digitalRead(13) == LOW) { // Chuyển đổi chế độ
      autoMode = !autoMode;
      lcd.clear();
      lcd.print(autoMode ? "Auto Mode" : "Manual Mode");
vTaskDelay(2000 / portTICK_PERIOD_MS);
    }

    if (!autoMode && digitalRead(12) == LOW) { // Điều khiển bơm thủ công
      pumpState = !pumpState;
      digitalWrite(RELAY_PIN, pumpState ? HIGH : LOW);
      lcd.clear();
      lcd.print(pumpState ? "Pump ON" : "Pump OFF");
      vTaskDelay(500 / portTICK_PERIOD_MS);
    }

    vTaskDelay(100 / portTICK_PERIOD_MS); // Delay nhỏ để kiểm tra nút nhấn
  }
}

// Hàm setup
void setup() {
  Serial.begin(115200);

  // Khởi tạo cảm biến
  dht.begin();
  pinMode(SOIL_MOISTURE_PIN, INPUT);
  pinMode(RAIN_SENSOR_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Tắt bơm ban đầu

  // Khởi tạo LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("System Init...");

  // Tạo các task
  xTaskCreate(taskReadSensors, "Read Sensors", 2048, NULL, 3, NULL);
  xTaskCreate(taskUpdateLCD, "Update LCD", 2048, NULL, 1, NULL);
  xTaskCreate(taskControlPump, "Control Pump", 2048, NULL, 4, NULL);
  xTaskCreate(taskHandleInput, "Handle Input", 2048, NULL, 2, NULL);
}

// Hàm loop không sử dụng vì FreeRTOS sẽ quản lý task
void loop() {
  // Không cần thiết vì FreeRTOS quản lý các task
}
