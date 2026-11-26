#pragma once
#include "utility.hpp"
#include "hc05.hpp"
#include <cstdint>
#include <iomanip>

class IRQ;

class CDROM {
public:

	CDROM() { }

	void clear_sound_map() {
		return;
	}

	void clear_parameter_fifo() {
		hc05.clear_parameter_fifo();
	}

	void reset_decoder() {
		return;
	}

	uint8_t host_interface_read(uint32_t addr) {
		std::cout << "CDROM READ\n";
		std::cout << std::setw(8) << std::setfill('0') << std::hex << (int)addr << "\n";
		std::cout << "BANK " << (int)RA << "\n";
		switch (addr & 0xF) {
			case 0:
				return read_HSTS();
			case 1:
				return read_RESULT();
			case 2:
				return read_RDDATA();
			case 3:
				return (bank & 1) ? read_HINTSTS() : read_HINTMSK(); 
			default:
				return 0;
		}
	}

	// Doing below in case any of this requires some sort of special behaviour...
	uint8_t read_HSTS() {
		return (RA << 0) | (ADPBUSY << 2) | (hc05.get_PRMEMPT() << 3) | (hc05.get_PRMWRDY() << 4) |
		        (hc05.get_RSLRRDY() << 5) | (DRQSTS << 6) | (BUSYSTS << 7);
	}

	uint8_t read_RESULT() {
		std::cout << "READING RESULT\n";
		return hc05.dequeue_result();
	}

	// MORE TO BE DONE HERE!
	uint8_t read_RDDATA() {
		return RDDATA;
	}

	uint8_t read_HINTSTS() {
		return (hc05.get_INTSTS()) | (BFEMPT << 3) | (BFWRDY << 4) | (0b111 << 5);
	}

	uint8_t read_HINTMSK() {
		return (ENINT << 0) | (ENBFEMPT << 3) | (ENBFWRDY << 4) | (0b111 << 5);
	}

	void host_interface_write(uint32_t addr, uint8_t value) {
		std::cout << "CDROM WRITE\n";
		std::cout << std::setw(8) << std::setfill('0') << std::hex << (int)addr << "\n";
		std::cout << std::setw(2) << std::setfill('0') << std::hex << (int)value << "\n";
		std::cout << "BANK " << (int)RA << "\n";
		switch (addr & 0xF) {
			case 0: {
				write_ADDRESS(value);
				return;
			}

			case 1: {
				switch (bank) {
					case 0: write_COMMAND(value); return;
					case 1:	write_WRDATA(value);  return;
					case 2: write_CI(value);      return;
					case 3:	write_ATV2(value);    return;
					default: return;
				}
			}

			case 2: {
				switch (bank) {
					case 0: write_PARAMETER(value); return;
					case 1:	write_HINTMSK(value);   return;
					case 2: write_ATV0(value);      return;
					case 3:	write_ATV3(value);      return;
					default: return;
				}
			}

			case 3: {
				switch (bank) {
					case 0: write_HCHPCTL(value); return;
					case 1:	write_HCLRCTL(value); return;
					case 2: write_ATV1(value);    return;
					case 3:	write_ADPCTL(value);  return;
					default: return;
				}
			}

			default:
				return;
		}
	}

	// Doing some here, might be a bit dumb XD, don't care
	void write_ADDRESS(uint8_t value) {
		RA = value & 3;
	}

	void write_COMMAND(uint8_t value) {
		COMMAND = value;
		hc05.send_command(COMMAND);
		raise_irq();
	}

	void write_WRDATA(uint8_t value) {
		WRDATA = value;
	}

	void write_CI(uint8_t value) {
		SM = (value & 1);
		FS = (value >> 2) & 1;
		BITLNGTH = (value >> 4) & 1;
		EMPHASIS = (value >> 6) & 1;
	}

	void write_PARAMETER(uint8_t value) {
		hc05.enqueue_parameter(value);
	}

	void write_HINTMSK(uint8_t value) {
		ENINT    = (value & 7);
		ENBFEMPT = (value >> 3) & 1;
		ENBFWRDY = (value >> 4) & 1;
	}

	void write_ATV0(uint8_t value) {
		ATV0 = value;
	}

	void write_ATV1(uint8_t value) {
		ATV1 = value;
	}

	void write_ATV2(uint8_t value) {
		ATV2 = value;
	}

	void write_ATV3(uint8_t value) {
		ATV3 = value;
	}

	void write_HCHPCTL(uint8_t value) {
		SMEN = (value >> 5) & 1;
		BFWR = (value >> 6) & 1;
		BFRD = (value >> 7) & 1;
	}

	void write_HCLRCTL(uint8_t value) {
		CLRINT    = (value & 7);
		CLRBFEMPT = (value >> 3) & 1;
		CLRBFWRDY = (value >> 4) & 1;
		SMADPCLR  = (value >> 5) & 1;
		CLRPRM    = (value >> 6) & 1;
		CHPRST    = (value >> 7) & 1;

		hc05.do_CLRINT(CLRINT);

		BFEMPT = ~CLRBFEMPT;
		BFWRDY = ~CLRBFWRDY;

		if (SMADPCLR) {
			clear_sound_map();
		}
		if (CLRPRM) {
			clear_parameter_fifo();
		}
		if (CHPRST) {
			reset_decoder();
		}
	}

	void write_ADPCTL(uint8_t value) {
		ADPMUTE = (value & 1);
		CHNGATV = (value >> 5) & 1;
	}

	void connect_irq(IRQ* irq) {
		this->irq = irq;
	}

	// cdrom.cpp
	void cdrom_tick();
	void raise_irq();

private:

	HC05 hc05;

	uint8_t bank = 0;
	
	uint8_t RESULT  = 0;
	uint8_t RDDATA  = 0;
	
	uint8_t ENINT = 0;
	bool ENBFEMPT = false;
	bool ENBFWRDY = false;
	
	bool BFEMPT = false;
	bool BFWRDY = false;

	// HSTS/ADDRESS
	uint8_t& RA = bank;
	bool ADPBUSY = false;
	bool DRQSTS  = false;
	bool BUSYSTS = false;

	uint8_t COMMAND   = 0;
	uint8_t WRDATA    = 0;

	bool SM = false;
	bool FS = false;
	bool BITLNGTH = false;
	bool EMPHASIS = false;

	uint8_t PARAMETER = 0;

	uint8_t ATV0      = 0;
	uint8_t ATV1      = 0;
	uint8_t ATV2      = 0;
	uint8_t ATV3      = 0;
		
	bool SMEN = false;
	bool BFWR = false;
	bool BFRD = false;

	
	uint8_t CLRINT;
	bool CLRBFEMPT = false;
	bool CLRBFWRDY = false;
	bool SMADPCLR  = false;
	bool CLRPRM    = false;
	bool CHPRST    = false;

	bool ADPMUTE = false;
	bool CHNGATV = false;

	IRQ* irq = nullptr;
};