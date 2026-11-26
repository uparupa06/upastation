#include "timer.hpp"
#include "gpu.hpp"
#include "irq.hpp"

void TimerManager::system_clock_tick() {
	divide_8 = (divide_8 + 1) & 7;
	if (!timers[0].EXTC) {
		tick_timer_0();
	}
	if (!timers[1].EXTC) {
		tick_timer_1();
	}
	if (!timers[2].PSCL || divide_8 == 0) {
		tick_timer_2();
	}
}

void TimerManager::pixel_clock_tick(int dots) {
	Timer& t0 = timers[0];
	if (t0.EXTC) {
		for (int i = 0; i < dots; i++) {
			tick_timer_0();
		}
	}
}

void TimerManager::set_hblank(bool hblank) {
	bool rising = hblank && !in_hblank;
	in_hblank = hblank;
	if (!rising) {
		return;
	}
	Timer& t0 = timers[0];
	if (t0.GATF) {
		if (t0.GATM == 1 || t0.GATM == 2) {
			t0.COUNT = 0;
		}
		if (t0.GATM == 3) {
			t0.sync_released = true;
		}
	}
	if (timers[1].EXTC) {
		tick_timer_1();
	}
}

void TimerManager::set_vblank(bool vblank) {
	bool rising = vblank && !in_vblank;
	in_vblank = vblank;
	if (!rising) {
		return;
	}
	Timer& t1 = timers[1];
	if (t1.GATF) {
		if (t1.GATM == 1 || t1.GATM == 2) {
			t1.COUNT = 0;
		}
		if (t1.GATM == 3) {
			t1.sync_released = true;
		}
	}
}

void TimerManager::set_intf(Timer& t, bool value) {
	bool old = t.INTF;
	t.INTF = value;
	if (old && !value) {
		irq->request_interrupt(InterruptRequest(IRQ_TMR0 + t.id));
	}
}

void TimerManager::do_intf(Timer& t) {
	if (t.LEVL) {
		set_intf(t, !t.INTF);
	} else {
		set_intf(t, false);
	}
}

void TimerManager::do_irq(Timer& t) {
	if (t.REPT || !t.ONE_SHOT_DONE) {
		t.ONE_SHOT_DONE = true;
		set_intf(t, t.LEVL ? !t.INTF : false);
	}
}

bool TimerManager::irq_condition(Timer& t) {
	if (!t.LEVL && !t.INTF) {
		set_intf(t, true);
	}
	if (t.ZRET) {
		if (t.COUNT == t.COMP) {
			t.COUNT = 0x0000;
			t.EQUF = true;
			if (t.CMP) {
				do_irq(t);
			}
			return false;
		}
	} else {
		if (t.COUNT == 0xFFFF) {
			t.COUNT = 0x0000;
			t.OVFF = true;
			if (!t.CMP && t.OVFL) {
				do_irq(t);
			}
			return false;
		}
	}
	return true;
}

void TimerManager::count(Timer& t) {
	if (t.ZRET && t.COUNT == t.COMP) {
		t.COUNT = 0;
	} else {
		t.COUNT++;
	}

	if (t.COUNT == t.COMP) {
		t.EQUF = true;
		if (t.CMP) {
			do_irq(t);
		}
	}
	if (t.COUNT == 0xFFFF) {
		t.OVFF = true;
		if (t.OVFL) {
			do_irq(t);
		}
	}
}

void TimerManager::tick_timer(Timer& t, bool synced) {
	if (!t.LEVL && !t.INTF) {
		set_intf(t, true);
	}
	if (t.GATF && !synced) {
		return;
	}
	count(t);
}

// TIMER 0
bool TimerManager::synchronise_timer_0() {
	switch(timers[0].GATM) {
		case 0:
			return !in_hblank;
		case 1:
			return true;
		case 2:
			return in_hblank;
		default:
			return timers[0].sync_released;
	}
}

void TimerManager::tick_timer_0() {
	tick_timer(timers[0], synchronise_timer_0());
}

// TIMER 1
bool TimerManager::synchronise_timer_1() {
	switch(timers[1].GATM) {
		case 0:
			return !in_vblank;
		case 1:
			return true;
		case 2:
			return in_vblank;
		default:
			return timers[1].sync_released;
	}
}

void TimerManager::tick_timer_1() {
	tick_timer(timers[1], synchronise_timer_1());
}

// TIMER 2
bool TimerManager::synchronise_timer_2() {
	Timer& t2 = timers[2];

	if (t2.GATM == 0 || t2.GATM == 3) {
		return false;
	}
	return true;
}

void TimerManager::tick_timer_2() {
	tick_timer(timers[2], synchronise_timer_2());
}

/*
Implement in this order:

11. 'do INTF'

If !LEVL -> set INTF to 0 (ALSO ADD AT START OF ALL OF THE TICKING FOR THAT TIMER, IF INTF = 0, set it back to 1)
If LEVL -> set INTF to !INTF (TOGGLING)
*/
