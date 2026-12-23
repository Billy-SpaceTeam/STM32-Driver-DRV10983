#ifndef DRIVER_DRV10983_H
#define DRIVER_DRV10983_H

#include <stdint.h>
#include <stdbool.h>
#include "i2c.h"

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

/* Driver X -> PA15
 * Driver Y -> PB3
 * Driver Z -> PB10
 */

/* Minimum PWM Duty Cycle Requirement for Different PWM Frequency to Exit Sleep Condition */
/* 0.1 to 0.5 kHz -> 14%
 * 0.5 to 1 kHz   -> 11%
 * 1 to 50 kHz    -> 9%
 * 50 to 100 kHz  -> 4%
 * 100 kHz        -> 3.5 %
 */

#define DRV10983_ADDR 0x52 // 7-bit address << 1 for write
#define I2C_TIMEOUT 100
#define EEPROM_CONFIG true //ne pas config a chaque fois
#define EEPROM_TIMOUT 50

static const uint16_t DRV_RESET = 0x00;
static const uint16_t EEPROM_KEY = 0xC0DE;

/****** I2C Config ******/
/* Config driver */
#define TEMP_WARNING_EN false // protection before limit

#define I2C_ENABLE true
#define PWM_ENABLE false
#define ANALOG_ENABLE false

/*CONFIG 1*/
#define SSM_CONFIG 00
#define FGOL_SEL 00
#define FG_CYCLE 000
#define CLK_CYCLE_ADJUST 0
#define RM_SHIFT 000
#define RM_VALUE 0000

/*CONFIG 2*/
#define KT_SHIFT 000
#define KT_VALUE 0000
#define COMM_ADV_MODE 0
#define TCTRL_ADV_SHIFT 0
#define TCRL_ADV_VALUE 0000

/*CONFIG 3*/
#define ISD_THR 00
#define BRK_CUR_THR_SEL 0
#define BEMF_HYS 0
#define ISDEN 0
#define RVS_DR_EN 0
#define RVS_DR_THR 00
#define OPL_CURR 00
#define OPL_CURR_RT 000
#define BRK_DONE_THR 000

/*CONFIG 4*/
#define ACCEL_RANGE_SEL 0
#define ST_ACCEL2 000
#define ST_ACCEL 000
#define OP2_CIS_THR 0
#define ALIGN_TIME 0

/*CONFIG 5*/
#define OT_WARNING_LIMIT 0
#define LOCK_EN5 0
#define LOCK_EN4 0
#define LOCK_EN3 0
#define LOCK_EN2 0
#define LOCK_EN1 0
#define LOCK_EN0 0
#define SWI_LIMIT_THR 0
#define HWI_LIMIT_THR 0
#define IPDAS_HWI_LIMIT 0

/*CONFIG 6*/
#define SPD_CTRL_MD 0
#define PWM_FREQ 0
#define KT_LCK_THR 0
#define AVS_IND_EN 0
#define AVS_M_EN 0
#define AVS_MMD 0
#define IPD_RIS_MD 0
#define CLOOP_DIS 0
#define CIS_LP_ACCEL 0
#define DUTY_CYCLE_LIMIT 0
#define SLEW_RATE 0

/*CONFIG 7*/
#define IPD_ADVC_AG 0
#define IPD_CURR_THR 0
#define IPD_CLK 0
#define CTRL_COEF 0
#define DEAD_TIME 0


/****** DAC Config ******/
#define ALIGNEMENT DAC_ALIGN_12B_L //DAC_ALIGN_8B_R, DAC_ALIGN_12B_L, DAC_ALIGN_12B_R

/****** I2C Registers ******/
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
#define CONFIG_7 0x96 // DEFAULT VALUE 0x16A

/****** BIT MASKS ******/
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

#define EE_READY_STATUS (1 << 0)
#define EE_WRN_EN (1 << 2)

#define EEPROM_ACC_DIS 00
#define EEPROM_ACC_IND_EN 01
#define EEPROM_MASS_EN 10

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
    uint8_t IPD_POSITION;
    uint8_t SUPPLY_VOLTAGE;
    uint8_t CMD_SPEED;
    uint8_t CMD_SPEED_BUFFER;
    uint16_t ANALOG_LVL;
} drv10983_data_t;

typedef struct
{
    uint8_t REGISTER_ADDRESS;
    uint16_t REGISTER_VALUE;
} drv10983_register_t;

typedef struct
{
    uint16_t config[7];
} drv10983_Config_t;


typedef enum {
    DRV10983_OK       = 0x00U,
    DRV10983_ERROR    = 0x01U,
    DRV10983_BUSY     = 0x02U,
    DRV10983_TIMEOUT  = 0x03U
} DRV10983_Status_t;

extern drv10983_Config_t drv10983_config;
extern drv10983_fault_t drv10983_fault;
extern drv10983_register_t drv10983_register;
extern drv10983_data_t drv10983_data;

#if I2C_ENABLE

/**
 * @brief  Initializes the DRV10983 motor driver
 * @param  I2Cx: Pointer to I2C handle structure
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Performs both PWM and I2C initialization based on compile-time flags.
 *         PWM: Starts TIM2_CH1 PWM output.
 *         I2C: Reads DEVICE_ID register (0x08) to verify communication.
 */
DRV10983_Status_t DRV_Init(I2C_HandleTypeDef *I2Cx);

/**
 * @brief  Reads all DRV10983 registers via I2C
 * @param  I2Cx: Pointer to I2C handle structure
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Calls DRV_Read_SPEED, DRV_Read_PERIOD, DRV_Read_Kt, DRV_Read_Current,
 *         DRV_Read_IPD, DRV_Read_Cmd_Speed and DRV_Read_Analog_Lvl sequentially.
 *         Results are stored in the drv10983 data structure.
 */
DRV10983_Status_t DRV_Read_All(I2C_HandleTypeDef *I2Cx);

/**
 * @brief  Reads the motor speed from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads MOTOR_SPEED register (0x01). Result stored in drv10983.SPEED.
 *         Speed value is in RPM or internal ticks depending on configuration.
 */
DRV10983_Status_t DRV_Read_SPEED(I2C_HandleTypeDef *I2Cx);

/**
 * @brief  Reads the motor electrical period from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads MOTOR_PERIOD register (0x02). Result stored in drv10983.PERIOD.
 *         Period value is multiplied by 10 (microseconds * 10).
 */
DRV10983_Status_t DRV_Read_PERIOD(I2C_HandleTypeDef *I2Cx);

/**
 * @brief  Sets the motor speed command via I2C
 * @param  speed: Target speed value (RPM)
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Writes to SPEED_CTRL register (0x30). Requires OVER_RIDE_SPEED bit
 *         to be set in EEPROM for I2C speed control to take effect.
 */
DRV10983_Status_t DRV_CTRL_SPEED(I2C_HandleTypeDef *I2Cx, uint16_t speed);

/**
 * @brief  Reads the fault register from DRV10983 via I2C
 * @retval uint16_t: 16-bit fault mask (0 = no faults)
 * @note   Reads FAULT_REG register (0x00). Returns combined fault bits.
 *         Check specific faults using masks (OVER_TEMP, TEMP_WARNING, VCC_OV, etc.).
 *         Example: if (faults & OVER_TEMP) { ... }
 */
uint16_t DRV_I2C_FAULT(I2C_HandleTypeDef *I2Cx);

/**
 * @brief  Reads the motor torque constant (Kt) from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads MOTOR_KIT register (0x03). Result stored in drv10983_dev.KT.
 *         Kt value is in internal units (mV/(rad/s) or similar).
 */
DRV10983_Status_t DRV_Read_Kt(I2C_HandleTypeDef *I2Cx);

/**
 * @brief  Reads the motor current from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads MOTO_CURRENT register (0x04). Result stored in drv10983_dev.CURRENT.
 *         Current value is in internal units (mA or similar).
 */
DRV10983_Status_t DRV_Read_Current(I2C_HandleTypeDef *I2Cx);

/**
 * @brief  Reads the IPD position and supply voltage from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads IPD_POS register (0x05). Result stored in drv10983_dev.IPD_POSITION
 *         and drv10983_dev.SUPPLY_VOLTAGE. IPD = Initial Position Detection.
 */
DRV10983_Status_t DRV_Read_IPD(I2C_HandleTypeDef *I2Cx);

/**
 * @brief  Reads the commanded speed from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads ANALOG_IN_LVL register (0x07). Result stored in drv10983_dev.CMD_SPEED
 *         and drv10983_dev.CMD_SPEED_BUFFER. This register contains the speed command buffer value.
 */
DRV10983_Status_t DRV_Read_Cmd_Speed(I2C_HandleTypeDef *I2Cx);

/**
 * @brief  Reads the analog input level from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads ANALOG_IN_LVL register (0x07). Result stored in drv10983_dev.ANALOG_LVL.
 *         This is an alias for DRV_Read_Cmd_Speed() - reads the same register.
 */
DRV10983_Status_t DRV_Read_Analog_Lvl(I2C_HandleTypeDef *I2Cx);

/**
 * @brief  Enables EEPROM programming mode on DRV10983
 * @param  I2Cx: Pointer to I2C handle structure
 * @retval bool: true if programming mode enabled, false on failure or timeout
 * @note   Writes reset sequence and unlock key to EEPROM_PROG_1 register,
 *         then polls EE_READY_STATUS bit in EEPROM_PROG_2 until ready or timeout.
 */
bool DRV_Enable_EEPROM_Programming(I2C_HandleTypeDef *I2Cx);

/**
 * @brief  Disables EEPROM programming mode on DRV10983
 * @param  I2Cx: Pointer to I2C handle structure
 * @retval bool: true if programming mode disabled, false on failure or timeout
 * @note   Clears EE_READY_STATUS bit in EEPROM_PROG_5 register,
 *         then polls until the bit is cleared or timeout.
 */
bool DRV_Disable_EEPROM_Programming(I2C_HandleTypeDef *I2Cx);

/**
 * @brief  Reads a single EEPROM register individually from DRV10983
 * @param  I2Cx: Pointer to I2C handle structure
 * @param  address: EEPROM register address to read
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Enables EEPROM programming, sets individual access mode, reads the
 *         register value into drv10983_register, then disables programming.
 */
DRV10983_Status_t DRV_EEPROM_Individual_Read(I2C_HandleTypeDef *I2Cx, uint8_t address);

/**
 * @brief  Writes a single value to an EEPROM register individually on DRV10983
 * @param  I2Cx: Pointer to I2C handle structure
 * @param  address: EEPROM register address to write
 * @param  value: 16-bit value to write to the register
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Enables EEPROM programming, writes address and value via EEPROM_PROG_3
 *         and EEPROM_PROG_6 registers, then disables programming.
 */
DRV10983_Status_t DRV_EEPROM_Individual_Write(I2C_HandleTypeDef *I2Cx, uint8_t address, uint16_t value);

/**
 * @brief  Writes all EEPROM configuration registers (CONFIG_1 to CONFIG_7) to DRV10983
 * @param  I2Cx: Pointer to I2C handle structure
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Enables EEPROM programming, writes CONFIG_1 through CONFIG_7 from
 *         drv10983_config.config array, then disables programming.
 */
DRV10983_Status_t DRV_EEPROM_Mass_Write(I2C_HandleTypeDef *I2Cx);

DRV10983_Status_t DRV_EEPROM_MassProgramming(I2C_HandleTypeDef *I2Cx);

DRV10983_Status_t DRV_EEPROM_MassInit(I2C_HandleTypeDef *I2Cx);

#endif

#if PWM_ENABLE

/**
 * @brief  Initializes the PWM output for DRV10983 motor speed control
 * @param  htim: Pointer to TIM_HandleTypeDef structure
 * @param  channel: Timer channel to use for PWM output
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Starts the timer PWM output and sets duty cycle to 0.
 *         TIM must be initialized via MX_TIMx_Init() before calling this function.
 */
DRV10983_Status_t DRV_PWM_Init(TIM_HandleTypeDef *htim, uint32_t channel);

/**
 * @brief  Starts the PWM output for DRV10983 motor speed control
 * @param  htim: Pointer to TIM_HandleTypeDef structure
 * @param  channel: Timer channel to use for PWM output
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Starts the timer PWM output on the specified channel.
 */
DRV10983_Status_t DRV_PWM_Start(TIM_HandleTypeDef *htim, uint32_t channel);

/**
 * @brief  Controls the motor speed via PWM duty cycle on DRV10983
 * @param  htim: Pointer to TIM_HandleTypeDef structure
 * @param  channel: Timer channel to use for PWM output
 * @param  speed: Target speed value to set as PWM duty cycle
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 */
DRV10983_Status_t DRV_PWM_CtrlSpeed(TIM_HandleTypeDef *htim, uint32_t channel, uint16_t speed);

#endif

#if ANALOG_ENABLE

/**
 * @brief  Initializes the DAC output for DRV10983 analog speed control
 * @param  hdac: Pointer to DAC_HandleTypeDef structure
 * @param  Channel: DAC channel to use for analog output
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Initializes the DAC peripheral and starts output on the specified channel.
 */
DRV10983_Status_t DRV_DAC_Init(DAC_HandleTypeDef * hdac, uint32_t Channel);

/**
 * @brief  Stops the DAC output for DRV10983 analog speed control
 * @param  hdac: Pointer to DAC_HandleTypeDef structure
 * @param  Channel: DAC channel to stop
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Stops DAC DMA output on the specified channel.
 */
DRV10983_Status_t DRV_DAC_Stop(DAC_HandleTypeDef * hdac, uint32_t Channel);

/**
 * @brief  Sets the motor speed via DAC output on DRV10983
 * @param  hdac: Pointer to DAC_HandleTypeDef structure
 * @param  Channel: DAC channel to use for analog output
 * @param  speed: Target speed value to set as DAC output
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Sets the DAC value using the configured alignment (ALIGNEMENT).
 */
DRV10983_Status_t DRV_DAC_SetSpeed(DAC_HandleTypeDef * hdac, uint32_t Channel, uint32_t speed);

#endif


#endif /* DRIVER_DRV10983_H */