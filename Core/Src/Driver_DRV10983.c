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
#include <stdint.h>

#include "stm32l0xx_hal_i2c.h"
#include "stm32l0xx_hal_i2c_ex.h"

drv10983_data_t drv10983;
drv10983_fault_t drv10983_fault;

#if I2C_ENABLE

DRV10983_Status_t DRV_Init(I2C_HandleTypeDef *I2Cx)
{
    uint8_t check[2];

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(I2Cx,
        (DRV10983_ADDR << 1),
        DEVICE_ID,
        I2C_MEMADD_SIZE_8BIT,
        check,
        2,
        I2C_TIMEOUT
        );
    drv10983.ID = check[0];
    drv10983.REVISION_ID = check[1];

    #if EEPROM_CONFIG
    status = DRV_EEPROM_Mass_Write(I2Cx);
    #endif

    return status;
}

uint16_t DRV_I2C_FAULT(I2C_HandleTypeDef *I2Cx)
{
    uint8_t value[2] = {0};

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        I2Cx,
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

DRV10983_Status_t DRV_Read_All(I2C_HandleTypeDef *I2Cx)
{
    DRV10983_Status_t status;

    status = DRV_Read_SPEED(I2Cx);
    if (status != DRV10983_OK) return status;
    status = DRV_Read_PERIOD(I2Cx);
    if (status != DRV10983_OK) return status;
    status = DRV_Read_Kt(I2Cx);
    if (status != DRV10983_OK) return status;
    status = DRV_Read_Current(I2Cx);
    if (status != DRV10983_OK) return status;
    status = DRV_Read_IPD(I2Cx);
    if (status != DRV10983_OK) return status;
    status = DRV_Read_Cmd_Speed(I2Cx);
    if (status != DRV10983_OK) return status;
    status = DRV_Read_Analog_Lvl(I2Cx);
    return status;
}

DRV10983_Status_t DRV_Read_SPEED(I2C_HandleTypeDef *I2Cx)
{
        uint8_t value[2];
        HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
            I2Cx,
            (DRV10983_ADDR << 1),
            MOTOR_SPEED,
            I2C_MEMADD_SIZE_8BIT,
            value,
            2,
            I2C_TIMEOUT
        );
        drv10983.SPEED = value[0] | value[1] << 8;
        return status;
}

DRV10983_Status_t DRV_Read_PERIOD(I2C_HandleTypeDef *I2Cx)
{
        uint8_t value;
        HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
            I2Cx,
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
}

DRV10983_Status_t DRV_CTRL_SPEED(I2C_HandleTypeDef *I2Cx, uint16_t speed)
{
        uint8_t value = speed;

        HAL_StatusTypeDef status = HAL_I2C_Mem_Write(
            I2Cx,
            (DRV10983_ADDR << 1),
            SPEED_CTRL,
            I2C_MEMADD_SIZE_8BIT,
            &value,
            1,
            I2C_TIMEOUT
        );
        return status;
}

DRV10983_Status_t DRV_Read_Kt(I2C_HandleTypeDef *I2Cx)
{
    uint8_t value[2] = {0};

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        I2Cx,
        (DRV10983_ADDR << 1),
        MOTOR_KIT,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
    );
    drv10983_data.KT = (uint16_t)value[0] | ((uint16_t)value[1] << 8);
    return status;
}

DRV10983_Status_t DRV_Read_Current(I2C_HandleTypeDef *I2Cx)
{
    uint8_t value[2] = {0};

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        I2Cx,
        (DRV10983_ADDR << 1),
        MOTO_CURRENT,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
    );
    drv10983_data.CURRENT = (uint16_t)value[0] | ((uint16_t)value[1] << 8);
    return status;
}

DRV10983_Status_t DRV_Read_IPD(I2C_HandleTypeDef *I2Cx)
{
    uint8_t value[2] = {0};

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        I2Cx,
        (DRV10983_ADDR << 1),
        IPD_POS,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
    );
    drv10983_data.IPD_POSITION = (uint8_t)value[0];
    drv10983_data.SUPPLY_VOLTAGE = (uint8_t)value[1];
    return status;
}

DRV10983_Status_t DRV_Read_Cmd_Speed(I2C_HandleTypeDef *I2Cx)
{
    uint8_t value[2] = {0};

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        I2Cx,
        (DRV10983_ADDR << 1),
        ANALOG_IN_LVL,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
    );
    drv10983_data.CMD_SPEED = (uint8_t)value[0];
    drv10983_data.CMD_SPEED_BUFFER = (uint8_t)value[1];
    return status;
}

DRV10983_Status_t DRV_Read_Analog_Lvl(I2C_HandleTypeDef *I2Cx)
{
    uint8_t value[2] = {0};

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        I2Cx,
        (DRV10983_ADDR << 1),
        ANALOG_IN_LVL,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
    );
    drv10983_data.ANALOG_LVL = (uint8_t)value[0] | (uint8_t)value[1] << 8;
    return status;
}

bool DRV_Enable_EEPROM_Programming(I2C_HandleTypeDef *I2Cx)
{
    uint8_t reset[2] = {DRV_RESET, DRV_RESET};
    if (HAL_I2C_Mem_Write(
            I2Cx,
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
        I2Cx,
        (DRV10983_ADDR << 1),
        EEPROM_PROG_1,
        I2C_MEMADD_SIZE_8BIT,
        key,
        2,
        I2C_TIMEOUT
    ) != HAL_OK)
        return false;

    uint8_t value[2] = {0};
    uint32_t Tick_start = HAL_GetTick();

    do
    {
        if (HAL_I2C_Mem_Read(
        I2Cx,
        (DRV10983_ADDR << 1),
        EEPROM_PROG_2,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
        ) != HAL_OK)
        {
            return false;
        }

        if (value[1] & EE_READY_STATUS)
        {
            return true;
        }
        if ((HAL_GetTick() - Tick_start) >= EEPROM_TIMOUT)
        {
            return false;
        }
    }while (true);
}

bool DRV_Disable_EEPROM_Programming(I2C_HandleTypeDef *I2Cx)
{
    uint8_t value[2] = {0};

    if (HAL_I2C_Mem_Write(
        I2Cx,
        (DRV10983_ADDR << 1),
        EEPROM_PROG_5,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
        ) != HAL_OK)
        {
            return false;
        }

    uint32_t Tick_start = HAL_GetTick();

    do
    {
        if (HAL_I2C_Mem_Read(
        I2Cx,
        (DRV10983_ADDR << 1),
        EEPROM_PROG_5,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
        ) != HAL_OK)
        {
            return false;
        }

        if ((value[1] & EE_READY_STATUS) == 0)
        {
            return true;
        }
        if ((HAL_GetTick() - Tick_start) >= EEPROM_TIMOUT)
        {
            return false;
        }
    }while (true);
}

DRV10983_Status_t DRV_EEPROM_Individual_Read(I2C_HandleTypeDef *I2Cx, uint8_t address)
{
    uint8_t value[2] = {0};

    if (DRV_Enable_EEPROM_Programming(I2Cx))
    {
        DRV10983_Status_t status = HAL_I2C_Mem_Write(
        I2Cx,
        (DRV10983_ADDR << 1),
        EEPROM_PROG_3,
        I2C_MEMADD_SIZE_8BIT,
        &address,
        2,
        I2C_TIMEOUT
        );

        // active individual access + eeprom read (EE_ACC_MODE = 01 sur EEPROM_PROG_5 bits 1:0)
        value[0] = ~EE_WRN_EN | EEPROM_ACC_IND_EN;

        status = HAL_I2C_Mem_Write(
        I2Cx,
        (DRV10983_ADDR << 1),
        EEPROM_PROG_5,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
        );

        HAL_I2C_Mem_Read(
        I2Cx,
        (DRV10983_ADDR << 1),
        EEPROM_PROG_6,
        I2C_MEMADD_SIZE_8BIT,
        value,
        2,
        I2C_TIMEOUT
        );

        drv10983_register.REGISTER_ADDRESS = address;
        drv10983_register.REGISTER_VALUE = value[1] << 8 | value[0];

        DRV_Disable_EEPROM_Programming(I2Cx);

        return status;
    }
    else
    {
        return DRV10983_ERROR;
    }
}

DRV10983_Status_t DRV_EEPROM_Individual_Write(I2C_HandleTypeDef *I2Cx, uint8_t address, uint16_t value)
{
    uint8_t key[2] = {0};

    if (DRV_Enable_EEPROM_Programming(I2Cx))
    {
        DRV10983_Status_t status = HAL_I2C_Mem_Write(
        I2Cx,
        (DRV10983_ADDR << 1),
        EEPROM_PROG_3,
        I2C_MEMADD_SIZE_8BIT,
        &address,
        2,
        I2C_TIMEOUT
        );

        key[0] = EE_WRN_EN | EEPROM_ACC_IND_EN;

        status = HAL_I2C_Mem_Write(
        I2Cx,
        (DRV10983_ADDR << 1),
        EEPROM_PROG_5,
        I2C_MEMADD_SIZE_8BIT,
        key,
        2,
        I2C_TIMEOUT
        );

        key[0] = (uint8_t)(value >> 8);
        key[1] = (uint8_t)(value & 0xFF);

        status = HAL_I2C_Mem_Write(
        I2Cx,
        (DRV10983_ADDR << 1),
        EEPROM_PROG_6,
        I2C_MEMADD_SIZE_8BIT,
        key,
        2,
        I2C_TIMEOUT
        );

        DRV_Disable_EEPROM_Programming(I2Cx);

        return status;
    }
    else
    {
        return DRV10983_ERROR;
    }
}

DRV10983_Status_t DRV_EEPROM_Mass_Write(I2C_HandleTypeDef *I2Cx)
{
    uint8_t value[2] = {0};
    DRV10983_Status_t status;

    for (uint8_t i = 0; i < 7; i++)
    {
        value[1] = (uint8_t)(value[i] >> 8);
        value[0] = (uint8_t)(value[i] & 0xFF);
        status = HAL_I2C_Mem_Write(
            I2Cx,
            (DRV10983_ADDR << 1),
            CONFIG_1 + i,
            I2C_MEMADD_SIZE_8BIT,
            value,
            2,
            I2C_TIMEOUT
            );
        if (status != DRV10983_OK)
        {
            return status;
        }
    }

    value[0] = EE_WRN_EN | EEPROM_MASS_EN;
    value[1] = 0;

    status = HAL_I2C_Mem_Write(
    I2Cx,
    (DRV10983_ADDR << 1),
    EEPROM_PROG_5,
    I2C_MEMADD_SIZE_8BIT,
    key,
    2,
    I2C_TIMEOUT
    );

    DRV_Disable_EEPROM_Programming(I2Cx);

    return status;
}

DRV10983_Status_t DRV_EEPROM_MassProgramming(I2C_HandleTypeDef *I2Cx)
{
    uint8_t key[2]={0};

    if (DRV_Enable_EEPROM_Programming(I2Cx))
    {
        drv10983_config.config[0] = (SSM_CONFIG << 14) | (FGOL_SEL << 12) | (FG_CYCLE << 8) | (CLK_CYCLE_ADJUST << 7) | (RM_SHIFT << 4) | (RM_VALUE << 0);
        drv10983_config.config[1] = (KT_SHIFT << 12) | (KT_VALUE << 8) | (COMM_ADV_MODE << 7) | (TCTRL_ADV_SHIFT << 4) | (TCRL_ADV_VALUE << 0);
        drv10983_config.config[2] = (ISD_THR << 14) | (BRK_CUR_THR_SEL << 13) | (BEMF_HYS << 12) | (ISDEN << 11) | (RVS_DR_EN << 10) | (RVS_DR_THR << 8) | (OPL_CURR << 6) | (OPL_CURR_RT << 3) | (BRK_DONE_THR << 0);
        drv10983_config.config[3] = (ACCEL_RANGE_SEL << 14) | (ST_ACCEL2 << 11) | (ST_ACCEL << 8) | (OP2_CIS_THR << 3) | (ALIGN_TIME << 0);
        drv10983_config.config[4] = (OT_WARNING_LIMIT << 14) | (LOCK_EN5 << 13) | (LOCK_EN4 << 12) | (LOCK_EN3 << 11) | (LOCK_EN2 << 10) | (LOCK_EN1 << 9) | (LOCK_EN0 << 8) | (SWI_LIMIT_THR << 4) | (HWI_LIMIT_THR << 1) | (IPDAS_HWI_LIMIT << 0);
        drv10983_config.config[5] = (SPD_CTRL_MD << 15) | (PWM_FREQ << 14) | (KT_LCK_THR << 12) | (AVS_IND_EN << 11) | (AVS_M_EN << 10) | (AVS_MMD << 9) | (IPD_RIS_MD << 8) | (CLOOP_DIS << 7) | (CIS_LP_ACCEL << 4) | (DUTY_CYCLE_LIMIT << 2) | (SLEW_RATE << 0);
        drv10983_config.config[6] = (IPD_ADVC_AG << 14) | (IPD_CURR_THR << 10) | (IPD_CLK << 8) | (CTRL_COEF << 5) | (DEAD_TIME << 0);

        uint8_t value[2] = {0};
        DRV10983_Status_t status;

        for (uint8_t i = 0; i < 7; i++)
        {
            value[1] = (uint8_t)(value[i] >> 8);
            value[0] = (uint8_t)(value[i] & 0xFF);
            status = HAL_I2C_Mem_Write(
                I2Cx,
                (DRV10983_ADDR << 1),
                CONFIG_1 + i,
                I2C_MEMADD_SIZE_8BIT,
                value,
                2,
                I2C_TIMEOUT
                );
            if (status != DRV10983_OK)
            {
                return status;
            }
        }

        key[0] = EE_WRN_EN | EEPROM_MASS_EN;
        key[1] = 0;

        status = HAL_I2C_Mem_Write(
        I2Cx,
        (DRV10983_ADDR << 1),
        EEPROM_PROG_5,
        I2C_MEMADD_SIZE_8BIT,
        key,
        2,
        I2C_TIMEOUT
        );

        DRV_Disable_EEPROM_Programming(I2Cx);

        return status;
    }
    else
    {
        return DRV10983_ERROR;
    }

}

DRV10983_Status_t DRV_EEPROM_MassInit(I2C_HandleTypeDef *I2Cx)
{

}

#endif

#if PWM_ENABLE

DRV10983_Status_t DRV_PWM_Init(TIM_HandleTypeDef *htim)
{
    HAL_StatusTypeDef status = HAL_TIM_PWM_Start (*htim, channel);
    htim->CCR1 = 0;
    return status;
}

DRV10983_Status_t DRV_PWM_Start(TIM_HandleTypeDef *htim)
{
    HAL_StatusTypeDef status =HAL_TIM_PWM_Start (*htim, channel);
    return status;
}

DRV10983_Status_t DRV_PWM_CtrlSpeed(TIM_HandleTypeDef *htim, uint16_t speed)
{

}

#endif

#if ANALOG_ENABLE

DRV10983_Status_t DRV_DAC_Init(DAC_HandleTypeDef * hdac, uint32_t Channel)
{
    if (HAL_DAC_Init(*hdac) != HAL_OK)
    {
        return DRV10983_ERROR;
    }
    if (HAL_DAC_MspInit (*hdac) != HAL_OK)
    {
        return DRV10983_ERROR;
    }
    HAL_StatusTypeDef status = HAL_DAC_Start (*hdac, Channel);
    return status;
}

DRV10983_Status_t DRV_DAC_Stop(DAC_HandleTypeDef * hdac, uint32_t Channel)
{
    HAL_StatusTypeDef status = HAL_DAC_Stop_DMA(*hdac, Channel);
    return status;
}

DRV10983_Status_t DRV_DAC_SetSpeed(DAC_HandleTypeDef * hdac, uint32_t Channel, uint32_t speed)
{
    HAL_StatusTypeDef status = HAL_DAC_SetValue (*hdac,
                                                Channel,
                                                ALIGNEMENT,
                                                speed
                                                );
    return status;
}

#endif

