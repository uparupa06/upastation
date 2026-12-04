#include "mips.hpp"
#include <algorithm>

// OPTIMISE
void MIPS::update_load_delay() {
	for (auto it = pending_load_registers.begin(); it != pending_load_registers.end(); ) {
		int i = *it;

		switch (load_pending[i]) {
			case START_DELAY:
				load_pending[i] = DELAYING;
				++it;
				break;
			case DELAYING:
				load_pending[i] = NO_DELAY;
				if (i != 0) {
					r[i] = load_value[i];
				}

				it = pending_load_registers.erase(it);
				break;
			default:
				++it;
				break;
		}
	}
}

void MIPS::load(int register_number, uint32_t value) {
	load_value[register_number]   = value;
	load_pending[register_number] = START_DELAY;

	if (std::find(pending_load_registers.begin(), pending_load_registers.end(), register_number) == pending_load_registers.end()) {
		pending_load_registers.push_back(register_number);
	}
}

void MIPS::write_register(int register_number, uint32_t value) {
	if (register_number == 0) {
		return;
	}
	r[register_number] = value;
	load_pending[register_number] = NO_DELAY;
}

/* Note for optimisation

Maintain list of registers with pending load delays.
For delays that have finished, remove number from that list?

Implement as a vector?
*/
