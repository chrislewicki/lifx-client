#include "lifx_service.h"

#define INBOX_SIZE  512
#define OUTBOX_SIZE 512

static LifxCallbacks s_callbacks;

static void prv_inbox_received(DictionaryIterator *iter, void *context) {
  Tuple *resp_type_t = dict_find(iter, MESSAGE_KEY_RESP_TYPE);
  if (!resp_type_t) return;

  int resp_type = resp_type_t->value->int32;

  if (resp_type == LIFX_RESP_TARGET) {
    Tuple *index_t = dict_find(iter, MESSAGE_KEY_TARGET_INDEX);
    Tuple *name_t  = dict_find(iter, MESSAGE_KEY_TARGET_NAME);
    Tuple *sel_t   = dict_find(iter, MESSAGE_KEY_TARGET_SELECTOR);
    if (index_t && name_t && sel_t && s_callbacks.on_target) {
      s_callbacks.on_target(
        index_t->value->int32,
        name_t->value->cstring,
        sel_t->value->cstring
      );
    }
  } else if (resp_type == LIFX_RESP_TARGETS_DONE) {
    Tuple *count_t = dict_find(iter, MESSAGE_KEY_TARGET_COUNT);
    if (s_callbacks.on_targets_done) {
      s_callbacks.on_targets_done(count_t ? count_t->value->int32 : 0);
    }
  } else if (resp_type == LIFX_RESP_ACK) {
    if (s_callbacks.on_ack) s_callbacks.on_ack();
  } else if (resp_type == LIFX_RESP_ERROR) {
    if (s_callbacks.on_error) s_callbacks.on_error("LIFX error");
  } else if (resp_type == LIFX_RESP_NO_TOKEN) {
    if (s_callbacks.on_no_token) s_callbacks.on_no_token();
  }
}

static void prv_inbox_dropped(AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Inbox dropped: %d", (int)reason);
}

static void prv_outbox_failed(DictionaryIterator *iter, AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Outbox failed: %d", (int)reason);
}

static void prv_outbox_sent(DictionaryIterator *iter, void *context) {
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Outbox sent OK");
}

void lifx_service_init(LifxCallbacks callbacks) {
  s_callbacks = callbacks;
  app_message_register_inbox_received(prv_inbox_received);
  app_message_register_inbox_dropped(prv_inbox_dropped);
  app_message_register_outbox_failed(prv_outbox_failed);
  app_message_register_outbox_sent(prv_outbox_sent);
  app_message_open(INBOX_SIZE, OUTBOX_SIZE);
}

void lifx_service_deinit(void) {
  app_message_deregister_callbacks();
}

void lifx_fetch_lights(void) {
  DictionaryIterator *iter;
  if (app_message_outbox_begin(&iter) != APP_MSG_OK) return;
  dict_write_int32(iter, MESSAGE_KEY_CMD, LIFX_CMD_FETCH_LIGHTS);
  app_message_outbox_send();
}

void lifx_set_white(const char *selector, int brightness_pct, int kelvin) {
  DictionaryIterator *iter;
  if (app_message_outbox_begin(&iter) != APP_MSG_OK) return;
  dict_write_int32(iter, MESSAGE_KEY_CMD, LIFX_CMD_SET_WHITE);
  dict_write_cstring(iter, MESSAGE_KEY_PARAM_SELECTOR, selector);
  dict_write_int32(iter, MESSAGE_KEY_PARAM_BRIGHTNESS, brightness_pct);
  dict_write_int32(iter, MESSAGE_KEY_PARAM_KELVIN, kelvin);
  app_message_outbox_send();
}

void lifx_set_color(const char *selector, int hue, int saturation_pct, int brightness_pct) {
  DictionaryIterator *iter;
  if (app_message_outbox_begin(&iter) != APP_MSG_OK) return;
  dict_write_int32(iter, MESSAGE_KEY_CMD, LIFX_CMD_SET_COLOR);
  dict_write_cstring(iter, MESSAGE_KEY_PARAM_SELECTOR, selector);
  dict_write_int32(iter, MESSAGE_KEY_PARAM_HUE, hue);
  dict_write_int32(iter, MESSAGE_KEY_PARAM_SATURATION, saturation_pct);
  dict_write_int32(iter, MESSAGE_KEY_PARAM_BRIGHTNESS, brightness_pct);
  app_message_outbox_send();
}
