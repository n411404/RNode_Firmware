// CustomMenu.h — On-device OLED screens & menu for Heltec LoRa32 V4 (Portrait 64x128)
// Kept in a separate header so upstream RNode_Firmware updates rebase cleanly.

#ifndef CUSTOM_MENU_H
#define CUSTOM_MENU_H

#if MCU_VARIANT == MCU_ESP32 && HAS_DISPLAY

  #define CUSTOM_MENU_TIMEOUT_MS 15000
  #define CUSTOM_SCREEN_COUNT    4

  // Screens cycled by short press:
  // 0 = Standard RNode home screen
  // 1 = NomadNet / Sideband feed (updated via custom KISS command 0x5A)
  // 2 = Radio / LoRa details
  // 3 = System / Battery / Network
  uint8_t custom_screen = 0;

  // NomadNet / Sideband feed state (received via KISS 0x5A: "unread|peers|sender|preview\n")
  bool custom_feed_has_data = false;
  char custom_feed_unread[8]   = "0";
  char custom_feed_peers[8]    = "0";
  char custom_feed_sender[16]  = "-";
  char custom_feed_preview[48] = "";

  void custom_feed_update(const uint8_t* data, size_t len) {
    if (!data || len == 0) return;
    char buf[96];
    size_t n = len < sizeof(buf) - 1 ? len : sizeof(buf) - 1;
    memcpy(buf, data, n);
    buf[n] = '\0';

    char* p1 = strchr(buf, '|');
    if (!p1) return;
    *p1++ = '\0';
    char* p2 = strchr(p1, '|');
    if (!p2) return;
    *p2++ = '\0';
    char* p3 = strchr(p2, '|');
    if (!p3) return;
    *p3++ = '\0';

    strncpy(custom_feed_unread,  buf, sizeof(custom_feed_unread) - 1);
    strncpy(custom_feed_peers,   p1,  sizeof(custom_feed_peers) - 1);
    strncpy(custom_feed_sender,  p2,  sizeof(custom_feed_sender) - 1);
    strncpy(custom_feed_preview, p3,  sizeof(custom_feed_preview) - 1);
    custom_feed_unread[sizeof(custom_feed_unread) - 1]   = '\0';
    custom_feed_peers[sizeof(custom_feed_peers) - 1]     = '\0';
    custom_feed_sender[sizeof(custom_feed_sender) - 1]   = '\0';
    custom_feed_preview[sizeof(custom_feed_preview) - 1] = '\0';
    custom_feed_has_data = true;
    last_disp_update = 0;
  }

  enum CustomMenuPage : uint8_t {
    MENU_PAGE_MAIN      = 0,
    MENU_PAGE_BT        = 1,
    MENU_PAGE_WIFI      = 2,
    MENU_PAGE_DISP      = 3,
    MENU_PAGE_BT_INFO   = 4,
    MENU_PAGE_WIFI_INFO = 5
  };

  bool custom_menu_active = false;
  CustomMenuPage custom_menu_page = MENU_PAGE_MAIN;
  uint8_t custom_menu_index = 0;
  unsigned long custom_menu_last_activity = 0;

  const uint8_t disp_submenu_values[5] = { 10, 30, 60, 120, 0 };

  uint8_t custom_menu_item_count() {
    switch (custom_menu_page) {
      case MENU_PAGE_MAIN: return 6;
      case MENU_PAGE_BT:   return 5;
      case MENU_PAGE_WIFI: return 5;
      case MENU_PAGE_DISP: return 6;
      default:             return 1;
    }
  }

  void custom_menu_open() {
    custom_menu_active = true;
    custom_menu_page = MENU_PAGE_MAIN;
    custom_menu_index = 0;
    custom_menu_last_activity = millis();
    last_disp_update = 0;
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
    last_disp_update = 0;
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

  void custom_screen_draw_footer(uint8_t idx) {
    display.setTextColor(SSD1306_WHITE);
    display.drawFastHLine(0, 114, 64, SSD1306_WHITE);
    for (uint8_t i = 0; i < CUSTOM_SCREEN_COUNT; i++) {
      int cx = 14 + i * 12;
      if (i == idx) {
        display.fillCircle(cx, 121, 2, SSD1306_WHITE);
      } else {
        display.drawCircle(cx, 121, 2, SSD1306_WHITE);
      }
    }
  }

  void custom_screen_render() {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    if (custom_screen == 1) {
      // Screen 2: NomadNet / Sideband Feed
      custom_menu_draw_header("NOMADNET");
      if (!custom_feed_has_data) {
        display.setCursor(2, 24);
        display.print("Sideband");
        display.setCursor(2, 34);
        display.print("Feed");
        display.drawFastHLine(2, 48, 60, SSD1306_WHITE);
        display.setCursor(2, 56);
        display.print("Waiting");
        display.setCursor(2, 66);
        display.print("for app");
        display.setCursor(2, 76);
        display.print("data...");
      } else {
        display.setCursor(2, 18);
        display.print("Msg: ");
        display.print(custom_feed_unread);

        display.setCursor(2, 28);
        display.print("Peers: ");
        display.print(custom_feed_peers);

        display.drawFastHLine(2, 40, 60, SSD1306_WHITE);

        display.setCursor(2, 46);
        display.print("From:");
        display.setCursor(2, 56);
        char s_line[11];
        strncpy(s_line, custom_feed_sender, 10);
        s_line[10] = '\0';
        display.print(s_line);

        // Print up to 3 wrapped lines (10 chars each) of message preview
        size_t plen = strlen(custom_feed_preview);
        for (uint8_t row = 0; row < 3; row++) {
          size_t off = row * 10;
          if (off >= plen) break;
          char line[11];
          strncpy(line, custom_feed_preview + off, 10);
          line[10] = '\0';
          display.setCursor(2, 72 + row * 11);
          display.print(line);
        }
      }
      custom_screen_draw_footer(1);

    } else if (custom_screen == 2) {
      // Screen 3: Radio / LoRa Stats
      custom_menu_draw_header("RADIO");

      display.setCursor(2, 18);
      if (lora_freq > 0) {
        display.printf("%.2fMHz", lora_freq / 1000000.0f);
      } else {
        display.print("Freq: -");
      }

      display.setCursor(2, 30);
      if (lora_bw > 0) {
        display.printf("BW:%.0fk", lora_bw / 1000.0f);
      } else {
        display.print("BW: -");
      }

      display.setCursor(2, 42);
      if (lora_sf > 0) {
        display.printf("SF%d CR4/%d", lora_sf, lora_cr);
      } else {
        display.print("SF:- CR:-");
      }

      display.setCursor(2, 54);
      if (lora_txp != 0xFF) {
        display.printf("TX:%d dBm", lora_txp);
      } else {
        display.print("TX: -");
      }

      display.drawFastHLine(2, 66, 60, SSD1306_WHITE);

      display.setCursor(2, 72);
      if (last_rssi > -290) {
        display.printf("RSSI:%d", last_rssi);
      } else {
        display.print("RSSI: -");
      }

      display.setCursor(2, 84);
      if (last_rssi > -290) {
        float snr = ((signed char)last_snr_raw) * 0.25f;
        display.printf("SNR:%.1f", snr);
      } else {
        display.print("SNR: -");
      }

      display.setCursor(2, 96);
      display.printf("Air:%.1f%%", airtime * 100.0f);

      custom_screen_draw_footer(2);

    } else if (custom_screen == 3) {
      // Screen 4: System / Battery / Network
      custom_menu_draw_header("SYSTEM");

      display.setCursor(2, 18);
      #if HAS_PMU || HAS_BATTERY
        display.printf("Bat:%.0f%%", battery_percent);
        display.setCursor(2, 28);
        display.printf("    %.2fV", battery_voltage);
      #else
        display.print("Bat: USB");
      #endif

      display.setCursor(2, 42);
      #if HAS_BLUETOOTH || HAS_BLE
        if (bt_state == BT_STATE_CONNECTED) display.print("BT: CONN");
        else if (bt_state != BT_STATE_OFF)  display.print("BT: ON");
        else                                display.print("BT: OFF");
      #else
        display.print("BT: N/A");
      #endif

      display.setCursor(2, 54);
      #if HAS_WIFI
        if (wifi_mode == WR_WIFI_AP)       display.print("WiFi: AP");
        else if (wifi_mode == WR_WIFI_STA) display.print("WiFi: STA");
        else                               display.print("WiFi: OFF");
      #else
        display.print("WiFi: N/A");
      #endif

      display.setCursor(2, 66);
      #if HAS_WIFI
        if (wifi_mode != WR_WIFI_OFF && wifi_initialized) {
          display.print(wr_device_ip.toString());
        } else {
          display.print("IP: -");
        }
      #endif

      display.drawFastHLine(2, 80, 60, SSD1306_WHITE);

      unsigned long up_min = millis() / 60000UL;
      unsigned long up_hr  = up_min / 60UL;
      up_min %= 60UL;
      display.setCursor(2, 88);
      display.printf("Up:%luh%02lum", up_hr, up_min);

      display.setCursor(2, 100);
      display.printf("FW:%d.%02d", MAJ_VERS, MIN_VERS);

      custom_screen_draw_footer(3);
    }

    display.display();
  }

  void custom_menu_render() {
    if (!custom_menu_active) {
      if (custom_screen > 0) {
        custom_screen_render();
      }
      return;
    }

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

      const char* labels[6] = { bt_str, wifi_str, disp_str, "Meshtastic", "Power Off", "Exit" };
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
      }

    } else if (custom_menu_page == MENU_PAGE_BT) {
      custom_menu_draw_header("BLUETOOTH");

      bool bt_on = false;
      #if HAS_BLUETOOTH || HAS_BLE
        bt_on = (bt_state != BT_STATE_OFF);
      #endif

      const char* labels[5] = { "Info", "Enable", "Disable", "Pairing", "Back" };
      for (uint8_t i = 0; i < 5; i++) {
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
        if ((i == 1 && bt_on) || (i == 2 && !bt_on)) {
          display.setCursor(56, y);
          display.print("*");
        }
      }

    } else if (custom_menu_page == MENU_PAGE_BT_INFO) {
      custom_menu_draw_header("BT INFO");

      const char* state_str = "OFF";
      #if HAS_BLUETOOTH || HAS_BLE
        if (bt_state == BT_STATE_CONNECTED)    state_str = "CONNECTED";
        else if (bt_state == BT_STATE_PAIRING) state_str = "PAIRING";
        else if (bt_state != BT_STATE_OFF)     state_str = "ON";
      #endif

      display.setCursor(2, 20);
      display.print("State:");
      display.setCursor(2, 30);
      display.print(state_str);

      display.setCursor(2, 48);
      display.print("Name:");
      display.setCursor(2, 58);
      #if HAS_BLUETOOTH || HAS_BLE
        display.print(bt_devname);
      #else
        display.print("-");
      #endif

    } else if (custom_menu_page == MENU_PAGE_WIFI) {
      custom_menu_draw_header("WIFI");

      const char* labels[5] = { "Info", "Off", "AP Mode", "STA Mode", "Back" };
      for (uint8_t i = 0; i < 5; i++) {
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
        #if HAS_WIFI
          bool active = (i == 1 && wifi_mode == WR_WIFI_OFF) ||
                        (i == 2 && wifi_mode == WR_WIFI_AP)  ||
                        (i == 3 && wifi_mode == WR_WIFI_STA);
          if (active) {
            display.setCursor(56, y);
            display.print("*");
          }
        #endif
      }

    } else if (custom_menu_page == MENU_PAGE_WIFI_INFO) {
      custom_menu_draw_header("WIFI INFO");

      #if HAS_WIFI
        const char* mode_str = "OFF";
        if (wifi_mode == WR_WIFI_AP)       mode_str = "AP";
        else if (wifi_mode == WR_WIFI_STA) mode_str = "STA";

        display.setCursor(2, 18);
        display.print("Mode: ");
        display.print(mode_str);

        display.setCursor(2, 32);
        display.print("SSID:");
        display.setCursor(2, 42);
        if (wr_ssid[0] != 0x00) {
          display.print(wr_ssid);
        } else if (wifi_mode == WR_WIFI_AP) {
          display.print(bt_devname);
        } else {
          display.print("-");
        }

        display.setCursor(2, 58);
        display.print("IP:");
        display.setCursor(2, 68);
        if (wifi_mode != WR_WIFI_OFF && wifi_initialized) {
          display.print(wr_device_ip.toString());
        } else {
          display.print("-");
        }

        display.setCursor(2, 86);
        display.print("Port:7633");
      #else
        display.setCursor(2, 24);
        display.print("No WiFi");
      #endif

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
    if (custom_menu_page == MENU_PAGE_BT_INFO || custom_menu_page == MENU_PAGE_WIFI_INFO) {
      display.print("Any: Back");
    } else {
      display.print("S:v  L:OK");
    }

    display.display();
  }

  void custom_menu_execute() {
    custom_menu_last_activity = millis();

    if (custom_menu_page == MENU_PAGE_MAIN) {
      switch (custom_menu_index) {
        case 0: custom_menu_open_page(MENU_PAGE_BT);   break;
        case 1: custom_menu_open_page(MENU_PAGE_WIFI); break;
        case 2: custom_menu_open_page(MENU_PAGE_DISP); break;
        case 3: {
          custom_menu_close();
          const esp_partition_t* mesh_part = esp_partition_find_first(
            ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, NULL
          );
          if (mesh_part != NULL && esp_ota_set_boot_partition(mesh_part) == ESP_OK) {
            display.clearDisplay();
            display.setTextSize(1);
            display.setTextColor(SSD1306_WHITE);
            custom_menu_draw_header("BOOTING");
            display.setCursor(2, 46);
            display.print("Meshtastic");
            display.setCursor(2, 60);
            display.print("Reboot...");
            display.display();
            delay(400);
            ESP.restart();
          }
          break;
        }
        case 4:
          custom_menu_close();
          #if HAS_SLEEP
            sleep_now();
          #endif
          break;
        default: custom_menu_close(); break;
      }

    } else if (custom_menu_page == MENU_PAGE_BT) {
      #if HAS_BLUETOOTH || HAS_BLE
        if (custom_menu_index == 0) { // Info
          custom_menu_open_page(MENU_PAGE_BT_INFO);
        } else if (custom_menu_index == 1) { // Enable
          if (bt_state == BT_STATE_OFF) {
            bt_start();
            bt_conf_save(true);
          }
          custom_menu_open_page(MENU_PAGE_MAIN);
        } else if (custom_menu_index == 2) { // Disable
          if (bt_state != BT_STATE_OFF && bt_state != BT_STATE_CONNECTED) {
            bt_stop();
            bt_conf_save(false);
          }
          custom_menu_open_page(MENU_PAGE_MAIN);
        } else if (custom_menu_index == 3) { // Pairing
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
      if (custom_menu_index == 0) { // Info
        custom_menu_open_page(MENU_PAGE_WIFI_INFO);
        return;
      }
      #if HAS_WIFI
        if (custom_menu_index >= 1 && custom_menu_index <= 3) {
          uint8_t next_mode = WR_WIFI_OFF;
          if (custom_menu_index == 2)      next_mode = WR_WIFI_AP;
          else if (custom_menu_index == 3) next_mode = WR_WIFI_STA;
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

  // Returns true if the button event was handled by the custom menu / screens
  bool custom_menu_handle_button(unsigned long duration) {
    if (!custom_menu_active) {
      if (duration <= 700) {
        // Short press: cycle status screens (Home -> NomadNet -> Radio -> System)
        custom_screen = (custom_screen + 1) % CUSTOM_SCREEN_COUNT;
        last_disp_update = 0;
        return true;
      }
      if (duration > 700 && duration <= 5000) {
        custom_menu_open();
        return true;
      }
      return false;
    }

    // Menu is currently open
    custom_menu_last_activity = millis();
    display_unblank(true);

    // Any press exits an Info screen back to its submenu
    if (custom_menu_page == MENU_PAGE_BT_INFO) {
      custom_menu_open_page(MENU_PAGE_BT);
      return true;
    }
    if (custom_menu_page == MENU_PAGE_WIFI_INFO) {
      custom_menu_open_page(MENU_PAGE_WIFI);
      return true;
    }

    if (duration > 700 && duration <= 5000) {
      custom_menu_execute();
    } else if (duration <= 700) {
      custom_menu_index = (custom_menu_index + 1) % custom_menu_item_count();
      last_disp_update = 0;
    } else {
      custom_menu_close();
    }
    return true;
  }

#endif // MCU_VARIANT == MCU_ESP32 && HAS_DISPLAY
#endif // CUSTOM_MENU_H
