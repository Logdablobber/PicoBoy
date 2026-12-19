#include "qwstcontroller.hpp"
#include <cstdint>

namespace pimoroni {
	uint32_t QWSTController::address_code() {
		auto it = std::find(ADDRESSES->begin(), ADDRESSES->end(), address);

		QWSTController::change_bit(0x0000, std::distance(ADDRESSES->begin(), it), true);
	}

	std::unordered_map<char, bool> QWSTController::read_buttons() {
		auto state = i2c->reg_read_uint16(address, INPUT_PORT0);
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

	void QWSTController::update_leds() {
		uint8_t output = 0;
		for (int i = 0; i < NUM_LEDS; i++) {
			output = change_bit(output, LedMappings[i], !get_bit(ledStates, i));
		}
		i2c->reg_write_uint16(address, OUTPUT_PORT0, output);
	}

	bool QWSTController::get_bit(uint8_t num, uint8_t bit_pos) {
		return (num & (1 << bit_pos)) != 0;
	} 

	uint8_t QWSTController::change_bit(uint8_t num, uint8_t bit_pos, bool state) {
		return state ? (num & ~(1 << bit_pos)) : (num | (1 << bit_pos));
	}
}