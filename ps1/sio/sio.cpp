#include "sio.hpp"
#include "irq.hpp"

void SIOManager::sio_0_irq() {
	if (sio_0.ACK_event && sio_0.DSRIEN && !sio_0.IRQ) {
		sio_0.IRQ = true;
		irq->request_interrupt(IRQ_MEMCARD);
	}
}

void SIOManager::sio_1_irq() {
	
}