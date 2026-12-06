#ifndef ODOMETRY_H
#define ODOMETRY_H

#include <stdint.h>
#include "EEPROM.h"


class Odometry {
    public:
        Odometry(EEPROM* eeprom);
        void update(uint32_t current_rpms);
        uint32_t get_distance();
    private:
        // Storage helpers. These replace SdCard::write_odometry_data and
        // SdCard::read_odometry_data_file from the odometry branch.
        bool write_odometry_data(uint32_t value);
        uint32_t read_odometry_data();

        EEPROM* _eeprom;
        float distance_;
        uint32_t time_;
};

#endif
