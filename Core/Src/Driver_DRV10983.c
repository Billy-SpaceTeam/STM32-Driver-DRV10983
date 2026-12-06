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


void PWM_Set_DutyCycle(uint8_t duty_percent)
{
    if (duty_percent > 100) duty_percent = 100;

    uint32_t period = __HAL_TIM_GET_AUTORELOAD(&htim2);
    uint32_t pulse = (period + 1) * duty_percent / 100;

    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, pulse);
}

DRV10983_Status_t DRV_Init(I2C_HandleTypeDef *I2Cx)
{
    #if PWM_ENABLE
        HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
    #endif

    #if I2C_ENABLE

        uint8_t check;

        HAL_StatusTypeDef status = HAL_I2C_Mem_Read(I2Cx, DRV10983_ADDR, DEVICE_ID, 1, &check, 1, I2C_TIMEOUT);
        if (status == HAL_OK)
        {
            #if DEBUG
                    printf("Driver Trouvee\r\n");
            #endif
            return true;
        }
        else
        {
            #if DEBUG
                    printf("Driver Introuvable\r\n");
            #endif
            return false;
        }
#endif
}


DRV10983_Status_t DRV_Read_SPEED(void)
{
    #if PWM_ENABLE
        //fct pour lire le pwm
    #endif

    #if I2C_ENABLE
        uint8_t value[2];
        HAL_I2C_Mem_Read(
            &hi2c1,
            (DRV10983_ADDR << 1),
            MOTOR_SPEED,
            I2C_MEMADD_SIZE_16BIT,
            &value,
            2,
            I2C_TIMEOUT
        );

        //stock la valeur dans la structure
        drv10983.SPEED = value;
    #endif
}

DRV10983_Status_t DRV_Read_PERIOD()
{
    #if PWM_ENABLE

    #endif

    #if I2C_ENABLE
        uint16_t value;
        HAL_I2C_Mem_Read(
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
    #endif
}

DRV10983_Status_t DRV_CTRL_SPEED(uint16_t speed)
{
    #if PWM_ENABLE
    #endif

    #if I2C_ENABLE
        uint16_t value = speed;

        HAL_I2C_Mem_Write(
            &hi2c1,
            (DRV10983_ADDR << 1),
            SPEED_CTRL,
            I2C_MEMADD_SIZE_8BIT,
            &value,
            1,
            I2C_TIMEOUT
        );
    #endif

}

#if I2C_ENABLE

DRV10983_Status_t DRV_I2C_FAULT()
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
        return DRV10983_ERROR;
    }

    // Reconstitue le 16 bits (little endian : value[0] = LSB)
    drv10983_fault.raw = (uint16_t)value[0] | ((uint16_t)value[1] << 8);

    // Acces bit a bit via l'union :
    // drv10983_fault.b.N_DOC, .N_FET_OC, .N_IPD, .N_OTS,
    // .N_OL, .N_SNK, .N_SRC, .N_UV
    return DRV10983_OK;
}

#endif