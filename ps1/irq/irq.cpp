#include "irq.hpp"
#include "gpu.hpp"
#include "dma.hpp"
#include "cop0.hpp"
#include "cdrom.hpp"

void IRQ::update_interrupt() {
	if (I_STAT & I_MASK) {
		cop0->set_CAUSE(cop0->get_CAUSE() |  (1u << 10));
	} else {
		cop0->set_CAUSE(cop0->get_CAUSE() & ~(1u << 10));
	}
}
