#include "timer.hpp"

void TimerManager::write_count(uint8_t timer, uint32_t value) {
	if (timer >= 3) {
		return;
	}
	Timer& t = timers[timer];

	t.COUNT = value & 0xFFFF;
}

void TimerManager::write_mode(uint8_t timer, uint32_t value) {
	if (timer >= 3) {
		return;
	}
	Timer& t = timers[timer];

	t.GATF = value & 1;
	t.GATM = (value >> 1) & 3;
	t.ZRET = (value >> 3) & 1;
	t.CMP  = (value >> 4) & 1;
	t.OVFL = (value >> 5) & 1;
	t.REPT = (value >> 6) & 1;
	t.LEVL = (value >> 7) & 1;
	t.EXTC = (value >> 8) & 1;
	t.PSCL = (value >> 9) & 1;
	// t.INTF = (value >> 10) & 1;
	t.INTF = true;
	t.COUNT = 0;
	t.ONE_SHOT_DONE = false;
	t.sync_released = false;
}

void TimerManager::write_comp(uint8_t timer, uint32_t value) {
	if (timer >= 3) {
		return;
	}
	Timer& t = timers[timer];

	t.COMP = value & 0xFFFF;
}

uint32_t TimerManager::read_count(uint8_t timer) {
	if (timer >= 3) {
		return 0;
	}
	Timer& t = timers[timer];
	return t.COUNT;
}

uint32_t TimerManager::read_mode(uint8_t timer) {
	if (timer >= 3) {
		return 0;
	}
	Timer& t = timers[timer];

	uint32_t mode = (t.GATF << 0) | (t.GATM << 1)  | (t.ZRET << 3)  | (t.CMP << 4)  |
		            (t.OVFL << 5) | (t.REPT << 6)  | (t.LEVL << 7)  | (t.EXTC << 8) |
		            (t.PSCL << 9) | (t.INTF << 10) | (t.EQUF << 11) | (t.OVFF << 12);

    t.EQUF = false;
    t.OVFF = false;
    return mode;
}

uint32_t TimerManager::read_comp(uint8_t timer) {
	if (timer >= 3) {
		return 0;
	}
	Timer& t = timers[timer];

	return t.COMP;
}