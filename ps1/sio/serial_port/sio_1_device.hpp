#pragma once
#include "utility.hpp"

class SIO1Device {
public:
	SIO1Device() {
		
	}

	void connect_rx_fifo(FIFO* rx_fifo) {
		this->rx_fifo = rx_fifo;
	}

	void tick() {
		
	}

private:

	FIFO* rx_fifo = nullptr;
};