#include <Arduino.h>
#include <FeedbackServo.h>

#include <PS4Controller.h>
#include "esp_bt_main.h"
#include "esp_bt_device.h"
#include "esp_gap_bt_api.h"
#include "esp_err.h"
#include "BLEDevice.h"

#define PIN_ROTATE 19
#define PIN_SERVO1 18
#define PIN_SERVO2 17
#define PIN_SERVO3 16
#define PIN_WRIST 26
#define PIN_CLAW 27
#define PIN_FEEDBACK_CLAW 32

#define CLAW_MIN 110
#define CLAW_MAX 170

#define ARM_SPEED 2

uint8_t new_mac[] = {0x7c, 0x9e, 0xbd, 0xfa, 0x0b, 0xac};

ServoSmooth _claw_servo;
FeedbackServo claw_servo(&_claw_servo, "/servo_1.dat", PIN_FEEDBACK_CLAW, CLAW_MIN, CLAW_MAX);
ServoSmooth wrist_servo;
ServoSmooth rotate_servo;
ServoSmooth servo1;
ServoSmooth servo2;
ServoSmooth servo3;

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

void static write_feedback_angle(FeedbackServo& servo, int angle)
{
    servo.setTargetAngle(angle);
}

void static write_angle(Smooth& servo, int angle, int& cur_angle)
{
    cur_angle = constrain(angle, 0, 180);
    servo.setTargetDeg(cur_angle);
}

void static write_angle(Smooth& servo, int angle)
{
    servo.setTargetDeg(angle);
}

void do_claw(){

    static int angle = claw_servo.getCurrentAngle();
    if (PS4.Cross()) // разомкнуть
    {
        write_feedback_angle(claw_servo, CLAW_MIN);
        angle = CLAW_MIN;
    }
    else if (PS4.Square()) // замкнуть
    {
        write_feedback_angle(claw_servo, CLAW_MAX);
        angle = CLAW_MAX;
    }

    // плавное сведение
    if (PS4.L2()) // разомкнуть
    {
        angle = constrain(angle + ARM_SPEED, CLAW_MIN, CLAW_MAX);
        write_feedback_angle(claw_servo, angle);
        log_d("claw angle: %d\n", angle);
    }
    else if (PS4.R2()) // замкнуть
    {
        angle = constrain(angle - ARM_SPEED, CLAW_MIN, CLAW_MAX);
        write_feedback_angle(claw_servo, angle);
        log_d("claw angle: %d\n", angle);
    }
}

void do_wrist(){

    static int angle = 90;
    if (PS4.L1())
    {
        angle = constrain(angle + ARM_SPEED, 0, 180);
        write_angle(wrist_servo, angle);
        log_d("wrist angle: %d\n", angle);
    }
    else if (PS4.R1())
    {
        angle = constrain(angle - ARM_SPEED, 0, 180);
        write_angle(wrist_servo, angle);
        log_d("wrist angle: %d\n", angle);
    }
}

void do_rotate(){

    static int angle = 90;
    if (PS4.Left())
    {
        angle = constrain(angle + ARM_SPEED, 0, 180);
        write_angle(rotate_servo, angle);
        log_d("rotate angle: %d\n", angle);
    }
    else if (PS4.Right())
    {
        angle = constrain(angle - ARM_SPEED, 0, 180);
        write_angle(rotate_servo, angle);
        log_d("rotate angle: %d\n", angle);
    }
}

void do_servo1(){

    byte RX = PS4.RStickX();
    if (RX == 128)
        return;

    static int angle = 90;
    if (RX < 128) // up
    {
        angle = constrain(angle + ARM_SPEED, 0, 180);
        write_angle(servo1, angle);
        log_d("servo1 angle: %d\n", angle);
    }
    else
    {
        angle = constrain(angle - ARM_SPEED, 0, 180);
        write_angle(servo1, angle);
        log_d("servo1 angle: %d\n", angle);
    }
}

void do_servo2(){

    byte RY = PS4.RStickY();
    if (RY == 128)
        return;

    static int angle = 90;
    if (RY > 128) // up
    {
        angle = constrain(angle + ARM_SPEED, 0, 180);
        write_angle(servo2, angle);
        log_d("servo2 angle: %d\n", angle);
    }
    else
    {
        angle = constrain(angle - ARM_SPEED, 0, 180);
        write_angle(servo2, angle);
        log_d("servo2 angle: %d\n", angle);
    }
}

void do_servo3(){

    byte LY = PS4.LStickY();
    if (LY == 128)
        return;

    static int angle = 90;
    if (LY < 128) // up
    {
        angle = constrain(angle + ARM_SPEED, 0, 180);
        write_angle(servo3, angle);
        log_d("servo2 angle: %d\n", angle);
    }
    else
    {
        angle = constrain(angle - ARM_SPEED, 0, 180);
        write_angle(servo3, angle);
        log_d("servo2 angle: %d\n", angle);
    }
}

void setup(){
    Serial.begin(115200);
    Serial.setDebugOutput(true);

    change_mac();
    connect_ps4_controller();

    _claw_servo.attach(PIN_CLAW);
    _claw_servo.setSpeed(CLAW_MAX);
    _claw_servo.setAccel(1.0);

    wrist_servo.setTargetDeg(90);
    wrist_servo.setAutoDetach(false);
    wrist_servo.attach(PIN_WRIST);
    wrist_servo.setSpeed(180);
    wrist_servo.setAccel(1.0);

    rotate_servo.setTargetDeg(90);
    rotate_servo.setAutoDetach(false);
    rotate_servo.attach(PIN_ROTATE);
    rotate_servo.setSpeed(90);
    rotate_servo.setAccel(0);

    servo1.setTargetDeg(90);
    servo1.setAutoDetach(false);
    servo1.attach(PIN_SERVO1);
    servo1.setSpeed(30);
    servo1.setAccel(0);

    servo2.setTargetDeg(90);
    servo2.setAutoDetach(false);
    servo2.attach(PIN_SERVO2);
    servo2.setSpeed(90);
    servo2.setAccel(0);

    servo3.setTargetDeg(90);
    servo3.setAutoDetach(false);
    servo3.attach(PIN_SERVO3);
    servo3.setSpeed(180);
    servo3.setAccel(1.0);
}

void loop(){
    static uint32_t tmr;
    if (millis() - tmr >= 20){
        tmr = millis();

        if (PS4.isConnected()){
            do_claw();
            do_wrist();

            do_servo3();
            claw_servo.tickManual();
            wrist_servo.tickManual();
            rotate_servo.tickManual();
            servo1.tickManual();
            servo2.tickManual();
            servo3.tickManual();

            static uint32_t tmr2;
            if (millis() - tmr2 >= 100){
                tmr2 = millis();
                do_rotate();
                do_servo1();
                do_servo2();
            }
        }
    }
}