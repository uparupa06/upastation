#pragma once
#include "utility.hpp"
#include <iostream>
#include <iomanip>

class SIO0Device {
public:
	SIO0Device() {

	}

	void connect_rx_fifo(FIFO* rx_fifo) {
		this->rx_fifo = rx_fifo;
	}

	bool get_ACK() {
		return ACK;
	}

	void send(uint8_t byte) {
		ACK = true;
		ack_pulse = 0;
		std::cout << "RECEIVED BYTE " << std::hex << std::setw(2) << std::setfill('0') << (int)(byte) << "\n";
		switch (byte) {
			case 0x1:
				rx_fifo->enqueue(0xFF);
				break;
			case 0x42: //
				rx_fifo->enqueue(0x41);
				is_polling = true;
				poll_idx = 0;
				break;
			case 0x00:
				if (is_polling) {
					switch (poll_idx) {
						case 0:
							rx_fifo->enqueue(0x5A);
							break;
						case 1:
							rx_fifo->enqueue(0xFF);
							break;
						case 2:
							rx_fifo->enqueue(0xFF);
							is_polling = false;
							break;
						default:
							rx_fifo->enqueue(0x00);
							break;
					}
					poll_idx++;
					break;
				} else {
					rx_fifo->enqueue(0xFF);
					break;
				}
				break;	
		}
	}

	void tick() {
		if (ack_pulse >= 100) {
			ACK = false;
			return;
		}
		ack_pulse++;
	}

private:

	bool ACK = false;
	uint8_t ack_pulse = 0;
	FIFO* rx_fifo = nullptr;

	bool is_polling = false;
	uint8_t poll_idx = 0;
};