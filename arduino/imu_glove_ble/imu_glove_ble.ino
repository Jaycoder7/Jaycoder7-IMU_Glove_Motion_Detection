#include <jaycoder7-project-1_inferencing.h>
#include "LSM6DS3.h"
#include "Wire.h"
#include <cstring>
#include <bluefruit.h>

LSM6DS3 myIMU(I2C_MODE, 0x6A);
static float buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];
BLEService gestureService("19B10000-E8F2-537E-4F6C-D104768A1214");
BLECharacteristic gestureCharacteristic("19B10001-E8F2-537E-4F6C-D104768A1214");

int raw_feature_get_data(size_t offset, size_t length, float *out_ptr) { memcpy(out_ptr, buffer + offset, length * sizeof(float)); return 0; }

void setup() {
    Serial.begin(115200);
    unsigned long start = millis();
    while (!Serial && millis() - start < 3000) delay(10);
    if (myIMU.begin() != 0) { Serial.println("IMU initialization failed"); while (1) delay(100); }
    Bluefruit.begin(); Bluefruit.setName("AI-IMU-Glove"); Bluefruit.setTxPower(4);
    gestureService.begin();
    gestureCharacteristic.setProperties(CHR_PROPS_READ | CHR_PROPS_NOTIFY);
    gestureCharacteristic.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
    gestureCharacteristic.setMaxLen(32); gestureCharacteristic.begin(); gestureCharacteristic.write("none", 4);
    Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
    Bluefruit.Advertising.addTxPower(); Bluefruit.Advertising.addService(gestureService); Bluefruit.ScanResponse.addName();
    Bluefruit.Advertising.restartOnDisconnect(true); Bluefruit.Advertising.setInterval(32, 244); Bluefruit.Advertising.setFastTimeout(30); Bluefruit.Advertising.start(0);
    Serial.println("Live Edge Impulse classification started"); Serial.println("BLE device: AI-IMU-Glove");
}

void loop() {
    const float sample_interval_ms = 1000.0f / EI_CLASSIFIER_FREQUENCY; size_t index = 0;
    while (index < EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE) {
        unsigned long sample_start = millis();
        buffer[index++] = myIMU.readFloatAccelX() * 9.80665f; buffer[index++] = myIMU.readFloatAccelY() * 9.80665f; buffer[index++] = myIMU.readFloatAccelZ() * 9.80665f;
        buffer[index++] = myIMU.readFloatGyroX(); buffer[index++] = myIMU.readFloatGyroY(); buffer[index++] = myIMU.readFloatGyroZ();
        unsigned long elapsed = millis() - sample_start; if (elapsed < sample_interval_ms) delay((unsigned long)(sample_interval_ms - elapsed));
    }
    signal_t signal; signal.total_length = EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE; signal.get_data = raw_feature_get_data;
    ei_impulse_result_t result = { 0 }; EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);
    if (res != EI_IMPULSE_OK) { Serial.print("Classifier error: "); Serial.println(res); return; }
    Serial.println("Predictions:");
    for (size_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) { Serial.print("  "); Serial.print(ei_classifier_inferencing_categories[i]); Serial.print(": "); Serial.println(result.classification[i].value, 5); }
    Serial.println(); float best_value = 0.0f; const char *best_label = "none";
    for (size_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) if (result.classification[i].value > best_value) { best_value = result.classification[i].value; best_label = ei_classifier_inferencing_categories[i]; }
    if (best_value >= 0.80f) { Serial.print("GESTURE:"); Serial.println(best_label); size_t n = strlen(best_label); if (n > 31) n = 31; gestureCharacteristic.notify((uint8_t *)best_label, n); }
}
