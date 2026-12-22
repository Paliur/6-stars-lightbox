// Six Stars Lightbox
// Copyright 2026 Paliur (https://paliur.com)
// Licensed under the PolyForm Noncommercial License 1.0.0: https://polyformproject.org/licenses/noncommercial/1.0.0

#pragma once
#include <Arduino.h>
#include <driver/spi_master.h>
#include <esp_heap_caps.h>

// SK6812 RGBW driver using the SPI peripheral with DMA. Each data bit is sent as 4 SPI bits at 3.2 MHz
// (1000 for a 0, 1100 for a 1, 1.25 us per bit). The DMA streams the whole frame on its own, so Wi-Fi
// interrupts cannot stretch the timing the way they do with the RMT driver on the single-core ESP32-C3.
class SpiLedStrip {
public:
  bool begin(uint8_t pin, uint16_t numLeds) {
    numLeds_ = numLeds;
    length_ = RESET_BYTES + numLeds * BYTES_PER_LED + RESET_BYTES;
    buffer_ = static_cast<uint8_t *>(heap_caps_calloc(length_, 1, MALLOC_CAP_DMA));
    if (!buffer_) return false;

    spi_bus_config_t bus = {};
    bus.mosi_io_num = pin;
    bus.miso_io_num = -1;
    bus.sclk_io_num = -1;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = length_;
    if (spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) return false;

    spi_device_interface_config_t device = {};
    device.clock_speed_hz = 3200000;
    device.mode = 0;
    device.spics_io_num = -1;
    device.queue_size = 1;
    return spi_bus_add_device(SPI2_HOST, &device, &device_) == ESP_OK;
  }

  void setPixel(uint16_t index, uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
    if (index >= numLeds_) return;
    uint8_t *out = buffer_ + RESET_BYTES + index * BYTES_PER_LED;
    const uint8_t channels[4] = {g, r, b, w};  // SK6812 RGBW order
    for (uint8_t value : channels) {
      for (int bit = 7; bit >= 0; bit -= 2) {
        uint8_t high = (value >> bit) & 1 ? 0xC : 0x8;
        uint8_t low = (value >> (bit - 1)) & 1 ? 0xC : 0x8;
        *out++ = (high << 4) | low;
      }
    }
  }

  void show() {
    spi_transaction_t transaction = {};
    transaction.length = length_ * 8;
    transaction.tx_buffer = buffer_;
    spi_device_transmit(device_, &transaction);
  }

private:
  static constexpr size_t BYTES_PER_LED = 16;  // 4 channels x 8 bits x 4 SPI bits
  static constexpr size_t RESET_BYTES = 40;    // 100 us low, longer than the 80 us latch time

  uint16_t numLeds_ = 0;
  size_t length_ = 0;
  uint8_t *buffer_ = nullptr;
  spi_device_handle_t device_ = nullptr;
};
