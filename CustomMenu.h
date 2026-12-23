// CustomMenu.h — On-device OLED menu for Heltec LoRa32 V4 (Portrait 64x128)
// Kept in a separate header so upstream RNode_Firmware updates rebase cleanly.

#ifndef CUSTOM_MENU_H
#define CUSTOM_MENU_H

#if MCU_VARIANT == MCU_ESP32 && HAS_DISPLAY

  #define CUSTOM_MENU_TIMEOUT_MS 15000
  #define CUSTOM_MENU_ITEMS      5

  bool custom_menu_active = false;
  uint8_t custom_menu_index = 0;
  unsigned long custom_menu_last_activity = 0;

  void custom_menu_open() {
    custom_menu_active = true;
    custom_menu_index = 0;
    custom_menu_last_activity = millis();
    display_unblank(true);
  }

  void custom_menu_close() {
    custom_menu_active = false;
    last_disp_update = 0;
  }

  void custom_menu_render() {
    if (!custom_menu_active) return;

    if (millis() - custom_menu_last_activity >= CUSTOM_MENU_TIMEOUT_MS) {
      custom_menu_close();
      return;
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // Header bar (Portrait: 64px wide x 128px tall)
    display.fillRect(0, 0, 64, 14, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(20, 3);
    display.print("MENU");
    display.setTextColor(SSD1306_WHITE);

    // Item 0: Display sleep timeout
    char slp_str[12];
    if (!display_blanking_enabled) {
      snprintf(slp_str, sizeof(slp_str), "Slp:AUS");
    } else {
      uint32_t secs = display_blanking_timeout / 1000;
      snprintf(slp_str, sizeof(slp_str), "Slp:%lus", (unsigned long)secs);
    }

    const char* bt_str = "BT:OFF";
    #if HAS_BLUETOOTH || HAS_BLE
      if (bt_state == BT_STATE_CONNECTED) bt_str = "BT:CON";
      else if (bt_state != BT_STATE_OFF)  bt_str = "BT:ON";
    #endif

    const char* wifi_str = "WiFi:OFF";
    #if HAS_WIFI
      if (wifi_mode == WR_WIFI_AP)       wifi_str = "WiFi:AP";
      else if (wifi_mode == WR_WIFI_STA) wifi_str = "WiFi:STA";
    #endif

    const char* labels[CUSTOM_MENU_ITEMS] = {
      slp_str,
      bt_str,
      "BT Pair",
      wifi_str,
      "Exit"
    };

    for (uint8_t i = 0; i < CUSTOM_MENU_ITEMS; i++) {
      int y = 20 + i * 18;
      if (i == custom_menu_index) {
        display.fillRect(0, y - 3, 64, 14, SSD1306_WHITE);
        display.setTextColor(SSD1306_BLACK);
      } else {
        display.setTextColor(SSD1306_WHITE);
      }
      display.setCursor(2, y);
      display.print(i == custom_menu_index ? ">" : " ");
      display.print(labels[i]);
    }

    // Footer hint
    display.setTextColor(SSD1306_WHITE);
    display.drawFastHLine(0, 112, 64, SSD1306_WHITE);
    display.setCursor(2, 117);
    display.print("K:v  L:OK");

    display.display();
  }

  void custom_menu_execute() {
    custom_menu_last_activity = millis();
    switch (custom_menu_index) {
      case 0: // Cycle display sleep timeout: 10s -> 30s -> 60s -> 120s -> AUS (0) -> 10s
        {
          uint8_t next_secs = 10;
          if (!display_blanking_enabled) {
            next_secs = 10;
          } else {
            uint32_t cur = display_blanking_timeout / 1000;
            if (cur < 30)       next_secs = 30;
            else if (cur < 60)  next_secs = 60;
            else if (cur < 120) next_secs = 120;
            else                next_secs = 0; // AUS (nie automatisch abschalten)
          }
          db_conf_save(next_secs);
          display_unblank(true);
        }
        break;

      case 1: // Toggle Bluetooth
        #if HAS_BLUETOOTH || HAS_BLE
          if (bt_state != BT_STATE_CONNECTED) {
            if (bt_state == BT_STATE_OFF) {
              bt_start();
              bt_conf_save(true);
            } else {
              bt_stop();
              bt_conf_save(false);
            }
          }
        #endif
        break;

      case 2: // BT Pairing
        custom_menu_close();
        #if HAS_BLUETOOTH || HAS_BLE
          if (bt_state != BT_STATE_CONNECTED) {
            if (bt_state == BT_STATE_OFF) {
              bt_start();
              bt_conf_save(true);
            }
            bt_enable_pairing();
          }
        #endif
        break;

      case 3: // Cycle WiFi: OFF -> AP -> STA -> OFF
        #if HAS_WIFI
          {
            uint8_t next_mode = WR_WIFI_OFF;
            if (wifi_mode == WR_WIFI_OFF)      next_mode = WR_WIFI_AP;
            else if (wifi_mode == WR_WIFI_AP)  next_mode = WR_WIFI_STA;
            else                               next_mode = WR_WIFI_OFF;
            wr_conf_save(next_mode);
            wifi_mode = next_mode;
            wifi_remote_init();
          }
        #endif
        break;

      case 4: // Exit
      default:
        custom_menu_close();
        break;
    }
  }

  // Returns true if the button event was handled by the custom menu
  bool custom_menu_handle_button(unsigned long duration) {
    if (!custom_menu_active) {
      if (duration > 700 && duration <= 5000) {
        custom_menu_open();
        return true;
      }
      return false;
    }

    // Menu is currently open
    custom_menu_last_activity = millis();
    display_unblank(true);

    if (duration > 700 && duration <= 5000) {
      custom_menu_execute();
    } else if (duration <= 700) {
      custom_menu_index = (custom_menu_index + 1) % CUSTOM_MENU_ITEMS;
    } else {
      custom_menu_close();
    }
    return true;
  }

#endif // MCU_VARIANT == MCU_ESP32 && HAS_DISPLAY
#endif // CUSTOM_MENU_H
