#include "qwst_controller.hpp"
#include <cstdint>
#include <unordered_map>

namespace pimoroni {
	uint8_t QWSTController::address_code() {
		auto it = std::find(ADDRESSES, ADDRESSES + 4, address);

		return QWSTController::change_bit(0x0000, std::distance(ADDRESSES, it), true);
	}

	std::unordered_map<char, bool> QWSTController::read_buttons() {
		auto state = reg_read_uint16(this->i2c, address, INPUT_PORT0);
		for (const auto& [key, value] : ButtonMappings) {
			buttonStates[key] = get_bit(state, value);
		}
		return buttonStates;
	}

	void QWSTController::set_leds(uint8_t states) {
		ledStates = states;
		update_leds();
	}

	void QWSTController::set_led(uint8_t led, bool state) {
		if (led < 1 || led > NUM_LEDS) {
			return;
		}

		ledStates = change_bit(ledStates, led - 1, state);
		update_leds();
	}

	void QWSTController::clear_leds() {
		ledStates = 0b0000;
		update_leds();
	}

	bool QWSTController::connected() {
		auto previous = reg_read_uint16(this->i2c, this->address, OUTPUT_PORT0);
		reg_write_uint16(this->i2c, address, OUTPUT_PORT0, 0b1010);
		bool successful = reg_read_uint16(this->i2c, address, OUTPUT_PORT0) == 0b1010;
		reg_write_uint16(this->i2c, address, OUTPUT_PORT0, previous);
		
		return successful;
	}

	void QWSTController::update_leds() {
		uint8_t output = 0;
		for (int i = 0; i < NUM_LEDS; i++) {
			output = change_bit(output, LedMappings[i], !get_bit(ledStates, i));
		}
		reg_write_uint16(this->i2c, address, OUTPUT_PORT0, output);
	}

	bool QWSTController::get_bit(uint16_t num, uint8_t bit_pos) {
		return (num & (1 << bit_pos)) != 0;
	} 

	uint8_t QWSTController::change_bit(uint8_t num, uint8_t bit_pos, bool state) {
		return state ? (num | (1 << bit_pos)) : (num & ~(1 << bit_pos));
	}

	void QWSTController::dispose() {
		delete this->i2c;
	}

	void QWSTController::reg_write_uint16(i2c_inst_t* i2c, uint8_t address, uint8_t reg, uint16_t value) {
		uint8_t buffer[3] = {
            reg,
            (uint8_t)(value & 0xff),
            (uint8_t)((value >> 8) & 0xff)
        };
        i2c_write_blocking(i2c, address, buffer, 3, false);
	}

	uint16_t QWSTController::reg_read_uint16(i2c_inst_t* i2c, uint8_t address, uint8_t reg) {
		uint8_t value[2];
        i2c_write_blocking(i2c, address, &reg, 1, true);
        i2c_read_blocking(i2c, address, (uint8_t *)&value, sizeof(uint16_t), false);
        return (value[1] << 8) | value[0];
	}
}