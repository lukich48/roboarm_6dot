#include <Arduino.h>
#include <Servo.h>
#include <FeedbackServo.h>

#include <PS4Controller.h>
#include "esp_bt_main.h"
#include "esp_bt_device.h"
#include "esp_gap_bt_api.h"
#include "esp_err.h"
#include "BLEDevice.h"

// #define PIN_L_SERVO 32
// #define PIN_R_SERVO 33
// #define PIN_ARM 25
#define PIN_WRIST 26
#define PIN_CLAW 27
#define FEEDBACK_CLAW 32

// #define WRIST_MIN 0
// #define WRIST_MAX 180

#define CLAW_MIN 110
#define CLAW_MAX 170

#define ARM_SPEED 2

int cur_wrist_angle = 90;
int cur_claw_angle = CLAW_MIN;

uint8_t new_mac[] = {0x7c, 0x9e, 0xbd, 0xfa, 0x0b, 0xac};

// byte servoPin = 27;
// byte feedbackPin = 32;
Servo _claw_servo;
FeedbackServo claw_servo("/servo_1.dat", &_claw_servo, FEEDBACK_CLAW, 0, 180, CLAW_MIN, CLAW_MAX);

void change_mac(){
  if (BLEDevice::getInitialized()) BLEDevice::deinit(true);
  esp_base_mac_addr_set(new_mac);
  BLEDevice::init("ESP32");
}

// original code https://github.com/un0038998/PS4Controller_ESP32/blob/main/Remove_Paired_Devices/Remove_Paired_Devices.ino
void removePairedDevices(){
  uint8_t pairedDeviceBtAddr[20][6];  
  int count = esp_bt_gap_get_bond_device_num();
  esp_bt_gap_get_bond_device_list(&count, pairedDeviceBtAddr);
  for(int i = 0; i < count; i++) 
  {
    uint8_t* address = pairedDeviceBtAddr[i];
    Serial.printf("drop device - %02x:%02x:%02x:%02x:%02x:%02x\n", address[0],address[1],address[2],address[3],address[4],address[5]);
    esp_bt_gap_remove_bond_device(pairedDeviceBtAddr[i]);
  }
}

void connect_ps4_controller(){
    PS4.begin();

    removePairedDevices(); // to avoid re-pairing issues

    const uint8_t* address = esp_bt_dev_get_address();
    char str[100];
    sprintf(str, "ESP32's Bluetooth MAC address is - %02x:%02x:%02x:%02x:%02x:%02x\n", address[0],address[1],address[2],address[3],address[4],address[5]);
    Serial.println(str);
}

void static write_angle(Servo& servo, int angle, int& cur_angle)
{
    cur_angle = constrain(angle, 0, 180);
    servo.write(cur_angle);

    // Serial.printf("angle: %d cur_angle: %d\n", angle, cur_angle);
}

void static write_feedback_angle(FeedbackServo& servo, int angle, int& cur_angle)
{
    cur_angle = constrain(angle, 0, 180);
    servo.write(cur_angle);

    // Serial.printf("angle: %d cur_angle: %d\n", angle, cur_angle);
}

void do_claw(){
    static uint32_t tmr;
    static bool claw, unclaw;

    if (PS4.Square()) // разомкнуть
    {
        write_feedback_angle(claw_servo, CLAW_MIN, cur_claw_angle);
        unclaw = true;
    }
    else if (PS4.Cross()) // замкнуть
    {
        write_feedback_angle(claw_servo, CLAW_MAX, cur_claw_angle);
        claw = true;
    }

    // плавное сведение
    int angle;
    if (PS4.R1()) // разомкнуть
    {
        angle = constrain(cur_claw_angle + ARM_SPEED, 0, 180);
        write_feedback_angle(claw_servo, angle, cur_claw_angle);
        log_d("claw angle: %d\n", angle);
    }
    else if (PS4.L1()) // замкнуть
    {
        angle = constrain(cur_claw_angle - ARM_SPEED, 0, 180);
        write_feedback_angle(claw_servo, angle, cur_claw_angle);
        log_d("claw angle: %d\n", angle);
    }
}

void setup(){
    Serial.begin(115200);
    Serial.setDebugOutput(true);

    _claw_servo.attach(PIN_CLAW);
}

void loop(){
    

}