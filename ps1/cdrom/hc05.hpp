#pragma once
#include "utility.hpp"
#include <cstdint>
#include <iomanip>
#include <queue>

struct FIFO {
	uint8_t size = 0;
	std::queue<uint8_t> data {};

	uint8_t dequeue() {
		uint8_t element = 0;
		if (size > 0) {
			element = data.front();
			data.pop();
			size--;
		}
		return element;
	}

	void enqueue(uint8_t value) {
		if (size < 16) {
			data.push(value);
			size++;
		}
	}

	bool empty() {
		return size == 0;
	}

	bool full() {
		return size >= 16;
	}

	void clear() {
		data = {};
		size = 0;
	}
};

class HC05 {
public:
	HC05() { }

	uint8_t get_INTSTS() {
		return INTSTS;
	}

	void do_CLRINT(uint8_t value) {
		INTSTS &= ~value;
	}

	void send_command(uint8_t command) {
		switch (command) {
			case 0x01:
				INTSTS = 3;
				enqueue_result(0x02);
				return;
			case 0x19:
				std::cout << "SUBFUNCTION COMMAND\n";
				sub_function();
				return;
			default:
				std::cout << "UNIMPLEMENTED COMMAND\n";
				std::cout << std::setw(2) << std::setfill('0') << std::hex << (int)command << "\n";
				return;
		}
	}

	void sub_function() {
		uint8_t subfunc = dequeue_parameter();
		std::cout << "GOT SUBFUNC " << (int)subfunc << "\n";
		switch (subfunc) {
			case 0x00:
				INTSTS = 3;
				return;
			case 0x20:
				std::cout << "YYMMDD\n";
				enqueue_result(0x98);
				enqueue_result(0x06);
				enqueue_result(0x10);
				enqueue_result(0xC3);
				INTSTS = 3;
				return;
			default:
				std::cout << "UNIMPLEMENTED SUBFUNCTION\n";
				std::cout << std::setw(2) << std::setfill('0') << std::hex << (int)subfunc << "\n";
				return;
		}
	}

	void enqueue_parameter(uint8_t parameter) {
		std::cout << "ENQUEUED PARAMETER\n" << std::hex << (int)parameter << "\n";
		parameter_fifo.enqueue(parameter);
	}

	uint8_t dequeue_parameter() {
		return parameter_fifo.dequeue();
	}

	void enqueue_result(uint8_t result) {
		result_fifo.enqueue(result);
	}

	uint8_t dequeue_result() {
		return result_fifo.dequeue();
	}

	bool get_PRMEMPT() {
		return parameter_fifo.empty();
	}

	bool get_PRMWRDY() {
		return !parameter_fifo.full();
	}

	bool get_RSLRRDY() {
		return !result_fifo.empty();
	}

	void clear_parameter_fifo() {
		parameter_fifo.clear();
	}

private:
	uint8_t INTSTS = 0;

	FIFO parameter_fifo;
	FIFO result_fifo;
};