#include <Arduino.h>
#include <DHT.h>
#include <math.h>

#define DHT_PIN 13
#define DHT_TYPE DHT22
#define LED_PIN 2

#define SENSOR_PERIOD_MS 2500
#define LED_PERIOD_MS 500
#define SERIAL_PERIOD_MS 3000

DHT dht(DHT_PIN, DHT_TYPE);

struct SensorData {
  float temperature;
  float humidity;
  bool valid;
  unsigned long sensorPeriod;
  unsigned long sensorExecution;
  unsigned long ledPeriod;
  unsigned long ledExecution;
};

SensorData data = {NAN, NAN, false, 0, 0, 0, 0};
SemaphoreHandle_t dataMutex;

void sensorTask(void *parameter) {
  TickType_t lastWake = xTaskGetTickCount();
  unsigned long previousStart = 0;

  for (;;) {
    unsigned long start = millis();

    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    unsigned long execution = millis() - start;
    unsigned long period = previousStart ? start - previousStart : 0;
    previousStart = start;

    if (xSemaphoreTake(dataMutex, portMAX_DELAY) == pdTRUE) {
      if (!isnan(temperature) && !isnan(humidity)) {
        data.temperature = temperature;
        data.humidity = humidity;
        data.valid = true;
      } else {
        // Preserve the last known-good reading if a later read fails.
        // The first invalid read leaves valid=false until a good sample arrives.
      }
      data.sensorPeriod = period;
      data.sensorExecution = execution;
      xSemaphoreGive(dataMutex);
    }

    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(SENSOR_PERIOD_MS));
  }
}

void ledTask(void *parameter) {
  TickType_t lastWake = xTaskGetTickCount();
  unsigned long previousStart = 0;
  bool ledState = false;

  for (;;) {
    unsigned long start = millis();

    ledState = !ledState;
    digitalWrite(LED_PIN, ledState);

    unsigned long execution = millis() - start;
    unsigned long period = previousStart ? start - previousStart : 0;
    previousStart = start;

    if (xSemaphoreTake(dataMutex, portMAX_DELAY) == pdTRUE) {
      data.ledPeriod = period;
      data.ledExecution = execution;
      xSemaphoreGive(dataMutex);
    }

    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(LED_PERIOD_MS));
  }
}

void serialTask(void *parameter) {
  TickType_t lastWake = xTaskGetTickCount();
  unsigned long previousStart = 0;

  for (;;) {
    unsigned long start = millis();
    unsigned long period = previousStart ? start - previousStart : 0;
    previousStart = start;

    SensorData snapshot;
    if (xSemaphoreTake(dataMutex, portMAX_DELAY) == pdTRUE) {
      snapshot = data;
      xSemaphoreGive(dataMutex);
    }

    Serial.println("\n===== MULTITASKING SENSOR HUB =====");

    if (snapshot.valid) {
      Serial.print("Temperature: ");
      Serial.print(snapshot.temperature);
      Serial.println(" C");

      Serial.print("Humidity: ");
      Serial.print(snapshot.humidity);
      Serial.println(" %");
    } else {
      Serial.println("DHT22 reading not available yet.");
    }

    Serial.println("\n--- TASK TIMING ---");
    Serial.print("Sensor Period: ");
    Serial.print(snapshot.sensorPeriod);
    Serial.println(" ms");

    Serial.print("Sensor Execution: ");
    Serial.print(snapshot.sensorExecution);
    Serial.println(" ms");

    Serial.print("LED Period: ");
    Serial.print(snapshot.ledPeriod);
    Serial.println(" ms");

    Serial.print("LED Execution: ");
    Serial.print(snapshot.ledExecution);
    Serial.println(" ms");

    Serial.print("Serial Period: ");
    Serial.print(period);
    Serial.println(" ms");

    Serial.println("==============================");

    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(SERIAL_PERIOD_MS));
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  dht.begin();
  Serial.println("\nESP32 FREE RTOS SENSOR HUB");
  Serial.println("Initializing DHT22...");

  // Give the DHT22 time to stabilize before the first task read.
  vTaskDelay(pdMS_TO_TICKS(2000));

  dataMutex = xSemaphoreCreateMutex();
  if (dataMutex == NULL) {
    Serial.println("Mutex creation failed!");
    while (true) {
      vTaskDelay(pdMS_TO_TICKS(1000));
    }
  }

  Serial.println("Creating FreeRTOS tasks...");

  BaseType_t sensorCreated = xTaskCreate(sensorTask, "Sensor Task", 4096, NULL, 2, NULL);
  BaseType_t ledCreated = xTaskCreate(ledTask, "LED Task", 2048, NULL, 1, NULL);
  BaseType_t serialCreated = xTaskCreate(serialTask, "Serial Task", 4096, NULL, 1, NULL);

  if (sensorCreated == pdPASS && ledCreated == pdPASS && serialCreated == pdPASS) {
    Serial.println("All 3 tasks created successfully!");
  } else {
    Serial.println("ERROR: One or more task creations failed!");
  }
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}
