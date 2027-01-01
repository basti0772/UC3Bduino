// SPDX-License-Identifier: MIT
bool uc3b_spi_select_route(uint8_t r) { return !active && r < 3; }
bool uc3b_spi_exchange(const uint8_t *tx, uint8_t *rx, size_t n, uint8_t dummy)
{
    while (n--) {
        uint8_t v;
        if (!uc3b_spi_transfer(tx ? *tx++ : dummy, &v)) return false;
        if (rx) *rx++ = v;
    }
    return true;
}
