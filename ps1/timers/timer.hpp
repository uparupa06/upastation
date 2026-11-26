#pragma once
#include <cstdint>
#include "utility.hpp"

class GPU;
class IRQ;

struct Timer {
	uint16_t COUNT = 0;
	
	bool GATF = false;
	uint8_t GATM = 0;
	bool ZRET = false;
	bool CMP  = false;
	bool OVFL = false;
	bool REPT = false;
	bool LEVL = false;
	bool EXTC = false;
	bool PSCL = false;
	bool INTF = false;
	bool EQUF = false;
	bool OVFF = false;

	uint16_t COMP = 0;

	uint8_t id = 0;

	bool ONE_SHOT_DONE = false;

	bool sync_released = false;
};

class TimerManager {
public:

	TimerManager() {
		for (int i = 0; i <= 2; i++) {
			timers[i].id = i;
		}
	}

	// timer.cpp
	void system_clock_tick();
	void pixel_clock_tick(int dots);
	
	void set_hblank(bool hblank);
	void set_vblank(bool vblank);
	void count(Timer& t);
	void tick_timer(Timer& t, bool synced);

	void tick_timer_0();
	void tick_timer_1();
	void tick_timer_2();

	bool synchronise_timer_0();
	bool synchronise_timer_1();
	bool synchronise_timer_2();

	void set_intf(Timer& t, bool value);
	void do_intf(Timer& t);
	void do_irq(Timer& t);
	bool irq_condition(Timer& t);

	// timer_rw.cpp
	void write_count(uint8_t timer, uint32_t value);
	void write_mode(uint8_t timer, uint32_t value);
	void write_comp(uint8_t timer, uint32_t value);

	uint32_t read_count(uint8_t timer);
	uint32_t read_mode(uint8_t timer);
	uint32_t read_comp(uint8_t timer);

	void connect_gpu(GPU* gpu) {
		this->gpu = gpu;
	}

	void connect_irq(IRQ* irq) {
		this->irq = irq;
	}

private:

	Timer timers[3] {};
	
	uint8_t divide_8 = 0;
	bool in_hblank = false;
	bool in_vblank = false;

	GPU* gpu = nullptr;
	IRQ* irq = nullptr;

	// FOR NOW, DO NOT IMPLEMENT TIMER 0

};