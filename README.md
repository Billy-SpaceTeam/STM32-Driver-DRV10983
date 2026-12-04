# STM32 Driver DRV10983

Bibliothèque STM32 pour contrôler le driver moteur **TI DRV10983** (3-Phase Sensorless BLDC) via **PWM** et **I2C**.
Développé pour le projet **Billy-CubeSat** (On-board Computer & ADCS) par la **Billy-SpaceTeam**.

[![License](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![Status](https://img.shields.io/badge/status-active-success.svg)]()
[![Language](https://img.shields.io/badge/language-C-orange.svg)]()
[![Platform](https://img.shields.io/badge/platform-STM32L0-red.svg)]()

---

## 📋 Table des matières

- [Caractéristiques](#-caractéristiques)
- [Architecture matérielle](#-architecture-matérielle)
- [Installation](#-installation)
- [Configuration](#-configuration)
- [API - PWM](#-api---pwm)
- [API - I2C](#-api---i2c)
- [Structure de données](#-structure-de-données)
- [Codes de retour](#-codes-de-retour)
- [Exemple d'utilisation](#-exemple-dutilisation)
- [Registres DRV10983](#-registres-drv10983)
- [Licence](#-licence)

---

## ✨ Caractéristiques

- **Contrôle PWM** : Vitesse moteur via signal PWM (PA15 / TIM2_CH1)
- **Interface I2C** : Lecture/écriture registres (adresse 0x52 7-bit)
- **Gestion d'erreurs** : Codes de retour typés (`DRV10983_Status_t`)
- **Configuration flexible** : Activation conditionnelle PWM/I2C via macros
- **Compatible STM32 HAL** : Utilise `HAL_TIM`, `HAL_I2C`
- **Sans blocage obligatoire** : Retour de status optionnel à l'appel

---

## 🔧 Architecture matérielle

| Signal | Pin STM32 | Timer/Canal | Fonction |
|--------|-----------|-------------|----------|
| **Driver X (Roll)**  | PA15  | TIM2_CH1 | PWM Speed Control |
| **Driver Y (Pitch)** | PB3   | TIMx_CHy | PWM Speed Control |
| **Driver Z (Yaw)**   | PB10  | TIMx_CHy | PWM Speed Control |
| **I2C SDA/SCL**      | PB8/PB9 | I2C1    | Registres DRV10983 |

**Fréquence PWM** : 20 kHz (configurable 100 Hz – 100 kHz)  
**Adresse I2C** : `0x52` (7-bit) → `0xA4` (8-bit write)

### Seuils duty cycle minimum (sortie mode Sleep)

| Fréquence PWM | Duty Cycle Minimum |
|---------------|-------------------|
| 0.1 – 0.5 kHz | 14% |
| 0.5 – 1 kHz   | 11% |
| 1 – 50 kHz    | 9%  |
| 50 – 100 kHz  | 4%  |
| 100 kHz       | 3.5% |

---

## 📦 Installation

1. Copier les fichiers dans votre projet STM32CubeIDE / CMake :
   ```
   Core/Inc/Driver_DRV10983.h
   Core/Src/Driver_DRV10983.c
   ```

2. Inclure le header :
   ```c
   #include "Driver_DRV10983.h"
   ```

3. Activer les modules souhaités dans `Driver_DRV10983.h` :
   ```c
   #define PWM_ENABLE  true
   #define I2C_ENABLE  true
   ```

4. Initialiser les périphériques HAL avant usage :
   - `MX_TIM2_Init()` pour PWM
   - `MX_I2C1_Init()` pour I2C

---

## ⚙️ Configuration

Dans `Driver_DRV10983.h` :

```c
// Activation modules
#define PWM_ENABLE    true   // Active fonctions PWM
#define I2C_ENABLE    true   // Active fonctions I2C
#define DEBUG         false  // Active printf de debug

// Paramètres
#define DRV10983_ADDR  0x52      // Adresse I2C 7-bit
#define I2C_TIMEOUT    100       // Timeout I2C (ms)
#define Freq_PWM       20000     // Fréquence PWM par défaut (Hz)
```

---

## 🎛️ API - PWM

### `PWM_Init`
```c
DRV10983_Status_t PWM_Init(void);
```
Démarre le signal PWM sur PA15 (TIM2_CH1).  
**Prérequis** : `MX_TIM2_Init()` déjà appelé.

**Retour** : `DRV10983_OK` toujours (void dans implémentation actuelle).

---

### `PWM_Set_DutyCycle`
```c
DRV10983_Status_t PWM_Set_DutyCycle(uint8_t duty_percent);
```
Définit le rapport cyclique du PWM.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `duty_percent` | `uint8_t` | 0 à 100% (clamé à 100 max) |

**Retour** : `DRV10983_OK` toujours (void dans implémentation actuelle).

---

## 📡 API - I2C

### `I2C_DRV_Init`
```c
DRV10983_Status_t I2C_DRV_Init(I2C_HandleTypeDef *I2Cx);
```
Vérifie la présence du DRV10983 en lisant le registre `DEVICE_ID` (0x08).

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C (ex: `&hi2c1`) |

**Retour** :
- `DRV10983_OK` (true) : Driver détecté
- `DRV10983_ERROR` (false) : Driver absent ou erreur bus

---

### `I2C_Read_SPEED`
```c
DRV10983_Status_t I2C_Read_SPEED(void);
```
Lit la vitesse moteur depuis le registre `MOTOR_SPEED` (0x01) et stocke dans `drv10983_dev.SPEED`.

**Retour** : Valeur brute de vitesse (uint16_t) — **Note** : signature actuelle retourne la valeur, pas le status.

---

### `I2C_Read_PERIOD`
```c
DRV10983_Status_t I2C_Read_PERIOD(void);
```
Lit la période moteur depuis le registre `MOTOR_PERIOD` (0x02) et stocke dans `drv10983_dev.PERIOD`.

**Retour** : Valeur brute de période (uint16_t) — **Note** : signature actuelle retourne la valeur, pas le status.

---

## 📊 Structure de données

```c
typedef struct {
    uint16_t SPEED;   // Vitesse lue via I2C (registre 0x01)
    uint16_t PERIOD;  // Période lue via I2C (registre 0x02)
} drv10983_data_t;

// Instance globale (définie dans .c, extern dans .h)
extern drv10983_data_t drv10983_dev;
```

Accès direct après lecture I2C :
```c
I2C_Read_SPEED();
uint16_t current_speed = drv10983_dev.SPEED;
```

---

## 🏷️ Codes de retour

```c
typedef enum {
    DRV10983_OK       = 0x00,  // Succès
    DRV10983_ERROR    = 0x01,  // Erreur générique
    DRV10983_BUSY     = 0x02,  // Périphérique occupé
    DRV10983_TIMEOUT  = 0x03   // Timeout communication
} DRV10983_Status_t;
```

**Usage optionnel** : Le retour peut être ignoré sans warning compilateur.
```c
// Sans récupérer le status (OK)
I2C_Read_SPEED();

// Avec récupération (OK)
DRV10983_Status_t status = I2C_DRV_Init(&hi2c1);
if (status == DRV10983_OK) { ... }
```

---

## 💡 Exemple d'utilisation

```c
#include "Driver_DRV10983.h"

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    
    MX_GPIO_Init();
    MX_I2C1_Init();    // Initialise hi2c1
    MX_TIM2_Init();    // Initialise htim2 (PWM 20kHz sur PA15)
    
    // 1. Init PWM
    PWM_Init();                    // Démarre PWM à 0%
    PWM_Set_DutyCycle(20);         // 20% duty cycle (sortie sleep)
    
    // 2. Vérification I2C
    if (I2C_DRV_Init(&hi2c1) == DRV10983_OK) {
        // Driver détecté
    }
    
    // 3. Boucle principale
    while (1)
    {
        // Lecture vitesse (stocke dans drv10983_dev.SPEED)
        I2C_Read_SPEED();
        I2C_Read_PERIOD();
        
        // Utilisation des valeurs
        uint16_t speed  = drv10983_dev.SPEED;
        uint16_t period = drv10983_dev.PERIOD;
        
        // Ajustement PWM selon vitesse cible
        // PWM_Set_DutyCycle(calcul_duty(speed));
        
        HAL_Delay(100);  // 10 Hz polling
    }
}
```

---

## 📝 Registres DRV10983

### READ ONLY
| Registre | Adresse | Description |
|----------|---------|-------------|
| `FAULT_REG`      | 0x00 | Registre de fautes |
| `MOTOR_SPEED`    | 0x01 | Vitesse moteur |
| `MOTOR_PERIOD`   | 0x02 | Période électrique |
| `MOTOR_KIT`      | 0x03 | Constante moteur |
| `MOTOR_CURRENT`  | 0x04 | Courant moteur |
| `IPD_POS`        | 0x05 | Position IPD + tension alimentation |
| `SPEED_CMD`      | 0x06 | Commande vitesse + buffer |
| `ANALOG_IN_LVL`  | 0x07 | Niveau entrée analogique |
| `DEVICE_ID`      | 0x08 | ID dispositif + révision |

### CONTROL
| Registre | Adresse | Description |
|----------|---------|-------------|
| `SPEED_CTRL`     | 0x30 | Contrôle vitesse |
| `EEPROM_PROG_1-6`| 0x31-0x36 | Programmation EEPROM |
| `EECTRL`         | 0x60 | Contrôle EEPROM |

### EEPROM (valeurs par défaut)
| Registre | Adresse | Défaut |
|----------|---------|--------|
| `CONFIG_1` | 0x90 | 0x1048 |
| `CONFIG_2` | 0x91 | 0x2F3B |
| `CONFIG_3` | 0x92 | 0x0050 |
| `CONFIG_4` | 0x93 | 0x1B8A |
| `CONFIG_5` | 0x94 | 0x3FAF |
| `CONFIG_6` | 0x95 | 0x3C43 |
| `CONFIG_7` | 0x96 | 0xA16A |

---

## 📄 Licence

Copyright (c) 2026 Billy-SpaceTeam.

Licencié sous **Apache License 2.0** - voir le fichier [LICENSE](LICENSE) pour détails.

```
http://www.apache.org/licenses/LICENSE-2.0
```

---

## 👥 Équipe

**Billy-SpaceTeam** - Firmware Team  
Projet : **Billy-CubeSat** (OBC & ADCS)  
GitHub : https://github.com/Billy-SpaceTeam/Billy-CubeSat