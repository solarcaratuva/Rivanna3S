#include "log.h"
#include "CanInterface.h"
#include "pindef.h"
#include "../../Common/Drivers/Inc/SPI.h"
#include "SD.h"
#include "task.h"
#include "heartbeat.h"
#include <cstdio>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "timers.h"
#include "pinmap.h"
#include "peripheralmap.h"
#include "DigitalIn.h"
#include "DigitalOut.h"
#include "UART.h"
#include "AnalogIn.h"
#include "Timeout.h"
#include "Clock.h"
#include "thread.h"
#include "Timeout.h"
#include "lock.h"
#include "UartCobs.h"
#include "FaultHandler.h"
#include "MotorControllerCanStructs.h"
#include "EEPROM.h"
#include "fatfs_sd.h"
#include "Odometry.h"


#define LOG_LEVEL DEBUG_LVL
#define ODOMETRY_LOG_INTERVAL_MS 5000

CanInterface main_can = CanInterface(CAN_TX, CAN_RX, CAN_STBY, 250000, CanNetwork::Main);
uint16_t rpm = 0;
Thread odometry_thread;
Lock odometry_lock;
static SdCard* global_sd_card = nullptr;
static EEPROM* global_eeprom = nullptr;

#define RADIO_QUEUE_DEPTH 32

static UART radio_uart(RADIO_TX, RADIO_RX, 9600);
static UartCobs radio(&radio_uart);
static FiniteQueue radio_queue(RADIO_QUEUE_DEPTH, sizeof(SerializedCanMessage));
static Thread radio_thread;


/**
 * @brief Forward a received CAN message over the radio link via COBS-framed UART
 *
 * Packet format:
 *   [0..1]  Message ID  (2 bytes, big-endian)
 *   [2..N]  Message data (1-8 bytes, copied from the CAN frame)
 *
 * Registered as the CanInterface "always" callback so every message
 * received on the bus is transparently forwarded to the radio.
 *
 * @param msg The raw CAN frame received by the CanInterface
 */
void radio_send(const SerializedCanMessage &msg)
{
    uint8_t buf[10];

    buf[0] = static_cast<uint8_t>(msg.id >> 8);
    buf[1] = static_cast<uint8_t>(msg.id & 0xFF);

    uint8_t data_len = (msg.len <= 8) ? msg.len : 8;
    for (uint8_t i = 0; i < data_len; i++) {
        buf[2 + i] = msg.data[i];
    }

    radio.write(buf, 2 + data_len);
}

void radio_forward_thread()
{
    SerializedCanMessage msg{};
    while (true) {
        if (radio_queue.get(&msg) == 0) {   // blocks until a frame arrives
            radio_send(msg);
        }
    }
}

void handle_all_messages(const SerializedCanMessage &msg) {
    SerializedCanMessage copy = msg;

    // Check for faults
    FaultHandler::check_for_any_faults(msg);
    // 1. hand the message to the radio thread
    int queue_ret = radio_queue.append_to_back(&copy, 0);
    if (queue_ret == -2) {
        log_warn("Radio queue full; frame not forwarded");
    }
    // 2. send message over LTE

    // SD card is handled automatically through the log system
}

void handle_motor_controller_power_status(const SerializedCanMessage &msg) {
    MotorControllerPowerStatus status{};
    status.deserialize(&msg);
    odometry_lock.lock();
    rpm = status.motor_rpm;
    odometry_lock.unlock();
}

void missed_heartbeat_callback() {
    log_fault("missed heartbeat callback func xxxx");
}

void log_odometry() {
    Odometry odometry(global_eeprom);

    Clock clock;
    while (true) {
        odometry_lock.lock();
        odometry.update(rpm);
        odometry_lock.unlock();

        // TODO(DBC): send the distance once OdometryData is finalised in Rivanna3S.dbc.
        // The odometry branch did:
        //     OdometryData msg{};
        //     msg.distance = odometry.get_distance();
        //     main_can.write(&msg);
        // and the field names and units now depend on the new DBC.
        clock.sleep_since(ODOMETRY_LOG_INTERVAL_MS);
    }
}

void app_main() {
    log_configure(LOG_LEVEL, LOG_TX, LOG_RX, 921600);
    log_info("Telemetry Board starting up...");

    // HeartbeatSafetySystem::setup(&main_can, missed_heartbeat_callback, Node::TelemetryBoard);
    
    // fatfs_sd.cpp owns the SPI2 object; SPI::findSPIPins() won't let a second one claim the bus.
    static SdCard sd_card(SD_get_spi());
    global_sd_card = &sd_card;
    sd_card.attach_to_log();

    // The EEPROM shares SPI2 with the SD card, so it uses the SD driver's SPI object.
    static EEPROM eeprom(SD_get_spi(), EEPROM_SELECT, EEPROM_WRITE, EEPROM_HOLD);
    global_eeprom = &eeprom;

    odometry_thread.start(log_odometry);
    
    main_can.register_always_callback(handle_all_messages);
    main_can.register_callback(MotorControllerPowerStatus::get_message_ID(), handle_motor_controller_power_status);
    radio_thread.start(radio_forward_thread);

    Clock::sleep_forever();
}
