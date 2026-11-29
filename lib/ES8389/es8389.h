/*
 *
 *  es8389.h
 *
 */

#pragma once
#include <Arduino.h>
#include <Wire.h>

namespace {
#define ANSI_ESC_RESET   "\033[0m"
#define ANSI_ESC_BLACK   "\033[30m"
#define ANSI_ESC_RED     "\033[31m"
#define ANSI_ESC_GREEN   "\033[32m"
#define ANSI_ESC_YELLOW  "\033[33m"
#define ANSI_ESC_BLUE    "\033[34m"
#define ANSI_ESC_MAGENTA "\033[35m"
#define ANSI_ESC_CYAN    "\033[36m"
#define ANSI_ESC_WHITE   "\033[37m"
} // namespace





class ES8389 {

#define ES8389_RESET       0x00
#define ES8389_MASTER_MODE 0x01
#define ES8389_MASTER_CLK  0x02
#define ES8389_CLK_OFF1    0x03

#define ES8389_DAC_FORMAT 0x40
#define ES8389_DAC_MISC   0x43
#define ES8389_DAC_INV    0x45
#define ES8389_DACL_VOL   0x46
#define ES8389_DACR_VOL   0x47

#define ES8389_VMID     0x60
#define ES8389_ANA_CTL1 0x61
#define ES8389_ANA_VSEL 0x62
#define ES8389_ANA_CTL2 0x63
#define ES8389_HPSW     0x69
#define ES8389_LOW_POWER1     0x6B

#define ES8389_ISO_CTL  0xF3
#define ES8389_CHIP_ID1 0xFD
#define ES8389_CHIP_ID0 0xFE

  public:
    ES8389();
    ~ES8389();

    bool begin(TwoWire* twi, uint8_t address = 0x10);

    bool setSampleRate(uint32_t sample_rate);
    bool setVolume(uint8_t volume);

    uint8_t getVolume() { return m_volume; }
    void registerdump();

  private:
    TwoWire* m_twi = nullptr;
    uint8_t  m_address = 0x10;
    uint8_t  m_volume = 0;
    uint32_t m_sampleRate = 0;
    bool m_dacReady = false;

    bool writeReg(uint8_t reg, uint8_t value);
    bool readReg(uint8_t reg, uint8_t* value);
    bool updateReg(uint8_t reg, uint8_t mask, uint8_t value);

    bool startDAC();
    bool checkChipID();
    bool reset();
    bool initDAC();
    void dumpState(const char* label);
  };