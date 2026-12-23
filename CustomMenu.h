// CustomMenu.h — On-device OLED menu for Heltec LoRa32 V4 (Portrait 64x128)
// Kept in a separate header so upstream RNode_Firmware updates rebase cleanly.

#ifndef CUSTOM_MENU_H
#define CUSTOM_MENU_H

#if MCU_VARIANT == MCU_ESP32 && HAS_DISPLAY

  #define CUSTOM_MENU_TIMEOUT_MS 15000
  #define CUSTOM_MENU_ITEMS      5
  #define SLEEP_SUBMENU_ITEMS    6

  bool custom_menu_active = false;
  bool custom_menu_sleep_sub = false;
  uint8_t custom_menu_index = 0;
  uint8_t custom_menu_sleep_index = 0;
  unsigned long custom_menu_last_activity = 0;

  const uint8_t sleep_submenu_values[5] = { 10, 30, 60, 120, 0 };

  void custom_menu_open() {
    custom_menu_active = true;
    custom_menu_sleep_sub = false;
    custom_menu_index = 0;
    custom_menu_last_activity = millis();
    display_unblank(true);
  }

  void custom_menu_open_sleep_sub() {
    custom_menu_sleep_sub = true;
    custom_menu_sleep_index = 0;
    if (!display_blanking_enabled) {
      custom_menu_sleep_index = 4; // AUS
    } else {
      uint32_t cur = display_blanking_timeout / 1000;
      for (uint8_t i = 0; i < 4; i++) {
        if (cur == sleep_submenu_values[i]) {
          custom_menu_sleep_index = i;
          break;
        }
      }
    }
    custom_menu_last_activity = millis();
  }

  void custom_menu_close() {
    custom_menu_active = false;
    custom_menu_sleep_sub = false;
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

    if (custom_menu_sleep_sub) {
      // Submenu header (Portrait: 64x128)
      display.fillRect(0, 0, 64, 14, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
      display.setCursor(16, 3);
      display.print("SLEEP");
      display.setTextColor(SSD1306_WHITE);

      const char* sub_labels[SLEEP_SUBMENU_ITEMS] = {
        "10s",
        "30s",
        "60s",
        "120s",
        "AUS",
        "Back"
      };

      for (uint8_t i = 0; i < SLEEP_SUBMENU_ITEMS; i++) {
        int y = 18 + i * 15;
        if (i == custom_menu_sleep_index) {
          display.fillRect(0, y - 2, 64, 12, SSD1306_WHITE);
          display.setTextColor(SSD1306_BLACK);
        } else {
          display.setTextColor(SSD1306_WHITE);
        }
        display.setCursor(2, y);
        display.print(i == custom_menu_sleep_index ? ">" : " ");
        display.print(sub_labels[i]);

        // Mark currently active setting with '*'
        bool is_active = false;
        if (i < 4 && display_blanking_enabled && (display_blanking_timeout / 1000) == sleep_submenu_values[i]) {
          is_active = true;
        } else if (i == 4 && !display_blanking_enabled) {
          is_active = true;
        }
        if (is_active) {
          display.setCursor(54, y);
          display.print("*");
        }
      }
    } else {
      // Main menu header (Portrait: 64x128)
      display.fillRect(0, 0, 64, 14, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
      display.setCursor(20, 3);
      display.print("MENU");
      display.setTextColor(SSD1306_WHITE);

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
    if (custom_menu_sleep_sub) {
      if (custom_menu_sleep_index < 5) {
        db_conf_save(sleep_submenu_values[custom_menu_sleep_index]);
        display_unblank(true);
      }
      custom_menu_sleep_sub = false;
      return;
    }

    switch (custom_menu_index) {
      case 0: // Open Display Sleep submenu
        custom_menu_open_sleep_sub();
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
      if (custom_menu_sleep_sub) {
        custom_menu_sleep_index = (custom_menu_sleep_index + 1) % SLEEP_SUBMENU_ITEMS;
      } else {
        custom_menu_index = (custom_menu_index + 1) % CUSTOM_MENU_ITEMS;
      }
    } else {
      custom_menu_close();
    }
    return true;
  }

#endif // MCU_VARIANT == MCU_ESP32 && HAS_DISPLAY
#endif // CUSTOM_MENU_H
