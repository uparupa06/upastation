#include "cdrom.hpp"
#include "irq.hpp"

void CDROM::cdrom_tick() {

}

void CDROM::raise_irq() {
	if (read_HINTMSK() & read_HINTSTS()) {
		irq->request_interrupt(IRQ_CDROM);
	}
}