// CustomMenu.h — On-device OLED menu for Heltec LoRa32 V4 (Portrait 64x128)
// Kept in a separate header so upstream RNode_Firmware updates rebase cleanly.

#ifndef CUSTOM_MENU_H
#define CUSTOM_MENU_H

#if MCU_VARIANT == MCU_ESP32 && HAS_DISPLAY

  #define CUSTOM_MENU_TIMEOUT_MS 15000

  enum CustomMenuPage : uint8_t {
    MENU_PAGE_MAIN = 0,
    MENU_PAGE_BT   = 1,
    MENU_PAGE_WIFI = 2,
    MENU_PAGE_DISP = 3
  };

  bool custom_menu_active = false;
  CustomMenuPage custom_menu_page = MENU_PAGE_MAIN;
  uint8_t custom_menu_index = 0;
  unsigned long custom_menu_last_activity = 0;

  const uint8_t disp_submenu_values[5] = { 10, 30, 60, 120, 0 };

  uint8_t custom_menu_item_count() {
    switch (custom_menu_page) {
      case MENU_PAGE_MAIN: return 4;
      case MENU_PAGE_BT:   return 4;
      case MENU_PAGE_WIFI: return 4;
      case MENU_PAGE_DISP: return 6;
      default:             return 4;
    }
  }

  void custom_menu_open() {
    custom_menu_active = true;
    custom_menu_page = MENU_PAGE_MAIN;
    custom_menu_index = 0;
    custom_menu_last_activity = millis();
    display_unblank(true);
  }

  void custom_menu_close() {
    custom_menu_active = false;
    custom_menu_page = MENU_PAGE_MAIN;
    custom_menu_index = 0;
    last_disp_update = 0;
  }

  void custom_menu_open_page(CustomMenuPage page) {
    custom_menu_page = page;
    custom_menu_index = 0;
    if (page == MENU_PAGE_DISP) {
      if (!display_blanking_enabled) {
        custom_menu_index = 4; // AlwaysOn
      } else {
        uint32_t cur = display_blanking_timeout / 1000;
        for (uint8_t i = 0; i < 4; i++) {
          if (cur == disp_submenu_values[i]) {
            custom_menu_index = i;
            break;
          }
        }
      }
    }
    custom_menu_last_activity = millis();
  }

  void custom_menu_draw_header(const char* title) {
    display.fillRect(0, 0, 64, 14, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    int len = strlen(title);
    int x = (64 - len * 6) / 2;
    if (x < 2) x = 2;
    display.setCursor(x, 3);
    display.print(title);
    display.setTextColor(SSD1306_WHITE);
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

    if (custom_menu_page == MENU_PAGE_MAIN) {
      custom_menu_draw_header("MENU");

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

      char disp_str[12];
      if (!display_blanking_enabled) {
        snprintf(disp_str, sizeof(disp_str), "Disp:ON");
      } else {
        uint32_t secs = display_blanking_timeout / 1000;
        snprintf(disp_str, sizeof(disp_str), "Disp:%lus", (unsigned long)secs);
      }

      const char* labels[4] = { bt_str, wifi_str, disp_str, "Exit" };
      for (uint8_t i = 0; i < 4; i++) {
        int y = 22 + i * 20;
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

    } else if (custom_menu_page == MENU_PAGE_BT) {
      custom_menu_draw_header("BLUETOOTH");

      bool bt_on = false;
      #if HAS_BLUETOOTH || HAS_BLE
        bt_on = (bt_state != BT_STATE_OFF);
      #endif

      const char* labels[4] = { "Enable", "Disable", "Pairing", "Back" };
      for (uint8_t i = 0; i < 4; i++) {
        int y = 22 + i * 20;
        if (i == custom_menu_index) {
          display.fillRect(0, y - 3, 64, 14, SSD1306_WHITE);
          display.setTextColor(SSD1306_BLACK);
        } else {
          display.setTextColor(SSD1306_WHITE);
        }
        display.setCursor(2, y);
        display.print(i == custom_menu_index ? ">" : " ");
        display.print(labels[i]);
        if ((i == 0 && bt_on) || (i == 1 && !bt_on)) {
          display.setCursor(56, y);
          display.print("*");
        }
      }

    } else if (custom_menu_page == MENU_PAGE_WIFI) {
      custom_menu_draw_header("WIFI");

      const char* labels[4] = { "Off", "AP Mode", "STA Mode", "Back" };
      for (uint8_t i = 0; i < 4; i++) {
        int y = 22 + i * 20;
        if (i == custom_menu_index) {
          display.fillRect(0, y - 3, 64, 14, SSD1306_WHITE);
          display.setTextColor(SSD1306_BLACK);
        } else {
          display.setTextColor(SSD1306_WHITE);
        }
        display.setCursor(2, y);
        display.print(i == custom_menu_index ? ">" : " ");
        display.print(labels[i]);
        #if HAS_WIFI
          bool active = (i == 0 && wifi_mode == WR_WIFI_OFF) ||
                        (i == 1 && wifi_mode == WR_WIFI_AP)  ||
                        (i == 2 && wifi_mode == WR_WIFI_STA);
          if (active) {
            display.setCursor(56, y);
            display.print("*");
          }
        #endif
      }

    } else if (custom_menu_page == MENU_PAGE_DISP) {
      custom_menu_draw_header("DISPLAY");

      const char* labels[6] = { "10s", "30s", "60s", "120s", "AlwaysOn", "Back" };
      for (uint8_t i = 0; i < 6; i++) {
        int y = 18 + i * 15;
        if (i == custom_menu_index) {
          display.fillRect(0, y - 2, 64, 12, SSD1306_WHITE);
          display.setTextColor(SSD1306_BLACK);
        } else {
          display.setTextColor(SSD1306_WHITE);
        }
        display.setCursor(2, y);
        display.print(i == custom_menu_index ? ">" : " ");
        display.print(labels[i]);
        bool active = (i < 4 && display_blanking_enabled && (display_blanking_timeout / 1000) == disp_submenu_values[i]) ||
                      (i == 4 && !display_blanking_enabled);
        if (active) {
          display.setCursor(56, y);
          display.print("*");
        }
      }
    }

    // Footer hint
    display.setTextColor(SSD1306_WHITE);
    display.drawFastHLine(0, 112, 64, SSD1306_WHITE);
    display.setCursor(2, 117);
    display.print("S:v  L:OK");

    display.display();
  }

  void custom_menu_execute() {
    custom_menu_last_activity = millis();

    if (custom_menu_page == MENU_PAGE_MAIN) {
      switch (custom_menu_index) {
        case 0: custom_menu_open_page(MENU_PAGE_BT);   break;
        case 1: custom_menu_open_page(MENU_PAGE_WIFI); break;
        case 2: custom_menu_open_page(MENU_PAGE_DISP); break;
        default: custom_menu_close(); break;
      }

    } else if (custom_menu_page == MENU_PAGE_BT) {
      #if HAS_BLUETOOTH || HAS_BLE
        if (custom_menu_index == 0) { // Enable
          if (bt_state == BT_STATE_OFF) {
            bt_start();
            bt_conf_save(true);
          }
          custom_menu_open_page(MENU_PAGE_MAIN);
        } else if (custom_menu_index == 1) { // Disable
          if (bt_state != BT_STATE_OFF && bt_state != BT_STATE_CONNECTED) {
            bt_stop();
            bt_conf_save(false);
          }
          custom_menu_open_page(MENU_PAGE_MAIN);
        } else if (custom_menu_index == 2) { // Pairing
          custom_menu_close();
          if (bt_state != BT_STATE_CONNECTED) {
            if (bt_state == BT_STATE_OFF) {
              bt_start();
              bt_conf_save(true);
            }
            bt_enable_pairing();
          }
        } else {
          custom_menu_open_page(MENU_PAGE_MAIN);
        }
      #else
        custom_menu_open_page(MENU_PAGE_MAIN);
      #endif

    } else if (custom_menu_page == MENU_PAGE_WIFI) {
      #if HAS_WIFI
        if (custom_menu_index < 3) {
          uint8_t next_mode = WR_WIFI_OFF;
          if (custom_menu_index == 1)      next_mode = WR_WIFI_AP;
          else if (custom_menu_index == 2) next_mode = WR_WIFI_STA;
          wr_conf_save(next_mode);
          wifi_mode = next_mode;
          wifi_remote_init();
        }
      #endif
      custom_menu_open_page(MENU_PAGE_MAIN);

    } else if (custom_menu_page == MENU_PAGE_DISP) {
      if (custom_menu_index < 5) {
        db_conf_save(disp_submenu_values[custom_menu_index]);
        display_unblank(true);
      }
      custom_menu_open_page(MENU_PAGE_MAIN);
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
      custom_menu_index = (custom_menu_index + 1) % custom_menu_item_count();
    } else {
      custom_menu_close();
    }
    return true;
  }

#endif // MCU_VARIANT == MCU_ESP32 && HAS_DISPLAY
#endif // CUSTOM_MENU_H
