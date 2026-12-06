#include "EEPROM.h"
#include "Clock.h"
#include "log.h"

/*
 * TODO(Task 1): implement this driver.
 *
 * Base it on the old Rivanna3 driver:
 *   Rivanna3/TelemetryBoard/lib/include/EEPROMDriver.h
 *   Rivanna3/TelemetryBoard/lib/src/EEPROMDriver.cpp
 *
 * That driver is written for mbed. Keep its command sequences and rewrite it with
 * the Rivanna3S drivers:
 *   mbed SPI               -> SPI (write() / read()), using the object passed in (SD_get_spi())
 *   mbed DigitalOut        -> DigitalOut
 *   ThisThread::sleep_for  -> Clock::sleep_for
 *
 * Commands (ST M95M04-DR):
 *   0x06 WREN   enable writes, needed before every write
 *   0x02 WRITE  followed by EEPROM_ADDRESS_BYTES address bytes, then data
 *   0x03 READ   followed by EEPROM_ADDRESS_BYTES address bytes, then read data
 *   0x05 RDSR   read status register; bit 0 (WIP) stays set while a write is in progress
 *
 */

EEPROM::EEPROM(SPI* spi, Pin cs, Pin write_protect, Pin hold)
    : _spi(spi), _cs(cs), _write_protect(write_protect), _hold(hold) {
    // TODO: drive _cs high (deselected), and _write_protect and _hold high.
    // W# and HOLD# are active low: if either is low the chip ignores writes or stops responding.
}

int EEPROM::read(uint32_t address, uint8_t* data, uint16_t length) {
    // TODO: check the SPI is usable and the arguments are in range (see return codes in EEPROM.h).
    // Take _lock, select, send the READ command and address (build_header), read length bytes,
    // deselect, release _lock.
    (void)address;
    (void)data;
    (void)length;
    return 1;
}

int EEPROM::write(uint32_t address, const uint8_t* data, uint16_t length) {
    // TODO: check the SPI is usable and the arguments are in range.
    // Take _lock, then split the data so no single write crosses an EEPROM_PAGE_SIZE
    // boundary (the chip wraps to the start of the page), and call write_page() for each part.
    (void)address;
    (void)data;
    (void)length;
    return 1;
}

int EEPROM::write_page(uint32_t address, const uint8_t* data, uint16_t length) {
    // TODO: write_enable(), select, send the WRITE command and address (build_header),
    // send the data, deselect (raising chip select starts the internal write cycle),
    // then wait_for_write_complete().
    (void)address;
    (void)data;
    (void)length;
    return 1;
}

int EEPROM::write_enable() {
    // TODO: select, send WREN (0x06), deselect.
    return 1;
}

bool EEPROM::wait_for_write_complete() {
    // TODO: poll RDSR (0x05) until bit 0 (WIP) clears, sleeping 1 ms between polls.
    // Give up and return false after EEPROM_WRITE_TIMEOUT_MS (the old driver could loop forever).
    return false;
}

void EEPROM::build_header(uint8_t command, uint32_t address, uint8_t* header) {
    // TODO: header[0] = command, then EEPROM_ADDRESS_BYTES address bytes, most significant first.
    (void)command;
    (void)address;
    (void)header;
}

void EEPROM::select() {
    // TODO: chip select is active low.
}

void EEPROM::deselect() {
    // TODO: chip select is active low.
}
