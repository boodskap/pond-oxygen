// Settings built into the pond oxygen sensor. The parts marked SAME must match the receiver's config.h.
// The same program goes on every sensor: what differs from home to home (the link, the LoRaWAN
// keys and so on) is set over USB or by radio, and kept on the sensor.
#pragma once
#include <stdint.h>

#include "sensor_link.h"

// SAME: the key that every sensor starts with. It is public, so anybody could pose as your sensor with it.
// You need not change it here: give each sensor the key of your home over USB, which the receiver shows
// under "Add a sensor" on its page. For many units it can be quicker to put your own 16 numbers here.
constexpr uint8_t LINK_KEY[16] = {0x31, 0x9C, 0x47, 0xE0, 0x5B, 0x12, 0xAA, 0x6D,
                                  0x84, 0x3F, 0xC1, 0x70, 0x2E, 0xD9, 0x56, 0x0B};
// SAME: radio settings for the home receiver, inside India's licence-exempt 865-868 MHz band.
constexpr uint32_t LORA_HZ = 865402500;
constexpr uint32_t LORA_BANDWIDTH_HZ = 125000;
constexpr uint8_t LORA_SPREADING = 9;
constexpr uint8_t LORA_CODING = 7;
constexpr uint8_t LORA_SYNC = 0x12;
constexpr uint16_t LORA_PREAMBLE = 12;

constexpr uint32_t ANSWER_WAIT_MS = 1200;  // how long to listen for the receiver's answer

constexpr int8_t POWER_START_DBM = 14;
constexpr int8_t POWER_MIN_DBM = 2;
constexpr int8_t POWER_MAX_DBM = 20;

// LoRaWAN region: IN865, EU868, US915, AU915, AS923, AS923_2, AS923_3, AS923_4, KR920 or CN470.
// US915 and AU915 usually need sub-band 2, CN470 sub-band 1, the others 0.
#define LORAWAN_REGION IN865
constexpr uint8_t LORAWAN_SUB_BAND = 0;
constexpr uint8_t LORAWAN_PORT = 1;
// The Things Network allows 30 s of sending a day, which is 1250 ms an hour.
constexpr uint32_t LORAWAN_AIRTIME_MS_PER_HOUR = 1250;

// What this product is, and its settings with their first values. They can be changed on the
// receiver's web page, from the LoRaWAN gateway and over USB.
constexpr sensorlink::ProductCode PRODUCT = sensorlink::kPondProduct;
constexpr const char* PRODUCT_NAME = "Pond oxygen sensor";
static const sensorlink::Item PRODUCT_SETTINGS[] = {
    {sensorlink::kPeriodS, 1800},
    {sensorlink::kLowWaterOxygen, 40},  // warn below 4.0 mg/litre. Ask what your fish or shrimp need
    {sensorlink::kSalinityPpt, 0},      // salt in the water, grams per litre: 0 for fresh water
    {sensorlink::kHeightM, 0},          // height above the sea, because thin air gives less oxygen
    {sensorlink::kCalibrate, 0},        // 10000: the probe is in 100 % air now. 1: it is in water without oxygen
};

// The probe takes about 65 mA from the battery while it is on (0.2 W, by its manual), so it rests in
// between. It is asked more often when the oxygen is close to the limit, or on its way there.
constexpr uint32_t LOOK_MS = 30 * 60000UL;
constexpr uint32_t LOOK_CLOSE_MS = 15 * 60000UL;
constexpr uint32_t LOOK_LOW_BATTERY_MS = 60 * 60000UL;
constexpr uint32_t LOOK_TWICE_MS = 2 * 60000UL;  // a low or a failed reading is checked again after this
constexpr int32_t CLOSE_MGL_100 = 150;           // "close": less than 1.5 mg/litre above the limit

// One look. The manual gives up to 60 s until the probe has followed a change, but no warm-up time.
constexpr uint32_t WARM_UP_MS = 20000;         // believe nothing before this. Estimated, not measured
constexpr uint32_t CALIBRATE_WARM_UP_MS = 60000;
constexpr uint32_t LONGEST_LOOK_MS = 90000;    // give up if the reading has not held still by then
constexpr uint32_t SILENT_MS = 10000;          // give up if the probe has said nothing by then
constexpr uint32_t ASK_EVERY_MS = 2000;
constexpr uint32_t ANSWER_TIMEOUT_MS = 500;
constexpr uint32_t PROBE_BAUD = 4800;          // the probe's factory setting
constexpr uint8_t PROBE_ADDRESS = 1;           // and this too

// Water in a pond gains and loses oxygen every day. A saturation that has moved by less than this for
// 24 hours is therefore taken for a fault: a probe that hangs in the air shows a steady 100 %. Set it
// to 0 for a tank with steady aeration, and then make sure in another way that the probe is in the water.
constexpr int32_t FLAT_PERCENT_10 = 30;  // 3.0 points of saturation

// Battery limits for a 3.7 V lithium cell
constexpr uint16_t BATTERY_SAVE_MV = 3550;    // below this, report hourly
constexpr uint16_t BATTERY_STOP_MV = 3300;    // below this, stop measuring and wait for sun
constexpr uint16_t BATTERY_SAVE_PERIOD_S = 3600;
