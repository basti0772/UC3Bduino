/* SPDX-License-Identifier: MIT */
#include "SPI.h"
bool SPIClass::beginDMA() { return !lastError() && uc3b_spi_dma_begin(); }
bool SPIClass::transferDMA(const void *buffer, size_t length)
{ return settings_valid_ && !lastError() && uc3b_spi_dma_transfer(buffer,length); }
bool SPIClass::isDMABusy() { return uc3b_spi_dma_busy(); }
bool SPIClass::queueDMA(const void *buffer, size_t length)
{ return settings_valid_ && !lastError() && uc3b_spi_dma_queue(buffer,length); }
uint32_t SPIClass::dmaReleasedBuffers() { return uc3b_spi_dma_released_buffers(); }
bool SPIClass::waitDMA(uint32_t timeoutMs) { return uc3b_spi_dma_wait(timeoutMs) && !lastError(); }
void SPIClass::endDMA() { uc3b_spi_dma_end(); }
bool SPIClass::dmaBufferValid(const void *buffer, size_t length)
{ return uc3b_spi_dma_buffer_valid(buffer,length); }
