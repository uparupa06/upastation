#include "dma.hpp"
#include "irq.hpp"

void DMA::update_dicr() {
	bool old = dicr >> 31;
	bool force = dicr & (1u << 15);
	bool master = dicr & (1u << 23);
	bool pending = (dicr >> 24) & 0x7F;
	bool now = force || (master && pending);
	dicr = (dicr & 0x7FFFFFFF) | ((uint32_t)(now) << 31);
	if (!old && now) {
		irq->request_interrupt(IRQ_DMA);
	}
}

void DMA::finish_channel(int ch) {
	if ( (dicr & (1u << 23)) && (dicr & (1u << (16 + ch))) ) {
		dicr |= (1u << (24 + ch));
	}
	channels[ch].chcr &= ~(1u << 24);
	update_dicr();
}