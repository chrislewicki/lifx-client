#pragma once
#include <pebble.h>

// Command codes sent from C to JS
#define LIFX_CMD_FETCH_LIGHTS 1
#define LIFX_CMD_SET_WHITE    2
#define LIFX_CMD_SET_COLOR    3

// Response type codes received from JS
#define LIFX_RESP_TARGET       10
#define LIFX_RESP_TARGETS_DONE 11
#define LIFX_RESP_ACK          20
#define LIFX_RESP_ERROR        30
#define LIFX_RESP_NO_TOKEN     31

typedef void (*LifxTargetCallback)(int index, const char *name, const char *selector);
typedef void (*LifxTargetsDoneCallback)(int count);
typedef void (*LifxAckCallback)(void);
typedef void (*LifxErrorCallback)(const char *message);
typedef void (*LifxNoTokenCallback)(void);

typedef struct {
  LifxTargetCallback      on_target;
  LifxTargetsDoneCallback on_targets_done;
  LifxAckCallback         on_ack;
  LifxErrorCallback       on_error;
  LifxNoTokenCallback     on_no_token;
} LifxCallbacks;

void lifx_service_init(LifxCallbacks callbacks);
void lifx_service_deinit(void);

void lifx_fetch_lights(void);
void lifx_set_white(const char *selector, int brightness_pct, int kelvin);
void lifx_set_color(const char *selector, int hue, int saturation_pct, int brightness_pct);
