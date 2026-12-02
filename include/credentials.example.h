#pragma once

// Copy this file to credentials.h. Public EMQX settings are ready for a demo.
// credentials.h is ignored by Git.

#include "emqx-public-ca.h"

#define BLYNK_TEMPLATE_ID "TMPL_REPLACE_ME"
#define BLYNK_TEMPLATE_NAME "Bedroom Curtain"
#define BLYNK_AUTH_TOKEN ""

#define MQTT_HOST "broker.emqx.io"
#define MQTT_PORT 8883
#define MQTT_USERNAME ""
#define MQTT_PASSWORD ""

// Keep these defaults for Wokwi. For a physical ESP32, enter your Wi-Fi
// credentials and set CURTAIN_WIFI_CHANNEL to 0 for automatic channel scan.
#define CURTAIN_WIFI_SSID "Wokwi-GUEST"
#define CURTAIN_WIFI_PASSWORD ""
#define CURTAIN_WIFI_CHANNEL 6

