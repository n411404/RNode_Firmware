// CustomMenu.h — On-device OLED menu for Heltec LoRa32 V4 (Meshtastic-style)
// Kept in a separate header so upstream RNode_Firmware updates rebase cleanly.

#ifndef CUSTOM_MENU_H
#define CUSTOM_MENU_H

#if MCU_VARIANT == MCU_ESP32 && HAS_DISPLAY

  #define CUSTOM_MENU_TIMEOUT_MS 15000
  #define CUSTOM_MENU_ITEMS      5

  bool custom_menu_active = false;
  uint8_t custom_menu_index = 0;
  uint8_t custom_menu_prev_rot = 3;
  unsigned long custom_menu_last_activity = 0;

  void custom_menu_open() {
    custom_menu_prev_rot = display.getRotation();
    display.setRotation(0); // Landscape (128x64) for full menu width
    custom_menu_active = true;
    custom_menu_index = 0;
    custom_menu_last_activity = millis();
    display_unblank(true);
  }

  void custom_menu_close() {
    custom_menu_active = false;
    display.setRotation(custom_menu_prev_rot);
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

    // Header bar
    display.fillRect(0, 0, 128, 11, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(4, 2);
    display.print("RNODE MENU");
    display.setTextColor(SSD1306_WHITE);

    const char* bt_str = "BT: OFF";
    #if HAS_BLUETOOTH || HAS_BLE
      if (bt_state == BT_STATE_CONNECTED) bt_str = "BT: CONN";
      else if (bt_state != BT_STATE_OFF)  bt_str = "BT: ON";
    #endif

    const char* wifi_str = "WiFi: OFF";
    #if HAS_WIFI
      if (wifi_mode == WR_WIFI_AP)       wifi_str = "WiFi: AP";
      else if (wifi_mode == WR_WIFI_STA) wifi_str = "WiFi: STA";
    #endif

    const char* labels[CUSTOM_MENU_ITEMS] = {
      "Deep Sleep",
      bt_str,
      "BT Pairing",
      wifi_str,
      "Exit Menu"
    };

    for (uint8_t i = 0; i < CUSTOM_MENU_ITEMS; i++) {
      int y = 13 + i * 10;
      if (i == custom_menu_index) {
        display.fillRect(0, y - 1, 128, 10, SSD1306_WHITE);
        display.setTextColor(SSD1306_BLACK);
      } else {
        display.setTextColor(SSD1306_WHITE);
      }
      display.setCursor(4, y);
      display.print(i == custom_menu_index ? "> " : "  ");
      display.print(labels[i]);
    }

    display.display();
  }

  void custom_menu_execute() {
    custom_menu_last_activity = millis();
    switch (custom_menu_index) {
      case 0: // Deep Sleep
        custom_menu_close();
        #if HAS_SLEEP
          sleep_now();
        #endif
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
