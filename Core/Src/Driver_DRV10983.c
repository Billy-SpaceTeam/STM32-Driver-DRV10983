/**
 ******************************************************************************
 * @file    Driver_DRV10983.c
 * @brief   Driver for DRV10983 3-Phase Sensorless BLDC Motor Driver
 * @project Billy-CubeSat - On-board Computer & ADCS
 * @team    Billy-SpaceTeam
 * @github  https://github.com/Billy-SpaceTeam/Billy-CubeSat
 * @author  Billy-SpaceTeam Team
 * @version 1.0.0
 * @date    2026
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 Billy-SpaceTeam.
 * All rights reserved.
 *
 * This software is licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at:
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 ******************************************************************************
 * @description
 * This driver controls the TI DRV10983 three-phase sensorless BLDC motor driver
 * via PWM speed control (PA15/TIM2_CH1) and I2C register interface.
 *
 * Hardware Connections:
 *   - Driver X (Roll)  : PA15  -> TIM2_CH1 (PWM Speed Control)
 *   - Driver Y (Pitch) : PB3   -> TIMx_CHy (PWM Speed Control)
 *   - Driver Z (Yaw)   : PB10  -> TIMx_CHy (PWM Speed Control)
 *   - I2C Address      : 0x52 (7-bit) / 0xA4 (8-bit write)
 *   - PWM Frequency    : 20 kHz (configurable 100 Hz - 100 kHz)
 *
 * Minimum Duty Cycle to Exit Sleep Mode (per datasheet):
 *   0.1 - 0.5 kHz  : 14%
 *   0.5 - 1   kHz  : 11%
 *   1   - 50  kHz  : 9%
 *   50  - 100 kHz  : 4%
 *   100 kHz        : 3.5%
 *
 * Key Registers:
 *   READ ONLY:  FAULT_REG(0x00), MOTOR_SPEED(0x01), MOTOR_PERIOD(0x02),
 *               MOTOR_KIT(0x03), MOTOR_CURRENT(0x04), IPD_POS(0x05),
 *               SPEED_CMD(0x06), ANALOG_IN_LVL(0x07), DEVICE_ID(0x08)
 *   CONTROL:    SPEED_CTRL(0x30), EEPROM_PROG_1-6(0x31-0x36), EECTRL(0x60)
 *   EEPROM:     CONFIG_1-7(0x90-0x96)
 *
 * @note
 * - SPEED_PWM must be defined as 1 to enable PWM functions
 * - I2C_ENABLE must be defined as 1 to enable I2C functions
 * - TIM2 must be initialized via MX_TIM2_Init() before calling PWM_Init()
 *
 ******************************************************************************
 */

/* Includes ------------------------------------------------------------------*/
#include "Driver_DRV10983.h"
#include "main.h"
#include "tim.h"
#include <stdint.h>
#include <stdio.h>

#include "i2c.h"
#include "stm32l0xx_hal_i2c.h"
#include "stm32l0xx_hal_i2c_ex.h"

drv10983_data_t drv10983;
drv10983_fault_t drv10983_fault;


/**
 * @brief  Sets the PWM duty cycle for motor speed control
 * @param  duty_percent: Duty cycle percentage (0-100)
 * @retval None
 * @note   Uses TIM2_CH1 (PA15) for PWM output. Clamps duty_percent to 100 max.
 *         Minimum duty cycle depends on PWM frequency to exit sleep mode.
 */
void PWM_Set_DutyCycle(uint8_t duty_percent)
{
    if (duty_percent > 100) duty_percent = 100;

    uint32_t period = __HAL_TIM_GET_AUTORELOAD(&htim2);
    uint32_t pulse = (period + 1) * duty_percent / 100;

    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, pulse);
}

/**
 * @brief  Initializes the DRV10983 motor driver
 * @param  I2Cx: Pointer to I2C handle structure
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Performs both PWM and I2C initialization based on compile-time flags.
 *         PWM: Starts TIM2_CH1 PWM output.
 *         I2C: Reads DEVICE_ID register (0x08) to verify communication.
 */
DRV10983_Status_t DRV_Init()
{
    #if PWM_ENABLE
        HAL_StatusTypeDef status = HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
        return status;
    #endif


    #if I2C_ENABLE

        uint8_t check[2];

        HAL_StatusTypeDef status = HAL_I2C_Mem_Read(&hi2c1,
            (DRV10983_ADDR << 1),
            DEVICE_ID,
            I2C_MEMADD_SIZE_8BIT,
            check,
            2,
            I2C_TIMEOUT
            );
        drv10983.ID = check[0];
        drv10983.REVISION_ID = check[1];

        return status;
    #endif
}


/**
 * @brief  Reads the motor speed from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads MOTOR_SPEED register (0x01). Result stored in drv10983.SPEED.
 *         Speed value is in RPM or internal ticks depending on configuration.
 */
DRV10983_Status_t DRV_Read_SPEED(void)
{
    #if PWM_ENABLE
        //fct pour lire le pwm
    #endif

    #if I2C_ENABLE
        uint8_t value[2];
        HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
            &hi2c1,
            (DRV10983_ADDR << 1),
            MOTOR_SPEED,
            I2C_MEMADD_SIZE_8BIT,
            value,
            2,
            I2C_TIMEOUT
        );
        drv10983.SPEED = value[0] | value[1] << 8;
        return status;
    #endif
}

/**
 * @brief  Reads the motor electrical period from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads MOTOR_PERIOD register (0x02). Result stored in drv10983.PERIOD.
 *         Period value is multiplied by 10 (microseconds * 10).
 */
DRV10983_Status_t DRV_Read_PERIOD()
{
    #if PWM_ENABLE

    #endif

    #if I2C_ENABLE
        uint8_t value;
        HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
            &hi2c1,
            (DRV10983_ADDR << 1),
            MOTOR_PERIOD,
            I2C_MEMADD_SIZE_16BIT,
            &value,
            1,
            I2C_TIMEOUT
        );

        //stock la valeur dans la structure
        drv10983.PERIOD = value * 10;
        return status;
    #endif
}

/**
 * @brief  Sets the motor speed command via I2C
 * @param  speed: Target speed value (RPM)
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Writes to SPEED_CTRL register (0x30). Requires OVER_RIDE_SPEED bit
 *         to be set in EEPROM for I2C speed control to take effect.
 */
DRV10983_Status_t DRV_CTRL_SPEED(uint16_t speed)
{
    #if PWM_ENABLE
    #endif

    #if I2C_ENABLE
        uint8_t value = speed;

        HAL_StatusTypeDef status = HAL_I2C_Mem_Write(
            &hi2c1,
            (DRV10983_ADDR << 1),
            SPEED_CTRL,
            I2C_MEMADD_SIZE_8BIT,
            &value,
            1,
            I2C_TIMEOUT
        );
        return status;
    #endif

}

#if I2C_ENABLE

/**
 * @brief  Reads the fault register from DRV10983 via I2C
 * @retval uint16_t: 16-bit fault mask (0 = no faults)
 * @note   Reads FAULT_REG register (0x00). Returns combined fault bits.
 *         Check specific faults using masks (OVER_TEMP, TEMP_WARNING, VCC_OV, etc.).
 *         Example: if (faults & OVER_TEMP) { ... }
 */
uint16_t DRV_I2C_FAULT(void)
{
    uint8_t value[2] = {0};

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        &hi2c1,
        (DRV10983_ADDR << 1),
        FAULT_REG,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
    );

    if (status != HAL_OK)
    {
        return 0; // erreur de lecture -> aucun fault remonté
    }

    // Reconstitue le 16 bits (little endian : value[0] = LSB)
    return (uint16_t)value[0] | ((uint16_t)value[1] << 8);
}

/**
 * @brief  Reads the motor torque constant (Kt) from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads MOTOR_KIT register (0x03). Result stored in drv10983_dev.KT.
 *         Kt value is in internal units (mV/(rad/s) or similar).
 */
DRV10983_Status_t DRV_Read_Kt()
{
    uint8_t value[2] = {0};

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        &hi2c1,
        (DRV10983_ADDR << 1),
        MOTOR_KIT,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
    );
    drv10983_dev.KT = (uint16_t)value[0] | ((uint16_t)value[1] << 8);
    return status;
}

/**
 * @brief  Reads the motor current from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads MOTO_CURRENT register (0x04). Result stored in drv10983_dev.CURRENT.
 *         Current value is in internal units (mA or similar).
 */
DRV10983_Status_t DRV_Read_Current()
{
    uint8_t value[2] = {0};

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        &hi2c1,
        (DRV10983_ADDR << 1),
        MOTO_CURRENT,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
    );
    drv10983_dev.CURRENT = (uint16_t)value[0] | ((uint16_t)value[1] << 8);
    return status;
}

/**
 * @brief  Reads the IPD position and supply voltage from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads IPD_POS register (0x05). Result stored in drv10983_dev.IPD_POSITION
 *         and drv10983_dev.SUPPLY_VOLTAGE. IPD = Initial Position Detection.
 */
DRV10983_Status_t DRV_Read_IPD()
{
    uint8_t value[2] = {0};

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        &hi2c1,
        (DRV10983_ADDR << 1),
        IPD_POS,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
    );
    drv10983_dev.IPD_POSITION = (uint8_t)value[0];
    drv10983_dev.SUPPLY_VOLTAGE = (uint8_t)value[1];
    return status;
}

/**
 * @brief  Reads the commanded speed from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads ANALOG_IN_LVL register (0x07). Result stored in drv10983_dev.CMD_SPEED
 *         and drv10983_dev.CMD_SPEED_BUFFER. This register contains the speed command buffer value.
 */
DRV10983_Status_t DRV_Read_Cmd_Speed()
{
    uint8_t value[2] = {0};

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        &hi2c1,
        (DRV10983_ADDR << 1),
        ANALOG_IN_LVL,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
    );
    drv10983_dev.CMD_SPEED = (uint8_t)value[0];
    drv10983_dev.CMD_SPEED_BUFFER = (uint8_t)value[1];
    return status;
}

/**
 * @brief  Reads the analog input level from DRV10983 via I2C
 * @retval DRV10983_Status_t: DRV10983_OK on success, error code on failure
 * @note   Reads ANALOG_IN_LVL register (0x07). Result stored in drv10983_dev.ANALOG_LVL.
 *         This is an alias for DRV_Read_Cmd_Speed() - reads the same register.
 */
DRV10983_Status_t DRV_Read_Analog_Lvl()
{
    uint8_t value[2] = {0};

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        &hi2c1,
        (DRV10983_ADDR << 1),
        ANALOG_IN_LVL,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
    );
    drv10983_dev.ANALOG_LVL = (uint8_t)value[0] | (uint8_t)value[1] << 8;
    return status;
}

bool DRV_Enable_EEPROM_Programming()
{
    uint8_t reset[2] = {DRV_RESET, DRV_RESET};
    if (HAL_I2C_Mem_Write(
            &hi2c1,
            (DRV10983_ADDR << 1),
            EEPROM_PROG_1,
            I2C_MEMADD_SIZE_8BIT,
            reset,
            2,
            I2C_TIMEOUT
        ) != HAL_OK)
        return false;

    uint8_t key[2] = {(EEPROM_KEY >> 8), (EEPROM_KEY & 0xFF)};

    if (HAL_I2C_Mem_Write(
        &hi2c1,
        (DRV10983_ADDR << 1),
        EEPROM_PROG_1,
        I2C_MEMADD_SIZE_8BIT,
        key,
        2,
        I2C_TIMEOUT
    ) != HAL_OK)
        return false;

    uint8_t value[2] = {0};
    if (HAL_I2C_Mem_Read(
        &hi2c1,
        (DRV10983_ADDR << 1),
        EEPROM_PROG_2,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
    ) != HAL_OK)
        return false;

    return (EE_READY_STATUS == (EE_READY_STATUS & value[0]));
}

#endif