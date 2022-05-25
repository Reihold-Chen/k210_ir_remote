#include <bsp.h>
#include <fpioa.h>
#include <pwm.h>
#include <sleep.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <uart.h>

#include "IR_remote_gree.h"

#define PWM_IO_OUT 13 // PWM使用哪个引脚输出, 宏定义以适应不同开发板
#define TIMER_PWM PWM_DEVICE_0
#define TIMER_PWM_CHN \
  PWM_CHANNEL_1 // PWM 共4个通道, 从0开始算, 使用1通道, 第二个
#define IO_FUNCTION_MAP \
  FUNC_TIMER0_TOGGLE2 // fpioa 每个定时器4个通道, 从1开始计,使用第二个

//// 红外通信 采用PIM(pulse-interval(间隔) modulation)调制.脉冲间隔调制
/*
We can obtain pulse modulation by varying how often the pulses occur. In PAM
and PWM, we always transmit the pulses at the same time interval, known
as the sampling interval. But in pulse interval-modulation (PIM), pulses can
occur more or less frequently than they do under conditions of no modulation.
调制脉冲发生的频率以达到导致不同bit的目的.
这样传输的原因可能是自然界的红外线的干扰. 具体而言, 通过控制脉冲发生的时间间隔,
调控发射红外脉冲的发射频率. 红外脉冲可通过pwm产生. Every pulse has the same
amplitude and the same duration, but the time interval between them changes.
When there is no modulation, the pulses emerge from the transmitter evenly
spaced with respect to time. 无信号的时候可以选择关闭红外发射管, 节能.

"1":
"0":

格力的消息头码
9000us 脉冲 + 4500us 空闲

两个码段的连接码
620us 脉冲 + 2000us 空闲
*/

void ir_send_gree_on()
{
  // io 引脚映射
  fpioa_set_function(PWM_IO_OUT, IO_FUNCTION_MAP);

  // 初始化PWM产生器
  irsend_enableIROut(38, 0.5);

  // 初始化协议
  GreeProtocol protocol_gree; // 控制消息

  // 默认值
  memset(protocol_gree.remote_state, 0, sizeof protocol_gree.remote_state);
  protocol_gree.unknown1 = 5;
  protocol_gree.unknown2 = 4;
  protocol_gree.ModelA = 1;

  // 修改值
  protocol_gree.Power = 1;
  protocol_gree.Fan = 1;
  protocol_gree.Mode = kGreeCool; //模式
  protocol_gree.Temp = 0b0100;    // 4 = 20 -16
  int safecelsius = 20;
  protocol_gree.TempExtraDegreeF = ((safecelsius * 2) & 1);
  protocol_gree.Fan = 1;
  protocol_gree.SwingAuto = 1;
  protocol_gree.SwingV = kGreeSwingAuto;
  protocol_gree.Sleep = 0;
  protocol_gree.Turbo = 0;

  protocol_gree.Sum = checksum(protocol_gree.remote_state, (uint16_t)8U);

  usleep(2000);

  for (i = 0; i < 10; i++)
  {
    sendGree(protocol_gree.remote_state, 8U, 0U); //发送数据
  }
}

// #TODO 移植esp8266的sendGeneric函数, 包括发送字节串的和发送比特流的
/// Send a Gree Heat Pump formatted message.
/// Status: STABLE / Working.
/// @param[in] data The message to be sent.
/// @param[in] nbytes The number of bytes of message to be sent.
/// @param[in] repeat The number of times the command is to be repeated.
void sendGree(const uint8_t data[], const uint16_t nbytes,
              const uint16_t repeat)
{
  if (nbytes < kGreeStateLength) // 8个字节  64bit
    return;                      // Not enough bytes to send a proper message.

  for (uint16_t r = 0; r <= repeat; r++)
  {
    // Block #1  消息块1
    sendGenericBytes(kGreeHdrMark, kGreeHdrSpace, // 报头
                     kGreeBitMark, kGreeOneSpace, kGreeBitMark, kGreeZeroSpace,
                     0, 0,                        // No Footer, not gap
                     data, 4, 38, false, 0, 0.5); // 14
    // Footer #1, 固定的
    sendGenericBits(0, 0, // No Header
                    kGreeBitMark, kGreeOneSpace, kGreeBitMark, kGreeZeroSpace,
                    kGreeBitMark, kGreeMsgSpace, 0U, 0b010, 3, 38, false, 0,
                    0.5); //14  \
                footmark , gap, msgtime \
                一个停止位, 带一个段间距kGreeMsgSpace

    // Block #2  消息块2
    sendGenericBytes(0, 0, // No Header for Block #2
                     kGreeBitMark, kGreeOneSpace, kGreeBitMark, kGreeZeroSpace,
                     kGreeBitMark, kGreeMsgSpace, data + 4, nbytes - 4, 38,
                     false, 0,
                     0.5); // 14  带一个停止位 kGreeBitMark
  }
}

//#TODO 移植sendData函数
// 发送字节流
/// Generic method for sending simple protocol messages.
/// @param[in] headermark Nr. of usecs for the led to be pulsed for the header
///   mark. A value of 0 means no header mark.
/// @param[in] headerspace Nr. of usecs for the led to be off after the header
///   mark. A value of 0 means no header space.
/// @param[in] onemark Nr. of usecs for the led to be pulsed for a '1' bit.
/// @param[in] onespace Nr. of usecs for the led to be fully off for a '1' bit.
/// @param[in] zeromark Nr. of usecs for the led to be pulsed for a '0' bit.
/// @param[in] zerospace Nr. of usecs for the led to be fully off for a '0' bit.
/// @param[in] footermark Nr. of usecs for the led to be pulsed for the footer
///   mark. A value of 0 means no footer mark.
/// @param[in] gap Nr. of usecs for the led to be off after the footer mark.
///   This is effectively the gap between messages. //这里是停止位的意思
///   A value of 0 means no gap space.
/// @param[in] dataptr Pointer to the data to be transmitted.
/// @param[in] nbytes Nr. of bytes of data to be sent.
/// @param[in] frequency The frequency we want to modulate at. (Hz/kHz)
/// @param[in] MSBfirst Flag for bit transmission order.
///   Defaults to MSB->LSB order.
/// @param[in] repeat Nr. of extra times the message will be sent.
///   e.g. 0 = 1 message sent, 1 = 1 initial + 1 repeat = 2 messages
/// @param[in] dutycycle Percentage duty cycle of the LED.
///   e.g. 25 = 25% = 1/4 on, 3/4 off.
///   If you are not sure, try 50 percent.
/// @note Assumes a frequency < 1000 means kHz otherwise it is in Hz.
///   Most common value is 38000 or 38, for 38kHz.
void sendGenericBytes(const uint16_t headermark, const uint32_t headerspace,
                      const uint16_t onemark, const uint32_t onespace,
                      const uint16_t zeromark, const uint32_t zerospace,
                      const uint16_t footermark, const uint32_t gap,
                      const uint8_t *dataptr, const uint16_t nbytes,
                      const double frequency, const bool MSBfirst,
                      const uint16_t repeat, const double dutycycle)
{
  // Setup
  // irsend_enableIROut(frequency, dutycycle);
  // We always send a message, even for repeat=0, hence '<= repeat'.
  for (uint16_t r = 0; r <= repeat; r++)
  {
    // Header
    if (headermark)
      irsend_mark(headermark);
    if (headerspace)
      irsend_space(headerspace);

    // Data
    for (uint16_t i = 0; i < nbytes; i++)
      sendData(onemark, onespace, zeromark, zerospace, *(dataptr + i), 8,
               MSBfirst);

    // Footer
    if (footermark)
      irsend_mark(footermark);
    irsend_space(gap);
  }
}

//#TODO 移植sendData函数
// 发送比特流, 核心函数都是调用了senddata 发送一个uint64_t 类型的数据
/// Generic method for sending simple protocol messages.
/// Will send leading or trailing(拖尾) 0's if the nbits is larger than the
/// number of bits in data.
/// @param[in] headermark Nr. of usecs for the led to be pulsed for the header
///   mark. A value of 0 means no header mark.
/// @param[in] headerspace Nr. of usecs for the led to be off after the header
///   mark. A value of 0 means no header space.
/// @param[in] onemark Nr. of usecs for the led to be pulsed for a '1' bit.
/// @param[in] onespace Nr. of usecs for the led to be fully off for a '1' bit.
/// @param[in] zeromark Nr. of usecs for the led to be pulsed for a '0' bit.
/// @param[in] zerospace Nr. of usecs for the led to be fully off for a '0' bit.
/// @param[in] footermark Nr. of usecs for the led to be pulsed(脉冲) for the
/// footer
///   mark. A value of 0 means no footer mark.
/// @param[in] gap Nr. of usecs for the led to be off after the footer mark.
///   This is effectively the gap between messages.
///   A value of 0 means no gap space.
/// @param[in] mesgtime Min. nr. of usecs a single message needs to be.
///   This is effectively the min. total length of a single message.
/// @param[in] data The data to be transmitted.
/// @param[in] nbits Nr. of bits of data to be sent.
/// @param[in] frequency The frequency we want to modulate at. (Hz/kHz)
/// @param[in] MSBfirst Flag for bit transmission order.
///   Defaults to MSB->LSB order.
/// @param[in] repeat Nr. of extra times the message will be sent.
///   e.g. 0 = 1 message sent, 1 = 1 initial + 1 repeat = 2 messages
/// @param[in] dutycycle Percentage duty cycle of the LED.
///   e.g. 25 = 25% = 1/4 on, 3/4 off.
///   If you are not sure, try 50 percent.
/// @note Assumes a frequency < 1000 means kHz otherwise it is in Hz.
///   Most common value is 38000 or 38, for 38kHz.
void sendGenericBits(const uint16_t headermark, const uint32_t headerspace,
                     const uint16_t onemark, const uint32_t onespace,
                     const uint16_t zeromark, const uint32_t zerospace,
                     const uint16_t footermark, const uint32_t gap,
                     const uint32_t mesgtime, const uint64_t data,
                     const uint16_t nbits, const double frequency,
                     const bool MSBfirst, const uint16_t repeat,
                     const double dutycycle)
{
  // Setup
  // irsend_enableIROut(frequency, dutycycle);

  // We always send a message, even for repeat=0, hence '<= repeat'.
  for (uint16_t r = 0; r <= repeat; r++)
  {
    // Header
    if (headermark)
      irsend_mark(headermark);
    if (headerspace)
      irsend_space(headerspace);

    // Data
    sendData(onemark, onespace, zeromark, zerospace, data, nbits, MSBfirst);

    // Footer
    if (footermark)
      irsend_mark(footermark);

    // gap
    irsend_space(gap);
  }
}

// #TODO send_data函数移植
/// Generic method for sending data that is common to most protocols.
/// Will send leading or trailing 0's if the nbits is larger than the number
/// of bits in data.
/// @param[in] onemark Nr. of usecs for the led to be pulsed for a '1' bit.
/// @param[in] onespace Nr. of usecs for the led to be fully off for a '1' bit.
/// @param[in] zeromark Nr. of usecs for the led to be pulsed for a '0' bit.
/// @param[in] zerospace Nr. of usecs for the led to be fully off for a '0' bit.
/// @param[in] data The data to be transmitted.
/// @param[in] nbits Nr. of bits of data to be sent.
/// @param[in] MSBfirst Flag for bit transmission order.
///   Defaults to MSB->LSB order.
void sendData(uint16_t onemark, uint32_t onespace, uint16_t zeromark,
              uint32_t zerospace, uint64_t data, uint16_t nbits,
              bool MSBfirst)
{
  if (nbits == 0) // If we are asked to send nothing, just return.
    return;
  if (MSBfirst)
  { // Send the MSB first.
    // Send 0's until we get down to a bit size we can actually manage.
    while (nbits > sizeof(data) * 8)
    {
      irsend_mark(zeromark);
      irsend_space(zerospace);
      nbits--;
    }
    // Send the supplied data.
    for (uint64_t mask = 1ULL << (nbits - 1); mask; mask >>= 1)
      if (data & mask)
      { // Send a 1
        irsend_mark(onemark);
        irsend_space(onespace);
      }
      else
      { // Send a 0
        irsend_mark(zeromark);
        irsend_space(zerospace);
      }
  }
  else
  { // Send the Least Significant Bit (LSB) first / MSB last.
    for (uint16_t bit = 0; bit < nbits; bit++, data >>= 1)
      if (data & 1)
      { // Send a 1
        irsend_mark(onemark);
        irsend_space(onespace);
      }
      else
      { // Send a 0
        irsend_mark(zeromark);
        irsend_space(zerospace);
      }
  }
}

//+=============================================================================
// Sends an IR mark for the specified number of microseconds(us).
// The mark output is modulated at the PWM frequency.
//
void irsend_mark(unsigned int time)
{
  // 使能输出pwm
  pwm_set_enable(TIMER_PWM, TIMER_PWM_CHN, 1);

  // 控制pwm载波输出的时间, 格力的遥控time应该是620us
  if (time > 0)
    usleep(time);
  pwm_set_enable(TIMER_PWM, TIMER_PWM_CHN, 0);
}

//+=============================================================================
// Leave pin off for time (given in microseconds)
// Sends an IR space for the specified number of microseconds.
// A space is no output, so the PWM output is disabled.

void irsend_space(unsigned int time)
{
  // 关闭pwm输出
  pwm_set_enable(TIMER_PWM, TIMER_PWM_CHN, 0);

  // 控制pwm载波空闲的时间, 时间应该是us
  if (time > 0)
    usleep(time);
}

//+=============================================================================
// 配置PWM输出端口, 设置频率, 占空比为50%
// Enables IR output.  The khz value controls the modulation frequency in
// kilohertz. The IR output will be on pin 3 (OC2B). This routine is designed
// for 36-40KHz; if you use it for other values, it's up to you to make sure it
// gives reasonable results.  (Watch out for overflow / underflow / rounding.)
// TIMER2 is used in phase-correct PWM mode, with OCR2A controlling the
// frequency and OCR2B controlling the duty cycle. There is no prescaling, so
// the output frequency is 16MHz / (2 * OCR2A) To turn the output on and off, we
// leave the PWM running, but connect and disconnect the output pin. A few hours
// staring at the ATmega documentation and this will all make sense. See my
// Secrets of Arduino PWM at
// http://arcfn.com/2009/07/secrets-of-arduino-pwm.html for details.

void irsend_enableIROut(double khz, double duty)
{
  // 设置pwm功能的输出引脚为 PWM_IO_OUT
  // fpioa的timer_toggle从1开始算, toggle2对应pwm api的定时器的timer_channal1
  /*
  pwm api:
    P W M _ D E V I C E _ 0 ,
    P W M _ D E V I C E _ 1 ,
    P W M _ D E V I C E _ 2 ,

 t y p e d e f e n u m _ p w m _ c h a n n e l _ n u m b e r
{
P W M _ C H A N N E L _ 0 ,
P W M _ C H A N N E L _ 1 ,
P W M _ C H A N N E L _ 2 ,
P W M _ C H A N N E L _ 3 ,
P W M _ C H A N N E L _ M A X ,
} p w m _ c h a n n e l _ n u m b e r _ t ;


    fpioa api:
  F U N C _ T I M E R 0 _ T O G G L E 1 = 190 , /∗ ! < T I M E R 0 T o g g l e
  O u t p u t 1 ∗/ F U N C _ T I M E R 0 _ T O G G L E 2 = 191 , /∗ ! < T I M E
  R 0 T o g g l e O u t p u t 2 ∗/ F U N C _ T I M E R 0 _ T O G G L E 3 = 192 ,
  /∗ ! < T I M E R 0 T o g g l e O u t p u t 3 ∗/ F U N C _ T I M E R 0 _ T O G
  G L E 4 = 193 , /∗ ! < T I M E R 0 T o g g l e O u t p u t 4 ∗/

    F U N C _ T I M E R 1 _ T O G G L E 1 = 194 , /∗ ! < T I M E R 1 T o g g l e
  O u t p u t 1 ∗/ F U N C _ T I M E R 1 _ T O G G L E 2 = 195 , /∗ ! < T I M E
  R 1 T o g g l e O u t p u t 2 ∗/ F U N C _ T I M E R 1 _ T O G G L E 3 = 196 ,
  /∗ ! < T I M E R 1 T o g g l e O u t p u t 3 ∗/ F U N C _ T I M E R 1 _ T O G
  G L E 4 = 197 , /∗ ! < T I M E R 1 T o g g l e O u t p u t 4 ∗/

    F U N C _ T I M E R 2 _ T O G G L E 1 = 198 , /∗ ! < T I M E R 2 T o g g l e
  O u t p u t 1 ∗/ F U N C _ T I M E R 2 _ T O G G L E 2 = 199 , /∗ ! < T I M E
  R 2 T o g g l e O u t p u t 2 ∗/ F U N C _ T I M E R 2 _ T O G G L E 3 = 200 ,
  /∗ ! < T I M E R 2 T o g g l e O u t p u t 3 ∗/ F U N C _ T I M E R 2 _ T O G
  G L E 4 = 201 , /∗ ! < T I M E R 2 T o g g l e O u t p u t 4 ∗/
  */

  // 初始化pwm0
  pwm_init(PWM_DEVICE_0);

  // 设置pwm的频率和占空比
  int fre = pwm_set_frequency(TIMER_PWM, TIMER_PWM_CHN, khz * 1000, duty);
  char str[30];
  itoa(fre, str, 10);
  uart_send_data(UART_DEVICE_3, str, strlen(str));
  uart_send_data(UART_DEVICE_3, "\n", 1);
}

/// Calculate the checksum for a given block of state.
/// @param[in] block A pointer to a block to calc the checksum of.
/// @param[in] length Length of the block array to checksum.
/// @return The calculated checksum value.
/// @note Many Bothans died to bring us this information.
uint8_t checksum(const uint8_t *block, const uint16_t length)
{
  uint8_t sum = kKelvinatorChecksumStart;
  // Sum the lower half of the first 4 bytes of this block.
  for (uint8_t i = 0; i < 4 && i < length - 1; i++, block++)
    sum += (*block & 0b1111);
  // then sum the upper half of the next 3 bytes.
  for (uint8_t i = 4; i < length - 1; i++, block++)
    sum += (*block >> 4);
  // Trim it down to fit into the 4 bits allowed. i.e. Mod 16.
  return sum & 0b1111;
}
