#include "sio.hpp"
#include "irq.hpp"

void SIOManager::sio_0_irq() {
	if (sio_0.ACK_event && sio_0.DSRIEN) {
		irq->request_interrupt(IRQ_MEMCARD);
	}
}

void SIOManager::sio_1_irq() {
	irq->request_interrupt(IRQ_MEMCARD);
}