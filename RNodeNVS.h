// RNodeNVS.h — Isolated raw flash-backed EEPROM on dedicated "rnode_nvs" partition
// Prevents Meshtastic NVS writes/erases on the default "nvs" partition from wiping RNode EEPROM.
// Uses smart NOR-flash write: programs 1->0 transitions in-place without erasing the sector,
// and only erases+rewrites the 4KB sector when a 0->1 transition is needed.
#ifndef RNODE_NVS_H
#define RNODE_NVS_H

#include <Arduino.h>
#include <esp_partition.h>

class RNodeEEPROMClass {
public:
  RNodeEEPROMClass() : _part(nullptr), _data(nullptr), _flash(nullptr), _size(0), _dirty(false), _inited(false) {}

  bool begin(size_t size) {
    if (!size) return false;
    if (_data)  { free(_data);  _data = nullptr; }
    if (_flash) { free(_flash); _flash = nullptr; }

    _part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "rnode_nvs");
    if (!_part || _part->size < size) {
      return false;
    }

    _data  = (uint8_t*)malloc(size);
    _flash = (uint8_t*)malloc(size);
    if (!_data || !_flash) {
      if (_data)  { free(_data);  _data = nullptr; }
      if (_flash) { free(_flash); _flash = nullptr; }
      return false;
    }

    memset(_data, 0xFF, size);
    const void* mapped = nullptr;
    spi_flash_mmap_handle_t map_handle;
    if (esp_partition_mmap(_part, 0, size, SPI_FLASH_MMAP_DATA, &mapped, &map_handle) != ESP_OK) {
      free(_data);  _data = nullptr;
      free(_flash); _flash = nullptr;
      return false;
    }
    memcpy(_data, mapped, size);
    spi_flash_munmap(map_handle);
    memcpy(_flash, _data, size);

    _size = size;
    _dirty = false;
    _inited = true;
    return true;
  }

  uint8_t read(int address) {
    if (!_inited || !_data || address < 0 || (size_t)address >= _size) return 0xFF;
    return _data[address];
  }

  void write(int address, uint8_t value) {
    if (!_inited || !_data || address < 0 || (size_t)address >= _size) return;
    if (_data[address] != value) {
      _data[address] = value;
      _dirty = true;
    }
  }

  void update(int address, uint8_t value) {
    write(address, value);
  }

  bool commit() {
    if (!_inited || !_data || !_flash || !_part) return false;
    if (!_dirty) return true;

    bool needs_erase = false;
    for (size_t i = 0; i < _size; i++) {
      if ((_flash[i] & _data[i]) != _data[i]) {
        needs_erase = true;
        break;
      }
    }

    if (!needs_erase) {
      // Fast path: only program changed bytes (1->0 bit transitions, no sector erase!)
      size_t i = 0;
      while (i < _size) {
        if (_flash[i] != _data[i]) {
          size_t start = i;
          while (i < _size && _flash[i] != _data[i]) i++;
          if (esp_partition_write(_part, start, _data + start, i - start) != ESP_OK) {
            return false;
          }
          memcpy(_flash + start, _data + start, i - start);
        } else {
          i++;
        }
      }
      _dirty = false;
      return true;
    }

    // Slow path: 0->1 transition requires sector erase + full rewrite
    size_t erase_size = (_size + 4095) & ~((size_t)4095);
    if (esp_partition_erase_range(_part, 0, erase_size) != ESP_OK) {
      return false;
    }
    if (esp_partition_write(_part, 0, _data, _size) != ESP_OK) {
      return false;
    }
    memcpy(_flash, _data, _size);
    _dirty = false;
    return true;
  }

  void end() {
    if (_inited) {
      commit();
      _inited = false;
    }
    if (_data)  { free(_data);  _data = nullptr; }
    if (_flash) { free(_flash); _flash = nullptr; }
    _size = 0;
  }

private:
  const esp_partition_t* _part;
  uint8_t*               _data;
  uint8_t*               _flash;
  size_t                 _size;
  bool                   _dirty;
  bool                   _inited;
};

static RNodeEEPROMClass RNodeEEPROM;
#define EEPROM RNodeEEPROM

#endif // RNODE_NVS_H
