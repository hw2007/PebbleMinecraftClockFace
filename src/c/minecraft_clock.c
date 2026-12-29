#include <pebble.h>

#define SETTINGS_KEY 1


// Create struct to hold user settings
typedef struct clay_settings {
  bool showDigitalTime;
} ClaySettings;
static ClaySettings settings;

static Window* s_main_window;

// The clock background
static BitmapLayer* s_bg_layer;
static GBitmap* s_bg_bmp;

// The inner moving/rotating part of the clock
static BitmapLayer* s_clock_layer;
static GBitmap* s_clock_bmp = NULL;
// Between 0-63 (inclusive) for each frame of animation the clock has. Set to -1 initially to force a redraw
int current_clock_frame = -1; 
// List of all frame resources
static const uint32_t clock_frames[64] = {
  RESOURCE_ID_IMAGE_CLOCK_00_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_01_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_02_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_03_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_04_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_05_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_06_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_07_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_08_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_09_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_10_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_11_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_12_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_13_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_14_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_15_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_16_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_17_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_18_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_19_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_20_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_21_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_22_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_23_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_24_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_25_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_26_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_27_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_28_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_29_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_30_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_31_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_32_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_33_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_34_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_35_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_36_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_37_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_38_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_39_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_40_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_41_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_42_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_43_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_44_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_45_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_46_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_47_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_48_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_49_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_50_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_51_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_52_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_53_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_54_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_55_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_56_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_57_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_58_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_59_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_60_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_61_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_62_GABBRO,
  RESOURCE_ID_IMAGE_CLOCK_63_GABBRO
};

// Digital clock display
static TextLayer* s_digital_time_layer;


static void update_clock(struct tm* time) {
  // Get minutes since noon (First clock image represents noon)
  int hours_past_noon = time->tm_hour - 12;
  int minutes = time->tm_min;
  int mins_past_noon = hours_past_noon*60 + minutes;

  // Get the best frame to represent this time
  int new_frame = ((mins_past_noon + 720) * 64 / 1440 + 32) % 64; // 1440 is the number of minutes in a day, 720 is the due to min hours past noon being -720, 64 is the number of frames

  // Update the display if needed
  if (new_frame != current_clock_frame) {
    GBitmap* new_bmp = gbitmap_create_with_resource(clock_frames[new_frame]);
    bitmap_layer_set_bitmap(s_clock_layer, new_bmp);

    if (s_clock_bmp != NULL) {
      gbitmap_destroy(s_clock_bmp);
    }
    
    s_clock_bmp = new_bmp;
    current_clock_frame = new_frame;
  }

  // Write the current hrs & mins to a buffer
  static char s_time_buffer[8];
  strftime(s_time_buffer, sizeof(s_time_buffer), clock_is_24h_style() ? "%H:%M" : "%I:%M", time);
  // Display the time digitally
  text_layer_set_text(s_digital_time_layer, s_time_buffer);
}

static void tick_handler(struct tm* tick_time, TimeUnits units_changed) {
  update_clock(tick_time);
}

static void default_settings() {
  settings.showDigitalTime = true;
}

static void save_settings() {
  persist_write_data(SETTINGS_KEY, &settings, sizeof(settings));
}

static void load_settings() {
  default_settings();
  persist_read_data(SETTINGS_KEY, &settings, sizeof(settings));
}

static void apply_settings() {
  layer_set_hidden(text_layer_get_layer(s_digital_time_layer), !settings.showDigitalTime);
}

static void inbox_received_handler(DictionaryIterator *iter, void *context) {
  Tuple* showDigitalTime_tuple = dict_find(iter, MESSAGE_KEY_showDigitalTime);
  if (showDigitalTime_tuple) {
    settings.showDigitalTime = showDigitalTime_tuple->value->int32 == 1;
  }

  save_settings();
  apply_settings();
}

static void main_window_load(Window* window) {
  // Get the main window layer
  Layer* main_layer = window_get_root_layer(window);
  // Get window/display size
  GRect bounds = layer_get_bounds(main_layer);
  printf("Display size: %d, %d\n", bounds.size.w, bounds.size.h);

  // Create clock background
  s_bg_bmp = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_CLOCK_BG_GABBRO);
  s_bg_layer = bitmap_layer_create(GRect(0, 0, bounds.size.w, bounds.size.h));
  bitmap_layer_set_compositing_mode(s_bg_layer, GCompOpSet);
  bitmap_layer_set_bitmap(s_bg_layer, s_bg_bmp);
  // Add it to the main window
  layer_add_child(main_layer, bitmap_layer_get_layer(s_bg_layer));

  // Create clock inner
  s_clock_layer = bitmap_layer_create(GRect(22, 22, 216, 151));
  bitmap_layer_set_compositing_mode(s_clock_layer, GCompOpSet);
  // Add it to the main window
  layer_add_child(main_layer, bitmap_layer_get_layer(s_clock_layer));

  // Create digital time display
  s_digital_time_layer = text_layer_create(GRect(87, 195, 86, 43));
  text_layer_set_background_color(s_digital_time_layer, GColorClear);
  text_layer_set_text_color(s_digital_time_layer, GColorFromHEX(0xAA5500));
  text_layer_set_font(s_digital_time_layer, 
    fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_MINECRAFT_32))
  );
  text_layer_set_text_alignment(s_digital_time_layer, GTextAlignmentCenter);
  // Add it to main window
  layer_add_child(main_layer, text_layer_get_layer(s_digital_time_layer));

  // Last thing: Apply user settings
  apply_settings();
}

static void main_window_unload(Window* window) {
  gbitmap_destroy(s_bg_bmp);
  bitmap_layer_destroy(s_bg_layer);

  if (s_clock_bmp != NULL) {
    gbitmap_destroy(s_clock_bmp);
  }
  bitmap_layer_destroy(s_clock_layer);
}

static void init() {
  load_settings();

  // Open AppMessage connection
  app_message_register_inbox_received(inbox_received_handler);
  app_message_open(128, 128);

  // Create and setup main window
  s_main_window = window_create();
  window_set_window_handlers(s_main_window, (WindowHandlers) {
    .load = main_window_load,
    .unload = main_window_unload
  });
  window_set_background_color(s_main_window, GColorBlack);

  // Display window on the watch with animated=true (so it can refresh)
  window_stack_push(s_main_window, true);

  // Display initial time
  time_t temp = time(NULL);
  struct tm* current_time = localtime(&temp);
  update_clock(current_time);

  // Subscribe to time updates every minute
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
}

static void deinit() {
  window_destroy(s_main_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}