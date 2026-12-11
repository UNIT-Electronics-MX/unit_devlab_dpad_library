/**
 * @file DevLab_DPad.cpp
 * @brief Implementation of the UNIT DevLab D-Pad module driver.
 *
 * @author Jonathan Mejorado
 * @organization UNIT Electronics MX
 */

#include "DevLab_DPad.h"

static bool validAddress(uint8_t address) {
    return address >= 0x08U && address <= 0x77U;
}

bool DevLab_DPad::begin() {
    _verified = false;
    _bus.setClock(_clock);
    _busReady = _bus.begin();
    return _busReady && verify();
}

bool DevLab_DPad::begin(uint8_t sdaPin, uint8_t sclPin, uint32_t clock) {
    _verified = false;
    _clock = clock;
    _bus.setClock(_clock);
    _busReady = _bus.begin(sdaPin, sclPin);
    return _busReady && verify();
}

bool DevLab_DPad::beginRecovered(uint8_t sdaPin, uint8_t sclPin, uint32_t timeoutUs, bool restart) {
    _verified = false;
    _bus.setClock(_clock);
    _busReady = _bus.beginRecovered(sdaPin, sclPin, timeoutUs, restart);
    return _busReady && verify();
}

bool DevLab_DPad::verify() {
    _lastVerifyMs = millis();
    return (_verified = _ddp.matchesExpectedDevice(_address, &_info));
}

bool DevLab_DPad::ensureVerified() {
    if (_verified) return true;
    if (!_busReady) return false;
    if (millis() - _lastVerifyMs < _kVerifyIntervalMs) return false;
    return verify();
}

bool DevLab_DPad::query(uint8_t command, uint8_t *data, uint8_t length, uint16_t delayMs) {
    if (_ddp.readCommand(_address, command, data, length, delayMs)) return true;
    _verified = false;
    return false;
}

void DevLab_DPad::printInfo(Print &out) const {
    DevLabDDP::printDeviceInfo(out, _address, _info, _ddp.expectedDeviceId());
}

bool DevLab_DPad::readButtons(uint8_t &buttons) {
    if (!ensureVerified()) return false;
    int16_t value = _ddp.readButtons(_address);
    if (value < 0) {
        _verified = false;
        return false;
    }
    buttons = (uint8_t)value;
    return true;
}

bool DevLab_DPad::update() {
    uint8_t buttons;
    if (!readButtons(buttons)) {
        _previous = _state;
        return false;
    }
    _previous = _state;
    _state = buttons;
    return true;
}

bool DevLab_DPad::connect(uint8_t address) {
    if (!validAddress(address)) return false;
    _address = address;
    _verified = false;
    return _busReady && verify();
}

uint8_t DevLab_DPad::findDevices(uint8_t *list, uint8_t maxCount) {
    uint8_t total = 0U;
    if (!_busReady) return 0U;
    for (uint8_t address = 0x08U; address <= 0x77U && total < maxCount; ++address) {
        if (_bus.ping(address) && _ddp.matchesExpectedDevice(address)) {
            list[total++] = address;
        }
    }
    return total;
}

bool DevLab_DPad::locate() {
    if (connect(_address)) return true;

    /* Adopt a D-Pad found on the bus only when there is no ambiguity. */
    uint8_t found[2];
    if (findDevices(found, 2U) != 1U) return false;
    return connect(found[0]);
}

bool DevLab_DPad::changeAddress(uint8_t newAddress) {
    if (!validAddress(newAddress) || !ensureVerified()) return false;
    if (newAddress == _address) return true;
    if (_bus.ping(newAddress)) return false;

    /* The module may have stored the address even if an acknowledgement was
     * lost, so check the new address before reporting a failure. */
    bool changed = _ddp.setI2cAddress(_address, newAddress);
    if (!changed) changed = _ddp.matchesExpectedDevice(newAddress);
    return changed && connect(newAddress);
}

bool DevLab_DPad::resetFactoryAddress() {
    if (!ensureVerified()) return false;

    /* Another device at the factory address would collide. */
    if (_address != DEFAULT_ADDRESS && _bus.ping(DEFAULT_ADDRESS)) return false;

    /* Bits 4..7 of the acknowledgement carry the button state. */
    uint8_t ack = 0U;
    if (!query(CMD_RESET_FACTORY, &ack, 1U, _kFactoryResetDelayMs) ||
        (ack & 0x0FU) != RESP_FACTORY_RESET) {
        return false;
    }

    /* The restored address takes effect after a restart. */
    if (!_ddp.reset(_address)) return false;
    delay(_kRestartDelayMs);
    return connect(DEFAULT_ADDRESS);
}

bool DevLab_DPad::usingStoredAddress(bool &stored) {
    if (!ensureVerified()) return false;
    uint8_t status = 0xFFU;
    if (!query(CMD_GET_I2C_STATUS, &status, 1U, _kStatusDelayMs) || status > 1U) {
        return false;
    }
    stored = status == 1U;
    return true;
}

bool DevLab_DPad::restart() {
    if (!ensureVerified() || !_ddp.reset(_address)) return false;
    _verified = false;
    _state = 0U;
    _previous = 0U;
    delay(_kRestartDelayMs);
    return verify();
}

bool DevLab_DPad::readAddress(uint8_t &reportedAddress) {
    return ensureVerified() && _ddp.getI2cAddress(_address, reportedAddress);
}
