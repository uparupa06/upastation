#pragma once
#include "utility.hpp"
#include "sio_0_device.hpp"
#include "sio_1_device.hpp"
#include <iomanip>
#include <cstdint>
#include <algorithm>

class IRQ;

struct SIO {

	bool is_sio_1 = false;

	// DR
	bool OE = false;
	FIFO rx_fifo { .max_size = 8, .overwrite_last = true, .overrun_flag = &OE };
	FIFO tx_fifo { .max_size = 2, .overwrite_last = true };
	
	uint8_t to_send = 0;
	bool send_pending = false;
	bool latched_TXEN = false;
	bool ACK_event = false;

	uint8_t receive_data() {
		return rx_fifo.dequeue();
	}

	uint8_t read_DR(uint8_t byte) {
		apply_invariants();
		TXRDY = !(tx_fifo.full());
		RXRDY = !(rx_fifo.empty());
		switch (byte) {
			case 0: {
				if (!RXRDY) {
					return 0;
				}
				uint8_t value_received = receive_data();
				RXRDY = !(rx_fifo.empty());
				return value_received;
			}
			case 1:
			case 2:
			case 3:
				return rx_fifo.get(byte);
			default:
				return 0xFF;
		}
	}

	void write_DR(uint8_t byte, uint8_t value) {
		if (byte == 0) {
			TXRDY = false;
			TXU = false;
			send_pending = true;
			to_send = value;
			latched_TXEN = TXEN;
		}
		apply_invariants();
	}

	/* STILL NEED TO CONSIDER THE BELOW...
	. As soon as the transfer starts, SR.0 becomes set (indicating that one can write a new byte to DR; although the transmission is still busy). As soon as the transfer of the most recently written byte ends, SR.2 becomes set.
	*/

	// SR
	bool TXRDY = true;
	bool RXRDY = false;
	bool TXU = true;
	bool PERROR = false;
	bool FE = false;
	bool SR_BRK = false;
	bool DSR = false;
	bool CTS = true;
	bool IRQ = false;
	uint32_t baudrate_timer = 0;

	// CHECK BYTE HANDLING
	uint8_t read_SR(uint8_t byte) {
		apply_invariants();
		TXRDY = !(tx_fifo.full());
		RXRDY = !(rx_fifo.empty());
		switch (byte) {
			case 0:
				return (TXRDY << 0) | (RXRDY << 1) | (TXU << 2) |
			      (PERROR << 3) | (OE    << 4) | (FE  << 5) |
			      (SR_BRK << 6) | (DSR   << 7);
			case 1:
				return (CTS << 0) | (IRQ << 1) | ((baudrate_timer & 0x1F) << 3);
			case 2:
				return (baudrate_timer >> 5) & 0xFF;
			case 3:
				return (baudrate_timer >> 13) & 0xFF;
			default:
				return 0xFF;
		} 
	}

	// MR
	uint8_t BR = 0;
	uint8_t CHLEN = 0;
	bool PEN = false;
	bool P = false;
	uint8_t SB = 0;
	bool CPOL = false;

	uint8_t get_factor() {
		switch (BR) {
			case 0:
			case 1:
				return 1;
			case 2:
				return 16;
			case 3:
				return 64;
			default:
				return 1;
		}
	}

	uint8_t read_MR(uint8_t byte) {
		apply_invariants();
		switch (byte) {
			case 0:
				return (BR << 0) | (CHLEN << 2) | (PEN << 4) | (P << 5) | (SB << 6);
			case 1:
				return CPOL;
			default:
				return 0xFF;
		}
	}

	void write_MR(uint8_t byte, uint8_t value) {
		switch (byte) {
			case 0:
				BR    = (value >> 0) & 3;
				CHLEN = (value >> 2) & 3;
				PEN   = (value >> 4) & 1;
				P     = (value >> 5) & 1;
				SB    = (value >> 6) & 3;
				break;
			case 1:
				CPOL  = (value >> 0) & 1;
				break;
			default:
				break;
		}
		apply_invariants();
	}

	// CR
	bool TXEN = true;
	bool DTR = false;
	bool RXEN = false;
	bool CR_BRK = false;
	bool ERRRST = false;
	bool RTS = false;
	bool INTRST = false;
	uint8_t BUFSZ = 0;
	bool TXIEN = false;
	bool RXIEN = false;
	bool DSRIEN = false;
	bool PORT = false;

	uint8_t read_CR(uint8_t byte) {
		apply_invariants();
		switch (byte) {
			case 0:
				return (TXEN << 0) | (DTR << 1) | (RXEN << 2) | (CR_BRK << 3) | (ERRRST << 4) | (RTS << 5) | (INTRST << 6);
			case 1:
				return (BUFSZ << 0) | (TXIEN << 2) | (RXIEN << 3) | (DSRIEN << 4) | (PORT << 5);
			default:
				return 0xFF;
		}
	}

	void write_CR(uint8_t byte, uint8_t value, bool clearing = false) {
		switch (byte) {
			case 0:
				TXEN   = (value >> 0) & 1;
				DTR    = (value >> 1) & 1;
				RXEN   = (value >> 2) & 1;
				CR_BRK = (value >> 3) & 1;
				ERRRST = (value >> 4) & 1;
				RTS    = (value >> 5) & 1;
				INTRST = (value >> 6) & 1;
				if (ERRRST) {
					PERROR = false;
					OE = false;
					FE = false;
					SR_BRK = false;
					IRQ = false;
					ERRRST = false;
				}
				if (INTRST && !clearing) {
					rx_fifo.clear();
					tx_fifo.clear();

					write_MR(0, 0);
					write_MR(1, 0);
					
					write_CR(0, 0, true);
					write_CR(1, 0, true);
					write_CR(2, 0, true);
					write_CR(3, 0, true);

					reload_value = 0;
					INTRST = false;
				}
				break;
			case 1:
				BUFSZ  = (value >> 0) & 3;
				TXIEN  = (value >> 2) & 1;
				RXIEN  = (value >> 3) & 1;
				DSRIEN = (value >> 4) & 1;
				PORT   = (value >> 5) & 1; 
				break;
			default:
				break;
		}
		apply_invariants();
	}

	// SIO1 Unknown Register

	// BR
	uint16_t reload_value = 0;

	uint8_t read_BR(uint8_t byte) {
		apply_invariants();
		switch (byte) {
			case 0:
				return reload_value & 0xFF;
			case 1:
				return (reload_value >> 8) & 0xFF;
			default:
				return 0xFF;
		}
	}

	void write_BR(uint8_t byte, uint8_t value) {
		switch (byte) {
		case 0:
			reload_value = (reload_value & 0xFF00) | value;
			break;
		case 1:
			reload_value = (value << 8) | (reload_value & 0xFF);
			break;
		default:
			break;
		}
		apply_invariants();
	}

	uint8_t bits_transferred = 0;

	void serial_transfer() {
		if (tx_fifo.empty()) {
			bits_transferred = 0;
			TXU = true;
			return;
		}
		if (is_sio_1) {
			return; 
		} else {
			bits_transferred += 5 + CHLEN;
			if (bits_transferred >= 8) {
				bits_transferred -= 8;
				uint8_t to_send = tx_fifo.dequeue(); 
				if (sio_0_device) {
					sio_0_device->send(to_send);
				}
			}
		}
	}

	void tick() {
		apply_invariants();
		if ((TXEN || latched_TXEN) && (CTS || !is_sio_1) && TXU && send_pending) {
			send_pending = false;
			tx_fifo.enqueue(to_send);
			TXRDY = true; // MIGHT NEED TO CHANGE FOR SIO1
		}
		if (baudrate_timer == 0) {
			int factor = get_factor();
			if (is_sio_1) {
				baudrate_timer = std::max(((reload_value * factor) & ~1), 1);
			} else {
				baudrate_timer = std::max(((reload_value * factor) & ~1), factor);
			}

			if (is_sio_1 && BR == 0) {
				return;
			}

			serial_transfer();

		} else {
			baudrate_timer--;
		}

		if (!is_sio_1 && sio_0_device) {
			bool old_DSR = DSR;
			DSR = !(sio_0_device->get_ACK());
			ACK_event = old_DSR && !DSR;
		}
	}

	void apply_invariants() {
		if (is_sio_1) {
			CPOL = false;
		} else {
			SB = 0;
			OE = false;
			FE = false;
			SR_BRK = false;
			CTS = false;
		}
	}

	void connect_sio_0_device(SIO0Device* sio_0_device) {
		this->sio_0_device = sio_0_device;
	}

	void connect_sio_1_device(SIO1Device* sio_1_device) {
		this->sio_1_device = sio_1_device;
	}

	SIO0Device* sio_0_device = nullptr;
	SIO1Device* sio_1_device = nullptr;
	/* STILL TO DO
1/ 
	*/
};

class SIOManager {

public:

	SIOManager() {
		std::cout << "SIO SET-UP\n";
		sio_0_device.connect_rx_fifo(&sio_0.rx_fifo);
		sio_1_device.connect_rx_fifo(&sio_1.rx_fifo);
		sio_0.connect_sio_0_device(&sio_0_device);
		sio_1.connect_sio_1_device(&sio_1_device);
	}

	void tick() {
		sio_0.tick();
		sio_1.tick();

		if (irq) {
			sio_0_irq();
			sio_1_irq();
		}

		sio_0_device.tick();
		sio_1_device.tick();
	}

	uint8_t sio_read(uint32_t addr) {
		SIO* sio = ((addr & 0x1FFFFFF0) == 0x1F801040) ? &sio_0 : &sio_1;
		int byte = addr & 0xF;

		if (byte >= 0 && byte < 4) {
			return sio->read_DR(byte);
		}
		if (byte >= 4 && byte < 8) {
			return sio->read_SR(byte - 4);
		}
		if (byte >= 8 && byte < 0xA) {
			return sio->read_MR(byte - 8);
		}
		if (byte >= 0xA && byte < 0xC) {
			return sio->read_CR(byte - 0xA);
		}
		if (byte >= 0xE && byte < 0x10) {
			return sio->read_BR(byte - 0xE);
		}

		return 0xFF;	
	}

	void sio_write(uint32_t addr, uint8_t value) {
		SIO* sio = ((addr & 0x1FFFFFF0) == 0x1F801040) ? &sio_0 : &sio_1;
		int byte = addr & 0xF;

		if (byte >= 0 && byte < 4) {
			sio->write_DR(byte, value);
			return;
		}
		if (byte >= 8 && byte < 0xA) {
			sio->write_MR(byte - 8, value);
			return;
		}
		if (byte >= 0xA && byte < 0xC) {
			sio->write_CR(byte - 0xA, value);
			return;
		}
		if (byte >= 0xE && byte < 0x10) {
			sio->write_BR(byte - 0xE, value);
			return;
		}
	}

	void connect_irq(IRQ* irq) {
		this->irq = irq;
	}

	// sio.cpp
	void sio_0_irq();
	void sio_1_irq();

private:

	SIO sio_0 { .is_sio_1 = false };
	SIO sio_1 { .is_sio_1 = true };

	SIO0Device sio_0_device;
	SIO1Device sio_1_device;

	IRQ* irq = nullptr;
};