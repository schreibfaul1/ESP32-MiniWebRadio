/*
 *
 *  es8389.cpp
 *  Created on: 29.11.2026
 *  Updated on:
 *
 */

#include "es8389.h"

ES8389::ES8389() {
    ;
}

ES8389::~ES8389() {
    ;
}

bool ES8389::begin(TwoWire* twi, uint8_t address) {

    if (!twi) return false;

    m_twi = twi;
    m_address = address;

    // Chip-ID überprüfen
    if (!checkChipID()) {
        printf("[%s:%i]" ANSI_ESC_RED " ES8389: Chip-ID verification failed!" ANSI_ESC_RESET "\n", __FILE__, __LINE__);
        m_twi = nullptr;
        return false;
    }

    // DVDD-Register freigeben
    if (!writeReg(ES8389_ISO_CTL, 0x00)) {
        printf("[%s:%i]" ANSI_ESC_RED " ES8389: Register unlock failed!" ANSI_ESC_RESET "\n", __FILE__, __LINE__);
        m_twi = nullptr;
        return false;
    }

    if (!reset()) {
        printf("[%s:%i]" ANSI_ESC_RED " ES8389: Reset failed!" ANSI_ESC_RESET "\n", __FILE__, __LINE__);
        m_twi = nullptr;
        return false;
    }

    writeReg(ES8389_ISO_CTL, 0x38);

    // DAC initialisieren
    if (!initDAC()) {
        printf("[%s:%i]" ANSI_ESC_RED " ES8389: DAC initialization failed!" ANSI_ESC_RESET "\n", __FILE__, __LINE__);
        m_twi = nullptr;
        return false;
    }

    if (!startDAC()) {
        printf("[%s:%i]" ANSI_ESC_RED " ES8389: DAC start failed" ANSI_ESC_RESET "\n", __FILE__, __LINE__);
        return false;
    }

    m_sampleRate = 0;
    m_volume = 0;
    m_dacReady = true;

    setVolume(100);
    updateReg(0x40, 0x03, 0x00);

    writeReg(0x00, 0x00);
    writeReg(0x03, 0xC3);
    writeReg(0x00, 0x01);

    printf("[%s:%i]" ANSI_ESC_GREEN " ES8389: Initialization successful" ANSI_ESC_RESET "\n", __FILE__, __LINE__);

    return true;
}

bool ES8389::startDAC() {

    if (!writeReg(0x4D, 0x00)) return false;

    if (!updateReg(0x69, 0x20, 0x20)) return false;

    if (!writeReg(0x61, 0xF9)) return false;
    if (!writeReg(0x64, 0x8F)) return false;

    if (!writeReg(0x10, 0xE0)) return false;
    if (!writeReg(0x00, 0x01)) return false;
    if (!writeReg(0x03, 0xC3)) return false;

    if (!writeReg(0x24, 0x6A)) return false;
    if (!writeReg(0x25, 0x0A)) return false;

    return true;
}

bool ES8389::setSampleRate(uint32_t sample_rate) {

    if (!m_dacReady) return false;

    struct ClockConfig {
        uint32_t sampleRate;
        uint8_t  reg04;
        uint8_t  reg05;
        uint8_t  reg06;
        uint8_t  reg07;
        uint8_t  reg08;
        uint8_t  reg09;
        uint8_t  reg0A;
        uint8_t  reg43;
    };

    static const ClockConfig configs[] = {
        // SampleRate, 04,   05,   06,   07,   08,   09,   0A,   43
        {44100, 0x00, 0x51, 0x00, 0xC0, 0x10, 0xC1, 0x80, 0x00},
        {48000, 0x00, 0x51, 0x04, 0xC0, 0x10, 0xC1, 0x80, 0x00},
        {96000, 0x00, 0x41, 0x00, 0xD0, 0x10, 0xD1, 0x80, 0x80},
    };

    const ClockConfig* cfg = nullptr;

    for (const auto& c : configs) {
        if (c.sampleRate == sample_rate) {
            cfg = &c;
            break;
        }
    }

    if (!cfg) { return false; }

    // Clock manager
    if (!writeReg(0x04, cfg->reg04)) return false;
    if (!writeReg(0x05, cfg->reg05)) return false;
    if (!writeReg(0x06, cfg->reg06)) return false;
    if (!writeReg(0x07, cfg->reg07)) return false;
    if (!writeReg(0x08, cfg->reg08)) return false;
    if (!writeReg(0x09, cfg->reg09)) return false;
    if (!writeReg(0x0A, cfg->reg0A)) return false;

    if (!updateReg(0x0F, 0xC0, 0x00)) return false;
    if (!writeReg(0x11, 0x00)) return false;

    m_sampleRate = sample_rate;
    // printf("[%s:%i]" ANSI_ESC_GREEN " ES8389: Sample rate set to %lu Hz" ANSI_ESC_RESET "\n", __FILE__, __LINE__, sample_rate);
    return true;
}

bool ES8389::setVolume(uint8_t volume) {
    if (!m_dacReady || volume > 100) return false;

    // 0 ... 100 % auf 0x00 ... 0xBF abbilden
    uint8_t regValue = (uint16_t)volume * 0xBF / 100;

    if (!writeReg(0x46, regValue)) return false;
    if (!writeReg(0x47, regValue)) return false;

    m_volume = volume;
    printf("[%s:%i]" ANSI_ESC_GREEN " volume %u" ANSI_ESC_RESET "\n", __FILE__, __LINE__, m_volume);

    // DAC links und rechts unmute
    if (!updateReg(0x40, 0x03, 0x00)) { //
        printf("[%s:%i]" ANSI_ESC_RED " ES8389: DAC unmute failed" ANSI_ESC_RESET "\n", __FILE__, __LINE__);
    }

    return true;
}

bool ES8389::writeReg(uint8_t reg, uint8_t value) {

    m_twi->beginTransmission(m_address);
    m_twi->write(reg);
    m_twi->write(value);

    return m_twi->endTransmission() == 0;
}

//--------------------------------------------------

bool ES8389::readReg(uint8_t reg, uint8_t* value) {

    m_twi->beginTransmission(m_address);
    m_twi->write(reg);
    if (m_twi->endTransmission(false) != 0) return false;
    if (m_twi->requestFrom(m_address, (uint8_t)1) != 1) return false;
    *value = m_twi->read();
    vTaskDelay(2);
    return true;
}

bool ES8389::checkChipID() {

    uint8_t id1 = 0;
    uint8_t id0 = 0;

    if (!readReg(0xFD, &id1)) return false;
    if (!readReg(0xFE, &id0)) return false;
    return (id1 == 0x83 && id0 == 0x89);
}

bool ES8389::initDAC() {

    // DAC analog initialization
    if (!writeReg(ES8389_DAC_INV, 0x03)) return false;

    if (!writeReg(ES8389_VMID, 0x2A)) return false;
    if (!writeReg(ES8389_ANA_CTL1, 0xC9)) return false; // 0xE9 only left channel
    if (!writeReg(ES8389_ANA_VSEL, 0x4F)) return false;
    if (!writeReg(ES8389_ANA_CTL2, 0x06)) return false;
    if (!writeReg(ES8389_LOW_POWER1, 0x00)) return false;

    // I2S, 32 Bit, left and right DAC muted
    if (!writeReg(ES8389_DAC_FORMAT, 0x83)) return false;

    // Initial volume: minimum
    if (!writeReg(ES8389_DACL_VOL, 0x00)) return false;
    if (!writeReg(ES8389_DACR_VOL, 0x00)) return false;

    // Select BCLK as internal clock source (no MCLK)
    if (!updateReg(ES8389_MASTER_CLK, 0xC0, 0x40)) return false;

    // Slave mode
    if (!updateReg(ES8389_MASTER_MODE, 0x01, 0x00)) return false;

    // Beide analogen DAC-Ausgänge einschalten
    if (!updateReg(0x69, 0xC0, 0x00)) { //
        printf("[%s:%i]" ANSI_ESC_RED " ES8389: DAC analog enable failed" ANSI_ESC_RESET "\n", __FILE__, __LINE__);
    }

    return true;
}

bool ES8389::reset() {

    if (!writeReg(0xF3, 0x00)) return false;
    if (!writeReg(0x00, 0x7E)) return false;
    if (!writeReg(0xF3, 0x38)) return false;

    return true;
}

bool ES8389::updateReg(uint8_t reg, uint8_t mask, uint8_t value) {

    uint8_t data;

    if (!readReg(reg, &data)) return false;

    data = (data & ~mask) | (value & mask);

    return writeReg(reg, data);
}

void ES8389::registerdump() {
    for (uint i = 0x00; i <= 0xFF; i++) {
        uint8_t x = 0;
        readReg(i, &x);
        if (i == 0x10 || i == 0xF1 || i == 0xF4) log_i("ES8389: reg 0x%02X: 0x%02X  ", i, x);
        vTaskDelay(3);
    }
}
//-----------------------------------------------------------------------------------------------------------------------------------------
void ES8389::dumpState(const char* label) {
    uint8_t f1 = 0;
    uint8_t f4 = 0;
    uint8_t f43 = 0;
    uint8_t f10 = 0;

    readReg(0xF1, &f1);
    readReg(0xF4, &f4);
    readReg(0xF4, &f43);
    readReg(0xF4, &f10);

    log_i("%s: 0xF1=0x%02X, 0xF4=0x%02X, 0x43 = 0x%02X, 0x10 = 0x%02X", label, f1, f4, f43, f10);
}