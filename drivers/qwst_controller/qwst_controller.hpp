#pragma once
#include "pimoroni_i2c.hpp"

#include <array>
#include <unordered_map>
#include <algorithm>
#include "pico/stdlib.h"
#include "pico/binary_info.h"
#include <cstdint>
#include <stdexcept>

namespace pimoroni
{
	static const uint8_t NUM_LEDS = 4;
	static const uint8_t NUM_BUTTONS = 8;

	static const uint8_t DEFAULT_ADDRESS = 0x21;
	static const uint8_t ALT_ADDRESS_1 = 0x23;
	static const uint8_t ALT_ADDRESS_2 = 0x25;
	static const uint8_t ALT_ADDRESS_3 = 0x27;
	static const uint8_t ADDRESSES[4] = {DEFAULT_ADDRESS, ALT_ADDRESS_1, ALT_ADDRESS_2, ALT_ADDRESS_3};

	class QWSTController {
		private:
			i2c_inst_t* i2c;
			uint8_t sda;
			uint8_t scl;
			uint8_t address;

			std::unordered_map<char, bool> buttonStates;
			uint8_t ledStates;

		public:
			const uint8_t INPUT_PORT0 = 0x00;
			const uint8_t INPUT_PORT1 = 0x01;
			const uint8_t OUTPUT_PORT0 = 0x02;
			const uint8_t OUTPUT_PORT1 = 0x03;
			const uint8_t POLARITY_PORT0 = 0x04;
			const uint8_t POLARITY_PORT1 = 0x05;
			const uint8_t CONFIG_PORT0 = 0x06;
			const uint8_t CONFIG_PORT1 = 0x07;

			std::unordered_map<char, uint8_t> ButtonMappings = {
				{'A', 0xE},
				{'B', 0xC},
				{'X', 0xF},
				{'Y', 0xD},
				{'U', 0x1},
				{'D', 0x4},
				{'L', 0x2},
				{'R', 0x3},
				{'+', 0xB},
				{'-', 0x5}
			};

			uint8_t LedMappings[4] = {0x6, 0x7, 0x9, 0xA};

			QWSTController(i2c_inst_t* i2c, const uint8_t sda, const uint8_t scl, uint8_t address = DEFAULT_ADDRESS, bool show_address = true) {
				i2c_init(i2c, 100 * 1000);
				gpio_set_function(sda, GPIO_FUNC_I2C);
				gpio_set_function(scl, GPIO_FUNC_I2C);
				gpio_pull_up(sda);
				gpio_pull_up(scl);
				bi_decl(bi_2pins_with_func(sda, scl, GPIO_FUNC_I2C));

				this->i2c = i2c;
				this->sda = sda,
				this->scl = scl;
				this->address = address;

				reg_write_uint16(this->i2c, this->address, CONFIG_PORT0, 0b11111001'00111111);
				reg_write_uint16(this->i2c, this->address, POLARITY_PORT0, 0b11111000'00111111);
				reg_write_uint16(this->i2c, this->address, OUTPUT_PORT0, 0b00000110'11000000);

				buttonStates = { };
				for (const auto& [key, _] : ButtonMappings) {
					buttonStates[key] = false;
				}

				ledStates = 0b0000;
				if (show_address) {
					set_leds(address_code());				
				}
			}

			uint8_t address_code();
			std::unordered_map<char, bool> read_buttons();
			void set_leds(uint8_t states);
			void set_led(uint8_t led, bool state);
			void clear_leds();
			bool connected();
			void dispose();

		private:
			void update_leds();
			bool get_bit(uint16_t num, uint8_t bit_pos);
			uint8_t change_bit(uint8_t num, uint8_t bit_pos, bool state);
			void reg_write_uint16(i2c_inst_t* i2c, uint8_t address, uint8_t reg, uint16_t value);
			uint16_t reg_read_uint16(i2c_inst_t* i2c, uint8_t address, uint8_t reg);
	};
} // namespace pimoroni
