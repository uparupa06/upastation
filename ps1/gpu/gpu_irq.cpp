#include "gpu.hpp"
#include "irq.hpp"
#include "timer.hpp"

// SIMPLE FOR NOW, WILL BE MORE COMPLEX LATER WHEN CONSIDERNIG NTSC/PAL AND GP1(07h)
constexpr uint32_t GPU_CYCLES_PER_LINE = 3413;
constexpr uint32_t LINES_PER_FRAME = 263;
constexpr uint32_t VBLANK_START_LINE = 240;
constexpr uint32_t HBLANK_START = 2560;

void GPU::update_gpu_clock(uint64_t cpu_cycles) {
	gpu_remainder += cpu_cycles * 11;
	uint32_t gpu_cycles = gpu_remainder / 7;
	gpu_remainder %= 7;

	line_cycle += gpu_cycles;

	uint32_t div = dot_divider();
	dot_remainder += gpu_cycles;
	timers->pixel_clock_tick(dot_remainder / div);
	dot_remainder %= div;

	while (line_cycle >= GPU_CYCLES_PER_LINE) {
		line_cycle -= GPU_CYCLES_PER_LINE;
		timers->set_hblank(false);
		scanline++;

		if (scanline == VBLANK_START_LINE) {
			in_vblank = true;
			timers->set_vblank(true);
			irq->request_interrupt(IRQ_VBLANK);
		}
		if (scanline >= LINES_PER_FRAME) {
			scanline = 0;
			in_vblank = false;
			timers->set_vblank(false);
		}
	}
	timers->set_hblank(line_cycle >= HBLANK_START);
}