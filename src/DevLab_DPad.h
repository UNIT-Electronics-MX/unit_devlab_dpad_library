/**
 * @file DevLab_DPad.h
 * @brief Driver for the UNIT DevLab D-Pad module (4 buttons S1-S4) over I2C.
 *
 * Provides debounced button reads, press/release edge detection, I2C address
 * management and module reset on top of the DevLab DDP protocol.
 *
 * @author Jonathan Mejorado
 * @organization UNIT Electronics MX
 */

#ifndef DEVLAB_DPAD_H
#define DEVLAB_DPAD_H

#pragma once

#include "DevLabDDP.h"
#include "DevLabDDPConsole.h"
#include "DevLab_I2C_Orchestrator.h"

class DevLab_DPad
{
public:
    /* Factory I2C address of the D-Pad module (STARTUP_I2C_ADDRESS), and the
     * address after resetFactoryAddress(). */
    static constexpr uint8_t DEFAULT_ADDRESS = 0x27U;
    static constexpr uint16_t DEVICE_ID = DevLabDDP::DEVICE_DPAD;

    /* Button masks (1 = pressed). Combine with | and test with &. */
    static constexpr uint8_t S1 = DevLabDDP::DPAD_S1;  /* PA0 */
    static constexpr uint8_t S2 = DevLabDDP::DPAD_S2;  /* PA1 */
    static constexpr uint8_t S3 = DevLabDDP::DPAD_S3;  /* PA2 */
    static constexpr uint8_t S4 = DevLabDDP::DPAD_S4;  /* PB5 */
    static constexpr uint8_t ALL = S1 | S2 | S3 | S4;

    explicit DevLab_DPad(TwoWire &wire = Wire, uint8_t address = DEFAULT_ADDRESS, uint32_t clock = 400000UL)
    : _bus(wire, clock), _ddp(_bus, DevLabDDP::DEVICE_DPAD), _address(address), _clock(clock) {}

    /* Start the bus and verify the module. A false result with busReady() true
     * means the module did not answer; later calls try to find it again. */
    bool begin();
    bool begin(uint8_t sdaPin, uint8_t sclPin, uint32_t clock = 400000UL);
    bool beginRecovered(uint8_t sdaPin, uint8_t sclPin, uint32_t timeoutUs = 20000, bool restart = false);

    /* Reads the debounced button snapshot into `buttons` (bitmask of S1..S4).
     * Returns false on an I2C error. */
    bool readButtons(uint8_t &buttons);

    /* Polling helpers: update() reads the module once and keeps the previous
     * snapshot, so wasPressed/wasReleased report edges between two update()
     * calls. On an I2C error it returns false, keeps state() and clears the
     * pending edges. */
    bool update();
    uint8_t state() const { return _state; }
    bool isPressed(uint8_t mask) const { return (_state & mask) == mask; }
    bool wasPressed(uint8_t mask) const { return ((_state & ~_previous) & mask) != 0U; }
    bool wasReleased(uint8_t mask) const { return ((_previous & ~_state) & mask) != 0U; }

    bool busReady() const { return _busReady; }

    /* True when the module has been verified. After an error it verifies the
     * module again, at most once every 500 ms. */
    bool isConnected() { return ensureVerified(); }

    const DevLabDDP::DeviceInfo &deviceInfo() const { return _info; }
    void printInfo(Print &out = Serial) const;

    /* I2C address management */

    /** Address this object currently talks to. */
    uint8_t address() const { return _address; }

    /** Talks to the module at another address. Does not change the module. */
    bool connect(uint8_t address);

    /**
     * Connects to the module even if its address was changed: tries the current
     * address first and otherwise searches the bus. Returns false when no
     * D-Pad, or more than one, is found. Do not use it with several D-Pads on
     * the same bus; give each object its own address instead.
     */
    bool locate();

    /** Address reported by the module. */
    bool readAddress(uint8_t &reportedAddress);

    /** Stores a new address (0x08..0x77) in the module, which restarts. */
    bool changeAddress(uint8_t newAddress);

    /**
     * Restores DEFAULT_ADDRESS and restarts the module. Returns false if
     * another device already uses that address.
     */
    bool resetFactoryAddress();

    /** Reports whether the module uses an address stored in Flash (true) or the
     *  factory address (false). */
    bool usingStoredAddress(bool &stored);

    /** Writes the addresses of the D-Pads on the bus into list. */
    uint8_t findDevices(uint8_t *list, uint8_t maxCount);

    /** Restarts the module and waits until it answers again. */
    bool restart();

    /* Old names, kept so existing sketches still build. */
    __attribute__((deprecated("use connect()")))
    bool setAddress(uint8_t address) { return connect(address); }
    __attribute__((deprecated("use restart()")))
    bool reset() { return restart(); }

    DevLabDDP::Master &protocol() { return _ddp; }
    DevLab_I2C_Orchestrator &bus() { return _bus; }

private:
    static constexpr uint16_t _kFactoryResetDelayMs = 100U;
    static constexpr uint16_t _kStatusDelayMs = 5U;
    static constexpr uint16_t _kRestartDelayMs = 300U;
    static constexpr uint32_t _kVerifyIntervalMs = 500U;

    /* Verifies the module at _address. The bus must be started. */
    bool verify();
    bool ensureVerified();
    /* One command followed by a read. A failure marks the module as unverified. */
    bool query(uint8_t command, uint8_t *data, uint8_t length, uint16_t delayMs);

    DevLab_I2C_Orchestrator _bus;
    DevLabDDP::Master _ddp;
    uint8_t _address;
    uint32_t _clock;
    uint32_t _lastVerifyMs = 0U;
    bool _busReady = false;
    bool _verified = false;
    uint8_t _state = 0U;
    uint8_t _previous = 0U;
    DevLabDDP::DeviceInfo _info;
};

#endif
