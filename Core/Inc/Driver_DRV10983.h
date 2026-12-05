#ifndef DRIVER_DRV10983_H
#define DRIVER_DRV10983_H
#include <stdbool.h>

#endif /* DRIVER_DRV10983_H */

#include <stdint.h>
/*
 * Copyright 2026 Billy-SpaceTeam
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*Driver X -> PA15
 *Driver Y -> PB3
 *Driver Z -> PB10
 */

/* Minimum PWM Duty Cycle Requirement for Different PWM Frequency to Exit Sleep Condition*/
/*0,1 to 0,5 -> 14%
 *0,5 to 1 -> 11%
 *1 to 50 -> 9%
 *50 to 100 -> 4%
 *100 -> 3,5 %
*/

#define DRV10983_ADDR 0x52 //7 bit << 1 ecriture
#define I2C_TIMEOUT 100

#define Freq_PWM 20000 //0,1kHz à 100kHz

#define PWM_ENABLE false
#define ANALOG_ENABLE false
#define I2C_ENABLE true

/* READ ONLY */
#define FAULT_REG 0x00
#define MOTOR_SPEED 0x01
#define MOTOR_PERIOD 0x02
#define MOTOR_KIT 0x03
#define MOTO_CURRENT 0x04
#define IPD_POS 0x05 // + supply voltage
#define SPEED_CMD 0x06 // + spd Cmd Buffer
#define ANALOG_IN_LVL 0x07
#define DEVICE_ID 0x08 // + Revision ID

/* CONTROL */
#define SPEED_CTRL 0x30
#define EEPROM_PROG_1 0x31
#define EEPROM_PROG_2 0x32
#define EEPROM_PROG_3 0x33
#define EEPROM_PROG_4 0x34
#define EEPROM_PROG_5 0x35
#define EEPROM_PROG_6 0x36
#define EECTRL 0x60

/* EEPROM */
#define CONFIG_1 0x90 // DEFAULT VALUE 0x1048
#define CONFIG_2 0x91 // DEFAULT VALUE 0x2F3B
#define CONFIG_3 0x92 // DEFAULT VALUE 0x0050
#define CONFIG_4 0x93 // DEFAULT VALUE 0x1B8A
#define CONFIG_5 0x94 // DEFAULT VALUE 0x3FAF
#define CONFIG_6 0x95 // DEFAULT VALUE 0x3C43
#define CONFIG_7 0x96 // DEFAULT VALUE 0xà16A

typedef struct
{
 uint16_t SPEED;
 uint16_t PERIOD;
 uint16_t MOTOR_KT;
 uint16_t CURRENT;
 uint16_t IPD_POSITION;
 uint16_t SUPPLY_VOLTAGE;
 uint16_t ANALOG_IN_LVL;
 uint16_t SPEED_CMD;
 uint16_t SPEED_CMD_BUFFER;
} drv10983_data_t;

typedef enum {
 DRV10983_OK       = 0x00,
 DRV10983_ERROR    = 0x01,
 DRV10983_BUSY     = 0x02,
 DRV10983_TIMEOUT  = 0x03
} DRV10983_Status_t;

extern drv10983_data_t drv10983_dev;

/**
 * @brief  Check I2C sensor and write parameters
 * @note   Check register DRV10983_ADDR (0x52)
 */
DRV10983_Status_t DRV_Init();

/**
 * @brief  Reads motor speed from DRV10983 via I2C
 * @note   Reads MOTOR_SPEED register (0x01)
 * @retval Motor speed value (RPM or ticks depending on configuration)
 */
DRV10983_Status_t DRV_Read_SPEED();

/**
 * @brief  Reads motor speed from DRV10983 via I2C
 * @note   Reads MOTOR_SPEED register (0x01)
 * @retval Motor speed value (RPM or ticks depending on configuration)
 */
DRV10983_Status_t DRV_Read_PERIOD(); //us *10

/**
 * @brief  Reads motor speed from DRV10983 via I2C
 * @note   Reads MOTOR_SPEED register (0x01)
 * @retval Motor speed value (RPM or ticks depending on configuration)
 */
DRV10983_Status_t DRV_CTRL_SPEED(uint16_t speed);

#if PWM_ENABLE

#endif

#if I2C_ENABLE

#endif