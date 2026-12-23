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
- [API - I2C (détaillé)](#-api---i2c-détaillé)
- [API - PWM](#-api---pwm)
- [Structures de données](#-structures-de-données)
- [Codes de retour](#-codes-de-retour)
- [Exemple d'utilisation I2C](#-exemple-dutilisation-i2c)
- [Exemple d'utilisation PWM](#-exemple-dutilisation-pwm)
- [Registres DRV10983](#-registres-drv10983)
- [Licence](#-licence)
- [Équipe](#-équipe)

---

## ✨ Caractéristiques

- **Contrôle PWM** : Vitesse moteur via signal PWM (PA15 / TIM2_CH1)
- **Interface I2C** : Lecture/écriture des registres (adresse 0x52 7-bit)
- **Lecture de tous les registres** : vitesse, période, Kt, courant, IPD, commande, défauts
- **Programmation EEPROM** : lecture/écriture individuelle ou masse des registres CONFIG
- **Gestion d'erreurs** : Codes de retour typés (`DRV10983_Status_t`)
- **Configuration flexible** : Activation conditionnelle PWM/I2C via macros de compilation
- **Compatible STM32 HAL** : Utilise `HAL_TIM`, `HAL_I2C`

---

## 🔧 Architecture matérielle

| Signal | Pin STM32 | Timer/Canal | Fonction |
|--------|-----------|-------------|----------|
| **Driver X (Roll)**  | PA15  | TIM2_CH1 | PWM Speed Control |
| **Driver Y (Pitch)** | PB3   | TIMx_CHy | PWM Speed Control |
| **Driver Z (Yaw)**   | PB10  | TIMx_CHy | PWM Speed Control |
| **I2C SDA**          | PB9   | I2C1     | Registres DRV10983 |
| **I2C SCL**          | PB8   | I2C1     | Registres DRV10983 |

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

4. Initialiser les périphériques HAL avant usage (généré par STM32CubeMX) :
   - `MX_TIM2_Init()` pour PWM (PA15 / TIM2_CH1)
   - `MX_I2C1_Init()` pour I2C (PB8/PB9)

---

## ⚙️ Configuration

Dans `Driver_DRV10983.h` :

```c
// Activation modules
#define PWM_ENABLE    true   // Active fonctions PWM
#define I2C_ENABLE    true   // Active fonctions I2C
#define ANALOG_ENABLE false  // Active fonctions analogique (non implémenté)

// Paramètres
#define DRV10983_ADDR  0x52      // Adresse I2C 7-bit
#define I2C_TIMEOUT    100       // Timeout I2C (ms)
#define EEPROM_CONFIG  true      // Config EEPROM à l'initialisation
#define EEPROM_TIMOUT  50        // Timeout EEPROM (ms)
```

---

## 📡 API - I2C (détaillé)

Toutes les fonctions I2C prennent en paramètre un pointeur vers un handle I2C HAL (`I2C_HandleTypeDef *I2Cx`, typiquement `&hi2c1`) et retournent un `DRV10983_Status_t`.

### 1. `DRV_Init` — Initialisation du driver

```c
DRV10983_Status_t DRV_Init(I2C_HandleTypeDef *I2Cx);
```

**Description** : Initialise le DRV10983. Lit le registre `DEVICE_ID` (0x08) pour vérifier la présence du driver et stocke l'ID et la révision dans la structure `drv10983`. Si `EEPROM_CONFIG` est activé, écrit aussi la configuration EEPROM en masse.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C (ex: `&hi2c1`) |

**Retour** :
- `DRV10983_OK` : Initialisation réussie, driver détecté
- `DRV10983_ERROR` / `DRV10983_TIMEOUT` : Erreur de communication I2C

**Exemple** :
```c
if (DRV_Init(&hi2c1) == DRV10983_OK) {
    // Driver détecté et prêt
}
```

---

### 2. `DRV_Read_All` — Lecture de tous les registres

```c
DRV10983_Status_t DRV_Read_All(I2C_HandleTypeDef *I2Cx);
```

**Description** : Lit séquentiellement tous les registres de lecture du DRV10983 et stocke les valeurs dans la structure globale `drv10983`. Appelle en interne :
`DRV_Read_SPEED`, `DRV_Read_PERIOD`, `DRV_Read_Kt`, `DRV_Read_Current`,
`DRV_Read_IPD`, `DRV_Read_Cmd_Speed`, `DRV_Read_Analog_Lvl`.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |

**Retour** : `DRV10983_OK` en cas de succès, code d'erreur sinon.

**Exemple** :
```c
DRV_Read_All(&hi2c1);
uint16_t speed   = drv10983.SPEED;
uint16_t period  = drv10983.PERIOD;
uint16_t current = drv10983.CURRENT;
```

---

### 3. `DRV_Read_SPEED` — Lecture de la vitesse moteur

```c
DRV10983_Status_t DRV_Read_SPEED(I2C_HandleTypeDef *I2Cx);
```

**Description** : Lit le registre `MOTOR_SPEED` (0x01). La valeur lue est stockée dans `drv10983.SPEED` (en RPM ou ticks internes selon configuration).

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### 4. `DRV_Read_PERIOD` — Lecture de la période moteur

```c
DRV10983_Status_t DRV_Read_PERIOD(I2C_HandleTypeDef *I2Cx);
```

**Description** : Lit le registre `MOTOR_PERIOD` (0x02). La valeur est multipliée par 10 et stockée dans `drv10983.PERIOD` (période électrique en µs × 10).

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### 5. `DRV_CTRL_SPEED` — Contrôle de la vitesse via I2C

```c
DRV10983_Status_t DRV_CTRL_SPEED(I2C_HandleTypeDef *I2Cx, uint16_t speed);
```

**Description** : Écrit la commande de vitesse dans le registre `SPEED_CTRL` (0x30). Nécessite que le bit `OVER_RIDE_SPEED` soit configuré dans l'EEPROM pour que le contrôle I2C prenne effet.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |
| `speed` | `uint16_t` | Valeur cible de vitesse (RPM) |

**Retour** : `DRV10983_OK` ou code d'erreur.

**Exemple** :
```c
DRV_CTRL_SPEED(&hi2c1, 1500);  // Consigne 1500 RPM
```

---

### 6. `DRV_I2C_FAULT` — Lecture du registre de fautes

```c
uint16_t DRV_I2C_FAULT(I2C_HandleTypeDef *I2Cx);
```

**Description** : Lit le registre `FAULT_REG` (0x00) et retourne le masque 16-bit des fautes (0 = aucune faute). Utilisez les masques définis pour tester chaque faute :
`OVER_TEMP`, `TEMP_WARNING`, `VCC_OV`, `VREG_OC`, `OVER_CURR`, `CP_UVLO`,
`VREG_UVLO`, `VCC_UVLO`, `V3P3_UVLO`.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |

**Retour** : Masque 16-bit des fautes (0 = OK).

**Exemple** :
```c
uint16_t faults = DRV_I2C_FAULT(&hi2c1);
if (faults & OVER_TEMP) {
    // Surchauffe détectée
}
if (faults & OVER_CURR) {
    // Surintensité détectée
}
```

---

### 7. `DRV_Read_Kt` — Lecture de la constante moteur Kt

```c
DRV10983_Status_t DRV_Read_Kt(I2C_HandleTypeDef *I2Cx);
```

**Description** : Lit le registre `MOTOR_KIT` (0x03). Valeur stockée dans `drv10983_data.KT` (unités internes).

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### 8. `DRV_Read_Current` — Lecture du courant moteur

```c
DRV10983_Status_t DRV_Read_Current(I2C_HandleTypeDef *I2Cx);
```

**Description** : Lit le registre `MOTO_CURRENT` (0x04). Valeur stockée dans `drv10983_data.CURRENT` (unités internes, mA ou similaire).

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### 9. `DRV_Read_IPD` — Lecture position IPD et tension d'alimentation

```c
DRV10983_Status_t DRV_Read_IPD(I2C_HandleTypeDef *I2Cx);
```

**Description** : Lit le registre `IPD_POS` (0x05). Stocke la position de détection initiale (`IPD_POSITION`) et la tension d'alimentation (`SUPPLY_VOLTAGE`) dans `drv10983_data`. IPD = Initial Position Detection.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### 10. `DRV_Read_Cmd_Speed` — Lecture de la commande de vitesse

```c
DRV10983_Status_t DRV_Read_Cmd_Speed(I2C_HandleTypeDef *I2Cx);
```

**Description** : Lit le registre `ANALOG_IN_LVL` (0x07). Stocke la valeur de commande vitesse et son buffer dans `drv10983_data.CMD_SPEED` et `drv10983_data.CMD_SPEED_BUFFER`.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### 11. `DRV_Read_Analog_Lvl` — Lecture du niveau entrée analogique

```c
DRV10983_Status_t DRV_Read_Analog_Lvl(I2C_HandleTypeDef *I2Cx);
```

**Description** : Alias de `DRV_Read_Cmd_Speed()`. Lit le même registre `ANALOG_IN_LVL` (0x07) et stocke le résultat dans `drv10983_data.ANALOG_LVL`.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### 12. `DRV_Enable_EEPROM_Programming` — Activer le mode programmation EEPROM

```c
bool DRV_Enable_EEPROM_Programming(I2C_HandleTypeDef *I2Cx);
```

**Description** : Active le mode programmation EEPROM. Écrit la séquence de reset et la clé de déverrouillage (`0xC0DE`) dans le registre `EEPROM_PROG_1` (0x31), puis poll le bit `EE_READY_STATUS` dans `EEPROM_PROG_2` (0x32) jusqu'à disponibilité ou timeout.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |

**Retour** : `true` si le mode programmation est activé, `false` en cas d'échec ou timeout.

---

### 13. `DRV_Disable_EEPROM_Programming` — Désactiver le mode programmation EEPROM

```c
bool DRV_Disable_EEPROM_Programming(I2C_HandleTypeDef *I2Cx);
```

**Description** : Désactive le mode programmation EEPROM. Efface le bit `EE_READY_STATUS` dans `EEPROM_PROG_5` (0x35) et poll jusqu'à confirmation ou timeout.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |

**Retour** : `true` si le mode est désactivé, `false` en cas d'échec ou timeout.

---

### 14. `DRV_EEPROM_Individual_Read` — Lecture individuelle d'un registre EEPROM

```c
DRV10983_Status_t DRV_EEPROM_Individual_Read(I2C_HandleTypeDef *I2Cx, uint8_t address);
```

**Description** : Lit un registre EEPROM individuellement. Active le mode programmation, configure l'accès individuel, lit la valeur dans `drv10983_register`, puis désactive le mode programmation.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |
| `address` | `uint8_t` | Adresse du registre EEPROM à lire (0x90-0x96) |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### 15. `DRV_EEPROM_Individual_Write` — Écriture individuelle d'un registre EEPROM

```c
DRV10983_Status_t DRV_EEPROM_Individual_Write(I2C_HandleTypeDef *I2Cx, uint8_t address, uint16_t value);
```

**Description** : Écrit une valeur 16-bit dans un registre EEPROM individuellement. Active le mode programmation, écrit l'adresse et la valeur via `EEPROM_PROG_3` (0x33) et `EEPROM_PROG_6` (0x36), puis désactive le mode programmation.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |
| `address` | `uint8_t` | Adresse du registre EEPROM à écrire (0x90-0x96) |
| `value` | `uint16_t` | Valeur 16-bit à écrire |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### 16. `DRV_EEPROM_Mass_Read` — Lecture en masse des registres CONFIG

```c
DRV10983_Status_t DRV_EEPROM_Mass_Read(I2C_HandleTypeDef *I2Cx);
```

**Description** : Lit tous les registres de configuration `CONFIG_1` à `CONFIG_7` (0x90-0x96) séquentiellement.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### 17. `DRV_EEPROM_Mass_Write` — Écriture en masse des registres CONFIG

```c
DRV10983_Status_t DRV_EEPROM_Mass_Write(I2C_HandleTypeDef *I2Cx);
```

**Description** : Écrit tous les registres de configuration `CONFIG_1` à `CONFIG_7` depuis le tableau `drv10983_config.config`.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `I2Cx` | `I2C_HandleTypeDef*` | Pointeur handle I2C |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

## 🎛️ API - PWM

Nécessite `#define PWM_ENABLE true`. Les fonctions prennent un handle TIMER et un canal HAL (`uint32_t`, ex: `TIM_CHANNEL_1`).

### `DRV_PWM_Init` — Initialisation PWM

```c
DRV10983_Status_t DRV_PWM_Init(TIM_HandleTypeDef *htim, uint32_t channel);
```

**Description** : Démarre la sortie PWM sur le timer/canal spécifié et met le rapport cyclique à 0 (sortie du mode Sleep du driver).

**Prérequis** : `MX_TIMx_Init()` déjà appelé (ex: `MX_TIM2_Init()` pour PA15/TIM2_CH1).

| Paramètre | Type | Description |
|-----------|------|-------------|
| `htim` | `TIM_HandleTypeDef*` | Pointeur handle TIMER (ex: `&htim2`) |
| `channel` | `uint32_t` | Canal TIMER (ex: `TIM_CHANNEL_1`) |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### `DRV_PWM_Start` — Démarrage PWM

```c
DRV10983_Status_t DRV_PWM_Start(TIM_HandleTypeDef *htim, uint32_t channel);
```

**Description** : Démarre la sortie PWM sur le timer/canal spécifié.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `htim` | `TIM_HandleTypeDef*` | Pointeur handle TIMER |
| `channel` | `uint32_t` | Canal TIMER |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### `DRV_PWM_CtrlSpeed` — Contrôle de la vitesse par PWM

```c
DRV10983_Status_t DRV_PWM_CtrlSpeed(TIM_HandleTypeDef *htim, uint32_t channel, uint16_t speed);
```

**Description** : Contrôle la vitesse moteur via le rapport cyclique PWM. À implémenter selon la courbe vitesse/duty cycle souhaitée.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `htim` | `TIM_HandleTypeDef*` | Pointeur handle TIMER |
| `channel` | `uint32_t` | Canal TIMER |
| `speed` | `uint16_t` | Valeur cible de vitesse |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

## 📈 API - DAC (Analog)

Nécessite `#define ANALOG_ENABLE true`. Les fonctions prennent un handle DAC et un canal HAL (`uint32_t`, ex: `DAC_CHANNEL_1`).

### `DRV_DAC_Init` — Initialisation DAC

```c
DRV10983_Status_t DRV_DAC_Init(DAC_HandleTypeDef *hdac, uint32_t Channel);
```

**Description** : Initialise le DAC et démarre la sortie sur le canal spécifié pour le contrôle analogique de la vitesse.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `hdac` | `DAC_HandleTypeDef*` | Pointeur handle DAC (ex: `&hdac1`) |
| `Channel` | `uint32_t` | Canal DAC (ex: `DAC_CHANNEL_1`) |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### `DRV_DAC_Stop` — Arrêt DAC

```c
DRV10983_Status_t DRV_DAC_Stop(DAC_HandleTypeDef *hdac, uint32_t Channel);
```

**Description** : Arrête la sortie DAC DMA sur le canal spécifié.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `hdac` | `DAC_HandleTypeDef*` | Pointeur handle DAC |
| `Channel` | `uint32_t` | Canal DAC |

**Retour** : `DRV10983_OK` ou code d'erreur.

---

### `DRV_DAC_SetSpeed` — Contrôle de la vitesse par DAC

```c
DRV10983_Status_t DRV_DAC_SetSpeed(DAC_HandleTypeDef *hdac, uint32_t Channel, uint32_t speed);
```

**Description** : Définit la valeur de sortie DAC (selon `ALIGNEMENT`) pour contrôler la vitesse moteur par entrée analogique.

| Paramètre | Type | Description |
|-----------|------|-------------|
| `hdac` | `DAC_HandleTypeDef*` | Pointeur handle DAC |
| `Channel` | `uint32_t` | Canal DAC |
| `speed` | `uint32_t` | Valeur cible de vitesse (DAC) |

**Retour** : `DRV10983_OK` ou code d'erreur.

## 📊 Structures de données

Définies dans `Driver_DRV10983.h`, instanciées dans `Driver_DRV10983.c`.

### `drv10983_data_t` — Données lues via I2C

```c
typedef struct {
    uint8_t  ID;                 // ID dispositif (registre 0x08)
    uint8_t  REVISION_ID;        // Révision (registre 0x08)
    uint16_t SPEED;              // Vitesse moteur (registre 0x01)
    uint16_t PERIOD;             // Période électrique ×10 (registre 0x02)
    uint16_t KT;                 // Constante moteur (registre 0x03)
    uint16_t CURRENT;            // Courant moteur (registre 0x04)
    uint8_t  IPD_POSITION;       // Position IPD (registre 0x05)
    uint8_t  SUPPLY_VOLTAGE;     // Tension d'alimentation (registre 0x05)
    uint8_t  CMD_SPEED;          // Commande vitesse (registre 0x07)
    uint8_t  CMD_SPEED_BUFFER;   // Buffer commande vitesse (registre 0x07)
    uint16_t ANALOG_LVL;         // Niveau entrée analogique (registre 0x07)
} drv10983_data_t;

extern drv10983_data_t drv10983;
```

### `drv10983_fault_t` — Registre de fautes (bitfield)

```c
typedef union {
    uint16_t raw;
    struct {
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

extern drv10983_fault_t drv10983_fault;
```

### `drv10983_register_t` — Registre EEPROM individuel

```c
typedef struct {
    uint8_t  REGISTER_ADDRESS;
    uint16_t REGISTER_VALUE;
} drv10983_register_t;

extern drv10983_register_t drv10983_register;
```

### `drv10983_Config_t` — Configuration EEPROM (7 registres)

```c
typedef struct {
    uint16_t config[7];
} drv10983_Config_t;

extern drv10983_Config_t drv10983_config;
```

---

## 🏷️ Codes de retour

```c
typedef enum {
    DRV10983_OK       = 0x00U,  // Succès
    DRV10983_ERROR    = 0x01U,  // Erreur générique
    DRV10983_BUSY     = 0x02U,  // Périphérique occupé
    DRV10983_TIMEOUT  = 0x03U   // Timeout communication
} DRV10983_Status_t;
```

Le retour peut être ignoré sans warning compilateur, mais il est recommandé de le vérifier après `DRV_Init` et les opérations critiques.

---

## 💡 Exemple d'utilisation I2C (recommandé)

```c
#include "Driver_DRV10983.h"
#include "main.h"

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_I2C1_Init();    // Initialise &hi2c1 (PB8/PB9)

    /* 1. Initialisation du driver DRV10983 via I2C */
    if (DRV_Init(&hi2c1) != DRV10983_OK) {
        // Erreur : driver non détecté ou bus I2C en panne
        while (1);
    }

    /* 2. Boucle principale - lecture périodique des registres */
    while (1)
    {
        /* Lecture de tous les registres en une fois */
        if (DRV_Read_All(&hi2c1) == DRV10983_OK) {
            uint16_t speed   = drv10983.SPEED;      // registre 0x01
            uint16_t period  = drv10983.PERIOD;     // registre 0x02
            uint16_t current = drv10983.CURRENT;    // registre 0x04
        }

        /* Lecture individuelle de la vitesse */
        DRV_Read_SPEED(&hi2c1);

        /* Contrôle de la vitesse via I2C (nécessite OVER_RIDE_SPEED en EEPROM) */
        DRV_CTRL_SPEED(&hi2c1, 1500);  // consigne 1500 RPM

        /* Vérification des fautes */
        uint16_t faults = DRV_I2C_FAULT(&hi2c1);
        if (faults & (OVER_TEMP | OVER_CURR)) {
            // Gestion de la faute (alarme, arrêt, etc.)
        }

        HAL_Delay(100);  // Polling à 10 Hz
    }
}
```

---

## 💡 Exemple d'utilisation PWM

```c
#include "Driver_DRV10983.h"
#include "main.h"

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_TIM2_Init();    // Initialise &htim2 (PA15 / TIM2_CH1, 20 kHz)
    MX_I2C1_Init();    // Optionnel, pour lecture des registres

    /* 1. Initialisation PWM (sortie à 0% duty cycle) */
    DRV_PWM_Init(&htim2, TIM_CHANNEL_1);

    /* 2. Démarrage PWM */
    DRV_PWM_Start(&htim2, TIM_CHANNEL_1);

    /* 3. Contrôle de la vitesse (à implémenter selon besoin) */
    // DRV_PWM_CtrlSpeed(&htim2, TIM_CHANNEL_1, 2000);

    while (1)
    {
        HAL_Delay(100);
    }
}
```

---

## 📝 Registres DRV10983

### READ ONLY

| Registre | Adresse | Description |
|----------|---------|-------------|
| `FAULT_REG`      | 0x00 | Registre de fautes (bitfield) |
| `MOTOR_SPEED`    | 0x01 | Vitesse moteur |
| `MOTOR_PERIOD`   | 0x02 | Période électrique |
| `MOTOR_KIT`      | 0x03 | Constante moteur Kt |
| `MOTO_CURRENT`   | 0x04 | Courant moteur |
| `IPD_POS`        | 0x05 | Position IPD + tension alimentation |
| `SPEED_CMD`      | 0x06 | Commande vitesse + buffer |
| `ANALOG_IN_LVL`  | 0x07 | Niveau entrée analogique |
| `DEVICE_ID`      | 0x08 | ID dispositif + révision |

### CONTROL

| Registre | Adresse | Description |
|----------|---------|-------------|
| `SPEED_CTRL`     | 0x30 | Contrôle de la vitesse |
| `EEPROM_PROG_1-6`| 0x31-0x36 | Programmation EEPROM |
| `EECTRL`         | 0x60 | Contrôle EEPROM |

### EEPROM (valeurs par défaut datasheet)

| Registre | Adresse | Défaut |
|----------|---------|--------|
| `CONFIG_1` | 0x90 | 0x1048 |
| `CONFIG_2` | 0x91 | 0x2F3B |
| `CONFIG_3` | 0x92 | 0x0050 |
| `CONFIG_4` | 0x93 | 0x1B8A |
| `CONFIG_5` | 0x94 | 0x3FAF |
| `CONFIG_6` | 0x95 | 0x3C43 |
| `CONFIG_7` | 0x96 | 0x16A |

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
