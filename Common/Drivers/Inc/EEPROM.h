#ifndef EEPROM_H
#define EEPROM_H

#include <stdint.h>
#include "SPI.h"
#include "DigitalOut.h"
#include "lock.h"
#include "pinmap.h"

/*
 * Chip parameters for the TelemetryBoard EEPROM: ST M95M04-DR (4 Mbit SPI EEPROM).
 *
 * - EEPROM_ADDRESS_BYTES: 19-bit address (0x00000-0x7FFFF), sent as 3 bytes.
 *   Sending the wrong count shifts every address and corrupts reads and writes.
 * - EEPROM_PAGE_SIZE: a write that crosses a page boundary wraps to the start of
 *   that page, so writes are split at every 512-byte boundary.
 * - EEPROM_SIZE_BYTES: 4 Mbit = 512 KB, used for bounds checking.
 * - EEPROM_WRITE_TIMEOUT_MS: byte and page writes take up to 5 ms; 10 ms leaves margin.
 */
#define EEPROM_ADDRESS_BYTES    3u
#define EEPROM_PAGE_SIZE        512u
#define EEPROM_SIZE_BYTES       (512u * 1024u)
#define EEPROM_WRITE_TIMEOUT_MS 10u

/**
 * @brief Driver for a 25-series SPI EEPROM (WREN / WRITE / READ / RDSR command set)
 *
 * The EEPROM shares its SPI bus with the SD card on TelemetryBoard, so it does not
 * create its own SPI object: SPI::findSPIPins() lets only one SPI object claim a
 * peripheral. Pass in the SPI object the SD card driver already owns.
 *
 * TODO(locking): _lock only serialises this driver's own transactions. The SD card
 * driver (FATFS/Target/fatfs_sd.cpp) uses the same SPI bus from the SD flush thread
 * with no lock, so an EEPROM transaction can interleave with an SD transaction.
 * Both drivers need to take one shared bus lock around each chip-select window.
 *
 * Return codes for read() and write():
 *   0 success, 1 SPI not usable, 2 bad arguments, 3 SPI transfer failed,
 *   4 timed out waiting for the internal write cycle
 */
class EEPROM {
public:
    /**
     * @brief Construct a new EEPROM object
     *
     * @param spi           SPI bus the chip is on (already initialised, shared with the SD card)
     * @param cs            Chip select (active low)
     * @param write_protect W# pin (active low): driven high so writes are allowed
     * @param hold          HOLD# pin (active low): driven high so the chip responds
     */
    EEPROM(SPI* spi, Pin cs, Pin write_protect, Pin hold);

    /**
     * @brief Read length bytes starting at address
     */
    int read(uint32_t address, uint8_t* data, uint16_t length);

    /**
     * @brief Write length bytes starting at address, splitting at page boundaries
     *
     * Blocks until every page write has finished (about 5 ms per page).
     */
    int write(uint32_t address, const uint8_t* data, uint16_t length);

private:
    int write_page(uint32_t address, const uint8_t* data, uint16_t length);
    int write_enable();
    bool wait_for_write_complete();
    void build_header(uint8_t command, uint32_t address, uint8_t* header);
    void select();
    void deselect();

    SPI* _spi;
    DigitalOut _cs;
    DigitalOut _write_protect;
    DigitalOut _hold;
    Lock _lock;
};

#endif
