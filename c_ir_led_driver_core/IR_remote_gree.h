#ifndef IRremote_h
#define IRremote_h
#include <stdbool.h>
#include <stdlib.h>

//------------------------------------------------------------------------------
// Main functions for sending IR
//

// TODO voir la création de la structure !!!
// IRsend ();

typedef unsigned char uint8_t;
typedef unsigned long int uint64_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;

// Constants
// 发送调制信号的时间称为标记Mark，LED熄灭的时间称为空格space。
const uint16_t kGreeHdrMark = 9000; // 9ms 报头脉冲 HeaDeR
const uint16_t kGreeHdrSpace =
    4500; // < See #684 & real example in unit tests
          // 4.5ms报头空闲(不发送调制信号, led灯一般处于关闭状态)
const uint16_t kGreeBitMark =
    620;                             // 38khz信号的持续时间, 格力的信号不管发0还是1都是620us
const uint16_t kGreeOneSpace = 1600; // bit 1 所需要的不发送载波信号的时间
const uint16_t kGreeZeroSpace = 540; // bit 0 所需要的载波信号空闲的时间

const uint16_t kGreeMsgSpace =
    19980; // 消息段1和消息段2之间的时间间隔: 大概是20ms, \
                                这里写的是us为单位/< See #1508, #386, & Kelvinator  //码段之间的间隔

const uint8_t kGreeBlockFooter = 0b010;
const uint8_t kGreeBlockFooterBits = 3;
const uint16_t kGreeStateLength = 8; // 格力的数据帧 字节数

/// Native representation of a Gree A/C message.
// 共用体, 使不同变量共用同一块内存位置
typedef union
{
  uint8_t remote_state[8]; ///< The state in native IR code form
  struct
  {
    // Byte 0
    uint8_t Mode : 3;
    uint8_t Power : 1;
    uint8_t Fan : 2;
    uint8_t SwingAuto : 1;
    uint8_t Sleep : 1;
    // Byte 1
    uint8_t Temp : 4;
    uint8_t TimerHalfHr : 1;
    uint8_t TimerTensHr : 2;
    uint8_t TimerEnabled : 1;
    // Byte 2
    uint8_t TimerHours : 4;
    uint8_t Turbo : 1;
    uint8_t Light : 1;
    uint8_t ModelA : 1; // model==YAW1F
    uint8_t Xfan : 1;
    // Byte 3
    uint8_t : 2;
    uint8_t TempExtraDegreeF : 1;
    uint8_t UseFahrenheit : 1;
    uint8_t unknown1 : 4; // value=0b0101
    // Byte 4
    uint8_t SwingV : 4;
    uint8_t SwingH : 3;
    uint8_t : 1;
    // Byte 5
    uint8_t DisplayTemp : 2;
    uint8_t IFeel : 1;
    uint8_t unknown2 : 3; // value = 0b100
    uint8_t WiFi : 1;
    uint8_t : 1;
    // Byte 6
    uint8_t : 8;
    // Byte 7
    uint8_t : 2;
    uint8_t Econo : 1;
    uint8_t : 1;
    uint8_t Sum : 4;
  };
} GreeProtocol;

// Constants
const uint8_t kKelvinatorChecksumStart = 10;

const uint8_t kGreeAuto = 0;
const uint8_t kGreeCool = 1;
const uint8_t kGreeDry = 2;
const uint8_t kGreeFan = 3;
const uint8_t kGreeHeat = 4;

const uint8_t kGreeFanAuto = 0;
const uint8_t kGreeFanMin = 1;
const uint8_t kGreeFanMed = 2;
const uint8_t kGreeFanMax = 3;

const uint8_t kGreeMinTempC = 16; // Celsius
const uint8_t kGreeMaxTempC = 30; // Celsius
const uint8_t kGreeMinTempF = 61; // Fahrenheit
const uint8_t kGreeMaxTempF = 86; // Fahrenheit
const uint16_t kGreeTimerMax = 24 * 60;

const uint8_t kGreeSwingLastPos = 0b0000;
const uint8_t kGreeSwingAuto = 0b0001;
const uint8_t kGreeSwingUp = 0b0010;
const uint8_t kGreeSwingMiddleUp = 0b0011;
const uint8_t kGreeSwingMiddle = 0b0100;
const uint8_t kGreeSwingMiddleDown = 0b0101;
const uint8_t kGreeSwingDown = 0b0110;
const uint8_t kGreeSwingDownAuto = 0b0111;
const uint8_t kGreeSwingMiddleAuto = 0b1001;
const uint8_t kGreeSwingUpAuto = 0b1011;

const uint8_t kGreeDisplayTempOff = 0b00;     // 0
const uint8_t kGreeDisplayTempSet = 0b01;     // 1
const uint8_t kGreeDisplayTempInside = 0b10;  // 2
const uint8_t kGreeDisplayTempOutside = 0b11; // 3

void ir_send_gree_on();

uint8_t checksum(const uint8_t *block, const uint16_t length);

void sendGree(const uint8_t data[], const uint16_t nbytes,
              const uint16_t repeat);

void sendGenericBytes(const uint16_t headermark, const uint32_t headerspace,
                      const uint16_t onemark, const uint32_t onespace,
                      const uint16_t zeromark, const uint32_t zerospace,
                      const uint16_t footermark, const uint32_t gap,
                      const uint8_t *dataptr, const uint16_t nbytes,
                      const double frequency, const bool MSBfirst,
                      const uint16_t repeat, const double dutycycle);

void sendGenericBits(const uint16_t headermark, const uint32_t headerspace,
                     const uint16_t onemark, const uint32_t onespace,
                     const uint16_t zeromark, const uint32_t zerospace,
                     const uint16_t footermark, const uint32_t gap,
                     const uint32_t mesgtime, const uint64_t data,
                     const uint16_t nbits, const double frequency,
                     const bool MSBfirst, const uint16_t repeat,
                     const double dutycycle);

void sendData(uint16_t onemark, uint32_t onespace, uint16_t zeromark,
              uint32_t zerospace, uint64_t data, uint16_t nbits, bool MSBfirst);

void irsend_mark(unsigned int time);

void irsend_space(unsigned int time);

void irsend_enableIROut(double khz, double duty);

#endif // define IRremote_h
