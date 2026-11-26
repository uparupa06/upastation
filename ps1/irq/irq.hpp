#pragma once
#include "utility.hpp"
#include <cstdint>
#include <iomanip>

enum InterruptRequest {
	IRQ_VBLANK     = 0,
	IRQ_GPU        = 1,
	IRQ_CDROM      = 2,
	IRQ_DMA        = 3,
	IRQ_TMR0       = 4,
	IRQ_TMR1       = 5,
	IRQ_TMR2       = 6,
	IRQ_MEMCARD    = 7,
	IRQ_SIO        = 8,
	IRQ_SPU        = 9,
	IRQ_CONTROLLER = 10
};

class GPU;
class DMA;
class COP0;
class CDROM;

class IRQ {
public:

	void write_stat(uint32_t value) {
		I_STAT &= value;
		update_interrupt();
	}
	void write_mask(uint32_t value) {
		I_MASK = value & 0x7FF;
		update_interrupt();
	}

	uint32_t read_stat() {
		return I_STAT;
	}
	uint32_t read_mask() {
		return I_MASK;
	}

	void connect_gpu(GPU* gpu) {
		this->gpu = gpu;
	}

	void connect_dma(DMA* dma) {
		this->dma = dma;
	}

	void connect_cop0(COP0* cop0) {
		this->cop0 = cop0;
	}

	void connect_cdrom(CDROM* cdrom) {
		this->cdrom = cdrom;
	}

	void request_interrupt(InterruptRequest request) {
		I_STAT |= (1u << request);
		update_interrupt();
	}

	// irq.cpp

	void update_interrupt();

private:
	uint32_t I_STAT = 0;
	uint32_t I_MASK = 0;

	// Pointers to components (for I_STAT updates)
	GPU* gpu = nullptr;
	DMA* dma = nullptr;
	COP0* cop0 = nullptr;
	CDROM* cdrom = nullptr;
};