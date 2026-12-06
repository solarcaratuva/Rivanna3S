#include "Clock.h"
#include "Odometry.h"
#include "log.h"

/*
 * Ported from the odometry branch (Colby Wise, Ethan Coon, April 2026). The
 * integration math and update flow are unchanged; only the storage moved from the
 * SD card to the EEPROM.
 *
 * Known gaps carried over from that branch, left for whoever builds this out:
 * TODO: distance is in motor revolutions. Multiply by the wheel circumference to get metres.
 * TODO: if MotorControllerPowerStatus stops arriving, update() keeps adding the last RPM it saw.
 * TODO: a failed read at boot returns 0, and the next update() saves that 0 over the real value.
 * TODO: every update() writes the same 4 bytes. At one write per 5 s that address wears out
 *       after about 1,400 powered-on hours (1M write cycles). Use a ring of slots and only
 *       write when the value has changed.
 * TODO: a power cut during the ~5 ms write cycle can leave a corrupt value. Store each
 *       record with a sequence number and CRC, and load the newest record whose CRC checks out.
 */

// Byte address of the odometer value in the EEPROM.
#define ODOMETRY_EEPROM_ADDRESS 0x0000u

Odometry::Odometry(EEPROM* eeprom) : _eeprom(eeprom) {
    distance_ = read_odometry_data();
    time_ = Clock::get_current_time();
}

void Odometry::update(uint32_t current_rpms) {
    uint32_t current_time = Clock::get_current_time();
    uint32_t elapsed_time = current_time - time_;
    time_ = current_time;

    distance_ += current_rpms * elapsed_time / 60000.0f; // unit is revolutions
    bool success = write_odometry_data(static_cast<uint32_t>(distance_));
    if (!success) {
        log_warn("ODOMETRY: failed to write odometry data");
    }
}

uint32_t Odometry::get_distance() {
    return static_cast<uint32_t>(distance_);
}

// Same 4-byte big-endian format the odometry branch wrote to odometry.log.
bool Odometry::write_odometry_data(uint32_t value) {
    uint8_t buffer[4] = {
        static_cast<uint8_t>((value >> 24) & 0xFF),
        static_cast<uint8_t>((value >> 16) & 0xFF),
        static_cast<uint8_t>((value >> 8) & 0xFF),
        static_cast<uint8_t>(value & 0xFF)
    };
    return _eeprom->write(ODOMETRY_EEPROM_ADDRESS, buffer, 4) == 0;
}

uint32_t Odometry::read_odometry_data() {
    uint8_t buffer[4];
    if (_eeprom->read(ODOMETRY_EEPROM_ADDRESS, buffer, 4) != 0) {
        log_warn("ODOMETRY: failed to read latest odometry data");
        return 0;
    }

    uint32_t value = (static_cast<uint32_t>(buffer[0]) << 24) |
                     (static_cast<uint32_t>(buffer[1]) << 16) |
                     (static_cast<uint32_t>(buffer[2]) << 8) |
                     static_cast<uint32_t>(buffer[3]);

    // A blank EEPROM reads all 0xFF. Treat it as 0, the same way the
    // odometry branch treated an empty odometry.log.
    if (value == 0xFFFFFFFFu) {
        return 0;
    }
    return value;
}
