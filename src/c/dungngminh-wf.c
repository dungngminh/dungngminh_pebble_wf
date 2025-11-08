#include <pebble.h>
#include <string.h>

static Window *s_main_window;

static TextLayer *s_hour_layer;
static TextLayer *s_minute_layer;
static TextLayer *s_date_layer;

static AppTimer *s_welcome_timer;

static void main_window_load(Window *window)
{
  Layer *windows_layer = window_get_root_layer(window);
  GRect windows_bound = layer_get_bounds(windows_layer);

  // Create hour layer
  s_hour_layer = text_layer_create(GRect(
      0,
      (windows_bound.size.h - 120) / 2,
      windows_bound.size.w,
      120));

  text_layer_set_text(s_hour_layer, "Hello");
  text_layer_set_background_color(s_hour_layer, GColorClear);
  text_layer_set_text_color(s_hour_layer, GColorBlack);
  text_layer_set_text_alignment(s_hour_layer, GTextAlignmentCenter);
  text_layer_set_font(s_hour_layer, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD));

  // Create minute layer
  s_minute_layer = text_layer_create(GRect(
      0,
      (windows_bound.size.h - 120) / 2 + 50,
      windows_bound.size.w,
      80));

  text_layer_set_text(s_minute_layer, "dungngminh");
  text_layer_set_background_color(s_minute_layer, GColorClear);
  text_layer_set_text_color(s_minute_layer, GColorBlack);
  text_layer_set_text_alignment(s_minute_layer, GTextAlignmentCenter);
  text_layer_set_font(s_minute_layer, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD));

  // Create date layer at the bottom
  s_date_layer = text_layer_create(GRect(
      0,
      windows_bound.size.h - 35,
      windows_bound.size.w,
      30));

  text_layer_set_text(s_date_layer, "");
  text_layer_set_background_color(s_date_layer, GColorClear);
  text_layer_set_text_color(s_date_layer, GColorBlack);
  text_layer_set_text_alignment(s_date_layer, GTextAlignmentCenter);
  text_layer_set_font(s_date_layer, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD));

  // ADD Text layers to window layer
  layer_add_child(windows_layer, text_layer_get_layer(s_hour_layer));
  layer_add_child(windows_layer, text_layer_get_layer(s_minute_layer));
  layer_add_child(windows_layer, text_layer_get_layer(s_date_layer));
}

static void main_window_unload(Window *window)
{
  text_layer_destroy(s_hour_layer);
  text_layer_destroy(s_minute_layer);
  text_layer_destroy(s_date_layer);
}

static void animation_stopped(Animation *anim, bool finished, void *context)
{
  TextLayer *layer = (TextLayer *)context;
  layer_set_hidden(text_layer_get_layer(layer), false);
}

static void animate_layer(TextLayer *layer)
{
  Layer *layer_to_animate = text_layer_get_layer(layer);
  GRect current_frame = layer_get_frame(layer_to_animate);

  // First animation - scale vertically to 0
  GRect mid_frame = GRect(
      current_frame.origin.x,
      current_frame.origin.y + (current_frame.size.h / 2),
      current_frame.size.w,
      0);

  PropertyAnimation *scale_down = property_animation_create_layer_frame(layer_to_animate, &current_frame, &mid_frame);
  Animation *anim1 = property_animation_get_animation(scale_down);
  animation_set_duration(anim1, 150);
  animation_set_curve(anim1, AnimationCurveEaseIn);

  // Second animation - scale back to normal
  PropertyAnimation *scale_up = property_animation_create_layer_frame(layer_to_animate, &mid_frame, &current_frame);
  Animation *anim2 = property_animation_get_animation(scale_up);
  animation_set_duration(anim2, 150);
  animation_set_curve(anim2, AnimationCurveEaseOut);

  // Create sequence
  Animation *sequence = animation_sequence_create(anim1, anim2, NULL);
  animation_set_handlers(sequence, (AnimationHandlers){.stopped = animation_stopped}, layer);

  animation_schedule(sequence);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed)
{
  static char s_hour_buffer[3];
  static char s_minute_buffer[3];
  static char s_date_buffer[10];

  // Write the current time into separate buffers
  strftime(s_hour_buffer, sizeof(s_hour_buffer), "%H", tick_time);
  strftime(s_minute_buffer, sizeof(s_minute_buffer), "%M", tick_time);
  strftime(s_date_buffer, sizeof(s_date_buffer), "%d %b", tick_time);

  // Update all text layers
  text_layer_set_text(s_hour_layer, s_hour_buffer);
  text_layer_set_text(s_minute_layer, s_minute_buffer);
  text_layer_set_text(s_date_layer, s_date_buffer);
}

static void show_time_after_welcome(void *data)
{
  text_layer_set_font(s_hour_layer, fonts_get_system_font(FONT_KEY_LECO_42_NUMBERS));
  text_layer_set_font(s_minute_layer, fonts_get_system_font(FONT_KEY_LECO_42_NUMBERS));

  time_t now = time(NULL);
  struct tm *tick_time = localtime(&now);

  // Start updating time
  tick_handler(tick_time, MINUTE_UNIT);
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
}

static void init()
{
  s_main_window = window_create();
  window_set_window_handlers(s_main_window, (WindowHandlers){
                                                .load = main_window_load,
                                                .unload = main_window_unload,
                                            });

  window_stack_push(s_main_window, true);

  // Schedule timer to show time after welcome message (2 seconds)
  s_welcome_timer = app_timer_register(2000, show_time_after_welcome, NULL);
}

static void deinit()
{
  window_destroy(s_main_window);
}

int main(void)
{
  init();
  app_event_loop();
  deinit();
}