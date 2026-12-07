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
#define TEMP_WARNING_EN false //protection avant limite

#define PWM_ENABLE false
#define ANALOG_ENABLE false
#define I2C_ENABLE true

/******Registre I2C******/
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

/******MASQUE******/
/* BIT FAULT REGISTER */
#define OVER_TEMP (1 << 15)
#define TEMP_WARNING (1 << 14)
#define VCC_OV (1 << 13)
#define VREG_OC (1 << 12)
#define OVER_CURR (1 << 11)
#define CP_UVLO (1 << 10)
#define VREG_UVLO (1 << 9)
#define VCC_UVLO (1 << 8)
#define V3P3_UVLO (1 << 7)

/* BIT CONTROL SPEED */
#define OVER_RIDE_SPEED (1 << 15) // =1: User can write the speed command with I2C

/* BIT EEPROM PROG 5 */
#define SHADOW_REG_EN (1 << 12)
#define EE_REFRESH (1 << 8)
#define EE_WRN_EN (1 << 2)
#define EE_ACC_MODE ((1 << 1) | (1 << 0))// 1:0

/* BIT EECTRL */
#define MTR_DIS (1 << 15)

/* BIT CONFIG 1 */
#define SSM_CONFIG ((1 << 15) | (1 << 14))//15:14
#define FGOL_SEL ((1 << 13) | (1 << 12))//13:12
#define FG_CYCLE ((1 << 11) | (1 << 10) | (1 << 9) | (1 << 8))//11:8
#define CLK_CYCLE_ADJUST (1 << 7)
#define RM_SHIFFT ((1 << 6) | (1 << 5) | (1 << 4))//6:4
#define RM_VALUE ((1 << 3) | (1 << 2) | (1 << 1) | (1 << 0))//3:0

/* BIT CONFIG 2 */
#define KT_SHIFFT ((1 << 14) | (1 << 13) | (1 << 12))//14:12
#define KT_VALUE ((1 << 11) | (1 << 10) | (1 << 9) | (1 << 8))//11:8
#define COMM_ADV_MODE (1 << 7)
#define T_CTRL_ADV_SHIFFT ((1 << 6) | (1 << 5) | (1 << 4))//6:4
#define T_CTRL_ADV_VALUE ((1 << 3) | (1 << 2) | (1 << 1) | (1 << 0))//3:0

/* BIT CONFIG 3 */
#define ISD_THR ((1 << 15) | (1 << 14))//15:14
#define BRK_CUR_THR_SEL (1 << 13)
#define BEMF_HYS (1 << 12)
#define ISD_EN (1 << 11)
#define RVS_DR_EN (1 << 10)
#define RVS_DR_THR ((1 << 9) | (1 << 8))//9:8
#define OPEN_L_CURR ((1 << 7) | (1 << 6))//7:6
#define OP_L_CURR_RT ((1 << 5) | (1 << 4) | (1 << 3))//5:3
#define BRK_DONE_THR ((1 << 2) | (1 << 1) | (1 << 0))//2:0

/* BIT CONFIG 4 */
#define ACCEL_RANGE_SEL (1 << 14) //0: Fast, 1: Slow
#define ST_ACCEL_2 ((1 << 13) | (1 << 12) | (1 << 11))//13:11
#define ST_ACCEL_1 ((1 << 10) | (1 << 9) | (1 << 8))//10:8
#define OP_2_CIS_THR ((1 << 7) | (1 << 6) | (1 << 5) | (1 << 4) | (1 << 3))//7:3
#define ALIGN_TIME ((1 << 2) | (1 << 1) | (1 << 0))//2:0 //align time, 000: 5.3s, 111 = 0.04s

/* BIT CONFIG 5 */
#define OT_WARNING_LIMIT ((1 << 15) | (1 << 14))//15:14
#define LOCK_EN_5 (1 << 13)
#define LOCK_EN_4 (1 << 12)
#define LOCK_EN_3 (1 << 11)
#define LOCK_EN_2 (1 << 10)
#define LOCK_EN_1 (1 << 9)
#define LOCK_EN_0 (1 << 8)
#define SWI_LIMIT_THR ((1 << 7) | (1 << 6) | (1 << 5) | (1 << 4))//7:4
#define HWI_LIMIT_THR ((1 << 3) | (1 << 2) | (1 << 1))//3:1
#define IPD_HWI_LIMIT (1 << 0) // 0: Range1, 1: Range 2 of current limit for lock detect

/* BIT CONFIG 6 */
#define SPD_CTRL_MD (1 << 15) //0: Anaog, 1: PWM
#define PWM_FREQ (1 << 14) //0: 25k, 1: 50k
#define KT_LCK_THR ((1 << 13) | (1 << 12))//13;12
#define AVS_IND_EN (1 << 11) //enable inductive AVS
#define AVS_M_EN (1 << 10) //enable mechanical AVS_IND_EN
#define AVS_M_MD (1 << 9) // 0: AVS to Vcc, 1: AVS to 24v
#define IPD_RIS_MD (1 << 8)
#define C_LOOP_DIS (1 << 7)
#define CIS_LP_ACCEL ((1 << 6) | (1 << 5) | (1 << 4))//6:4
#define DUTY_CYCLE_LIMIT ((1 << 3) | (1 << 2))//3:2
#define SLEW_RATE ((1 << 1) | (1 << 0))//1:0

/* BIT CONFIG 7 */
#define IPD_ADVC_AG ((1 << 15) | (1 << 14))//15:14
#define IPD_CURR_THR ((1 << 13) | (1 << 12) | (1 << 11) | (1 << 10))//13:10
#define IPD_CLK ((1 << 9) | (1 << 8))//9:8
#define CTRL_COEF ((1 << 6) | (1 << 5))//6:5
#define DEAD_TIME ((1 << 4) | (1 << 3) | (1 << 2) | (1 << 1) | (1 << 0))//4:0

typedef union
{
    uint16_t raw;
    struct
    {
        uint16_t N_DOC      : 1; // bit 0
        uint16_t N_FET_OC   : 1; // bit 1
        uint16_t N_IPD      : 1; // bit 2
        uint16_t N_OTS      : 1; // bit 3
        uint16_t N_OL       : 1; // bit 4
        uint16_t N_SNK      : 1; // bit 5
        uint16_t N_SRC      : 1; // bit 6
        uint16_t N_UV       : 1; // bit 7
    } b;
} drv10983_fault_t;

typedef struct
{
 uint8_t ID;
 uint8_t REVISION_ID;

 uint16_t SPEED;
 uint16_t PERIOD;
 uint16_t KT;
 uint16_t CURRENT;
 uint16_t IPD_POSITION;
 uint16_t SUPPLY_VOLTAGE;
 uint16_t ANALOG_LVL;
 uint16_t CMD_SPEED;
 uint16_t CMD_SPEED_BUFFER;
} drv10983_data_t;

extern drv10983_fault_t drv10983_fault;

typedef enum {
 DRV10983_OK       = 0x00U,
 DRV10983_ERROR    = 0x01U,
 DRV10983_BUSY     = 0x02U,
 DRV10983_TIMEOUT  = 0x03U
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
DRV10983_Status_t DRV_CTRL_SPEED(uint16_t speed); // tr/min

#if PWM_ENABLE

#endif

#if I2C_ENABLE

/**
 * @brief  Lit le registre FAULT_REG (0x00) et retourne le masque d'erreur
 * @param  none
 * @retval Masque 16 bits des faults (0 = aucun fault).
 *         Tester avec les masques (OVER_TEMP, TEMP_WARNING, VCC_OV, ...) :
 *         if (faults & OVER_TEMP) { ... }
 */
uint16_t DRV_I2C_FAULT(void);

#endif