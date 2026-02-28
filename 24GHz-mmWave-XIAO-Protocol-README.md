# 24GHz mmWave Sensor for XIAO - Communication Protocol Documentation

## Table of Contents
1. [Hardware Overview](#hardware-overview)
2. [Communication Interface](#communication-interface)
3. [Protocol Data Format](#protocol-data-format)
4. [Command Protocol](#command-protocol)
5. [Configuration Commands](#configuration-commands)
6. [Data Output Protocol](#data-output-protocol)
7. [Command Configuration Flow](#command-configuration-flow)
8. [ESP32-C3 SuperMini Integration](#esp32-c3-supermini-integration)

---

## Hardware Overview

### Module Specifications
- **Sensor Type**: 24GHz mmWave Radar - Human Static Presence Detection
- **Detection Method**: Motion and Stationary Target Detection
- **Interface**: UART (TTL Level)
- **Bluetooth**: Integrated (Default ON)
- **Firmware Version**: V1.00 (Initial Release: 2023-11-07)

### Pin Definition

| Pin Number | Pin Name | Function | Description |
|------------|----------|----------|-------------|
| 1 | 5V | Power Supply | 5V DC Power Input |
| 2 | GND | Ground | Ground Reference |
| 3 | RX | UART Receive | Serial Data Input (TTL Level) |
| 4 | TX | UART Transmit | Serial Data Output (TTL Level) |
| 5 | IO1 | GPIO | General Purpose I/O |
| 6 | IO2 | GPIO | General Purpose I/O |

**Note**: The sensor module is designed for XIAO form factor but can be adapted to other controllers like ESP32-C3 SuperMini using the UART interface.

---

## Communication Interface

### UART Configuration

| Parameter | Value | Notes |
|-----------|-------|-------|
| **Default Baud Rate** | 256000 | Configurable (9600 - 460800) |
| **Data Bits** | 8 | Fixed |
| **Stop Bits** | 1 | Fixed |
| **Parity** | None | No parity checking |
| **Flow Control** | None | Not used |
| **Level** | TTL | 3.3V/5V compatible |

### Supported Baud Rates

| Index | Baud Rate |
|-------|-----------|
| 0x0001 | 9600 |
| 0x0002 | 19200 |
| 0x0003 | 38400 |
| 0x0004 | 57600 |
| 0x0005 | 115200 |
| 0x0006 | 230400 |
| 0x0007 | 256000 (Default) |
| 0x0008 | 460800 |

---

## Protocol Data Format

### Byte Order
- **Endianness**: Little-endian (small-end format)
- **Data Format**: All values in hexadecimal
- **Multi-byte Values**: LSB first

### Command Frame Format

#### Send Command Frame Structure

| Field | Size | Value | Description |
|-------|------|-------|-------------|
| Frame Header | 4 bytes | `FD FC FB FA` | Fixed start marker |
| Data Length | 2 bytes | Variable | Length of intra-frame data |
| Intra-frame Data | N bytes | See below | Command word + command value |
| Frame End | 4 bytes | `04 03 02 01` | Fixed end marker |

#### Intra-frame Data Format (Send)

| Field | Size | Description |
|-------|------|-------------|
| Command Word | 2 bytes | Command identifier |
| Command Value | N bytes | Command-specific parameters |

#### ACK Response Frame Structure

| Field | Size | Value | Description |
|-------|------|-------|-------------|
| Frame Header | 4 bytes | `FD FC FB FA` | Fixed start marker |
| Data Length | 2 bytes | Variable | Length of intra-frame data |
| Intra-frame Data | N bytes | See below | ACK data |
| Frame End | 4 bytes | `04 03 02 01` | Fixed end marker |

#### Intra-frame Data Format (ACK)

| Field | Size | Description |
|-------|------|-------------|
| Command Word | 2 bytes | Original command + 0x0100 |
| ACK Status | 2 bytes | 0x0000 = Success, 0x0001 = Failure |
| Return Value | N bytes | Command-specific response data |

---

## Command Protocol

### Command Execution Flow

**⚠️ IMPORTANT**: All configuration commands must be preceded by the **Enable Configuration Command** and followed by the **End Configuration Command**.

```
1. Send Enable Configuration Command (0x00FF)
2. Wait for ACK
3. Send desired configuration command(s)
4. Wait for ACK after each command
5. Send End Configuration Command (0x00FE)
6. Wait for ACK
```

### Command Categories

1. **Configuration Management**: Enable, End, Read Parameters
2. **Detection Parameters**: Distance gates, sensitivity, resolution
3. **System Commands**: Firmware version, baud rate, factory reset, restart
4. **Mode Commands**: Engineering mode enable/disable
5. **Bluetooth Commands**: MAC address, permissions, password

---

## Configuration Commands

### 1. Enable Configuration Commands (0x00FF)

**Required before all other commands**

**Command Word**: `0x00FF`  
**Command Value**: `0x0001`

**Send Data**:
```
FD FC FB FA 04 00 FF 00 01 00 04 03 02 01
```

**ACK Response (Success)**:
```
FD FC FB FA 08 00 FF 01 00 00 01 00 40 00 04 03 02 01
```

**Return Values**:
- ACK Status: 2 bytes (0x0000 = success, 0x0001 = failure)
- Protocol Version: 2 bytes (0x0001)
- Buffer Size: 2 bytes (0x0040)

---

### 2. End Configuration Command (0x00FE)

**Required after all configuration commands**

**Command Word**: `0x00FE`  
**Command Value**: None

**Send Data**:
```
FD FC FB FA 02 00 FE 00 04 03 02 01
```

**ACK Response (Success)**:
```
FD FC FB FA 04 00 FE 01 00 00 04 03 02 01
```

---

### 3. Read Parameter Command (0x0061)

**Reads current radar configuration**

**Command Word**: `0x0061`  
**Command Value**: None

**Send Data**:
```
FD FC FB FA 02 00 61 00 04 03 02 01
```

**ACK Response Format**:
```
FD FC FB FA [LENGTH] 00 61 01 00 00 AA [MAX_GATE] [CONFIG_DATA]... 04 03 02 01
```

**Response Data Structure**:
- Header: `0xAA`
- Max Distance Gate: 1 byte (0-8)
- Configured Max Motion Distance Gate: 1 byte
- Configured Max Rest Distance Gate: 1 byte
- Distance Gate 0-N Motion Sensitivity: 1 byte each
- Distance Gate 0-N Rest Sensitivity: 1 byte each
- Unoccupied Duration: 2 bytes (seconds)

**Example Response** (Max gate 8, motion sensitivity 20, rest sensitivity 25, duration 5s):
```
FD FC FB FA 1C 00 61 01 00 00 AA 08 08 08 
14 14 14 14 14 14 14 14 14  // Motion sensitivities
19 19 19 19 19 19 19 19 19  // Rest sensitivities
05 00                        // Duration (5 seconds)
04 03 02 01
```

---

### 4. Maximum Distance Gate Configuration (0x0060)

**Sets detection range and unoccupied duration**

**Command Word**: `0x0060`

**Parameter Words**:
- Maximum Movement Distance Gate: `0x0000`
- Maximum Resting Distance Gate: `0x0001`
- No One Duration: `0x0002`

**Command Value Structure**:
- Maximum motion distance gate word: 2 bytes (0x0000)
- Maximum motion distance gate parameter: 4 bytes (2-8)
- Maximum standstill distance gate word: 2 bytes (0x0001)
- Maximum standstill distance gate parameter: 4 bytes (2-8)
- Unoccupied duration word: 2 bytes (0x0002)
- Unoccupied duration parameter: 4 bytes (0-65535 seconds)

**Example** (Motion gate 8, rest gate 8, duration 5 seconds):
```
FD FC FB FA 14 00 60 00 
00 00 08 00 00 00    // Motion gate word + value (8)
01 00 08 00 00 00    // Rest gate word + value (8)
02 00 05 00 00 00    // Duration word + value (5)
04 03 02 01
```

**ACK Response (Success)**:
```
FD FC FB FA 04 00 60 01 00 00 04 03 02 01
```

**Configuration Persistence**: ✅ Saved on power loss

**Distance Gate Explanation**:
- Each distance gate = 0.75m (default) or 0.2m (configurable)
- Gate 1 = 0-0.75m, Gate 2 = 0.75-1.5m, Gate 3 = 1.5-2.25m, etc.
- Setting gate 8 = detection up to 6m (8 × 0.75m)

---

### 5. Distance Gate Sensitivity Configuration (0x0064)

**Sets motion and rest sensitivity for specific or all gates**

**Command Word**: `0x0064`

**Parameter Words**:
- Distance Gate: `0x0000`
- Movement Sensitivity: `0x0001`
- Static Sensitivity: `0x0002`

**Command Value Structure**:
- Distance gate word: 2 bytes (0x0000)
- Distance gate value: 4 bytes (0-8, or 0xFFFF for all gates)
- Motion sensitivity word: 2 bytes (0x0001)
- Motion sensitivity value: 4 bytes (0-100)
- Standstill sensitivity word: 2 bytes (0x0002)
- Standstill sensitivity value: 4 bytes (0-100)

**Example 1** (Configure gate 3: motion 40, rest 40):
```
FD FC FB FA 14 00 64 00 
00 00 03 00 00 00    // Gate word + value (3)
01 00 28 00 00 00    // Motion sensitivity word + value (40)
02 00 28 00 00 00    // Rest sensitivity word + value (40)
04 03 02 01
```

**Example 2** (Configure all gates: motion 40, rest 40):
```
FD FC FB FA 14 00 64 00 
00 00 FF FF 00 00    // Gate word + value (0xFFFF = all gates)
01 00 28 00 00 00    // Motion sensitivity word + value (40)
02 00 28 00 00 00    // Rest sensitivity word + value (40)
04 03 02 01
```

**Configuration Persistence**: ✅ Saved on power loss

**Sensitivity Range**: 0-100
- Higher values = more sensitive (detects smaller movements/presence)
- Lower values = less sensitive (requires larger movements/presence)
- Setting to 100 = gate effectively disabled (won't trigger)

---

### 6. Enable Engineering Mode (0x0062)

**Enables detailed energy value reporting**

**Command Word**: `0x0062`  
**Command Value**: None

**Send Data**:
```
FD FC FB FA 02 00 62 00 04 03 02 01
```

**ACK Response (Success)**:
```
FD FC FB FA 04 00 62 01 00 00 04 03 02 01
```

**Configuration Persistence**: ❌ Lost on power cycle (default OFF)

**Effect**: Adds per-gate energy values to data reports

---

### 7. Disable Engineering Mode (0x0063)

**Disables detailed energy value reporting**

**Command Word**: `0x0063`  
**Command Value**: None

**Send Data**:
```
FD FC FB FA 02 00 63 00 04 03 02 01
```

**ACK Response (Success)**:
```
FD FC FB FA 04 00 63 01 00 00 04 03 02 01
```

---

### 8. Read Firmware Version (0x00A0)

**Retrieves firmware version information**

**Command Word**: `0x00A0`  
**Command Value**: None

**Send Data**:
```
FD FC FB FA 02 00 A0 00 04 03 02 01
```

**ACK Response Format**:
```
FD FC FB FA 0C 00 00 00 00 [TYPE] [MAJOR] [MINOR]... 04 03 02 01
```

**Return Values**:
- ACK Status: 2 bytes
- Firmware Type: 2 bytes (0x0001)
- Major Version: 2 bytes
- Minor Version: 4 bytes

**Example Response** (Version V1.07.22091615):
```
FD FC FB FA 0C 00 00 00 00 01 07 01 16 15 09 22 04 03 02 01
```

---

### 9. Set Serial Port Baud Rate (0x00A1)

**Changes UART baud rate**

**Command Word**: `0x00A1`  
**Command Value**: 2-byte baud rate index (see table above)

**Example** (Set to 256000 baud):
```
FD FC FB FA 04 00 A1 00 07 00 04 03 02 01
```

**ACK Response (Success)**:
```
FD FC FB FA 04 00 A1 01 00 00 04 03 02 01
```

**Configuration Persistence**: ✅ Saved on power loss  
**Effective**: After module restart

---

### 10. Restore Factory Settings (0x00A2)

**Resets all configuration to factory defaults**

**Command Word**: `0x00A2`  
**Command Value**: None

**Send Data**:
```
FD FC FB FA 02 00 A2 00 04 03 02 01
```

**ACK Response (Success)**:
```
FD FC FB FA 04 00 A2 01 00 00 04 03 02 01
```

**Effective**: After module restart

**Factory Defaults**:
- Maximum movement distance gate: 8
- Maximum resting distance gate: 8
- Unoccupied duration: 5 seconds
- Serial baud rate: 256000
- Motion sensitivity (gates 0-8): 50, 50, 40, 30, 20, 15, 15, 15, 15
- Rest sensitivity (gates 2-8): 40, 40, 30, 30, 20, 20, 20
- Distance resolution: 0.75m

---

### 11. Restart Module (0x00A3)

**Performs software reset**

**Command Word**: `0x00A3`  
**Command Value**: None

**Send Data**:
```
FD FC FB FA 02 00 A3 00 04 03 02 01
```

**ACK Response (Success)**:
```
FD FC FB FA 04 00 A3 01 00 00 04 03 02 01
```

**Note**: Module automatically restarts after sending ACK

---

### 12. Bluetooth Control (0x00A4)

**Enable/disable Bluetooth functionality**

**Command Word**: `0x00A4`  
**Command Value**: 
- `0x0100` = Enable Bluetooth
- `0x0000` = Disable Bluetooth

**Example** (Enable Bluetooth):
```
FD FC FB FA 04 00 A4 00 01 00 04 03 02 01
```

**ACK Response (Success)**:
```
FD FC FB FA 04 00 A4 01 00 00 04 03 02 01
```

**Configuration Persistence**: ✅ Saved on power loss  
**Effective**: After module restart  
**Default**: Bluetooth ON

---

### 13. Get MAC Address (0x00A5)

**Retrieves Bluetooth MAC address**

**Command Word**: `0x00A5`  
**Command Value**: `0x0001`

**Send Data**:
```
FD FC FB FA 04 00 A5 00 01 00 04 03 02 01
```

**ACK Response Format**:
```
FD FC FB FA 0A 00 A5 01 00 00 [TYPE] [MAC_ADDR] 04 03 02 01
```

**Return Values**:
- ACK Status: 2 bytes
- Fixed Type: 1 byte (0x00)
- MAC Address: 6 bytes (big-endian order)

**Example Response** (MAC: 8F:27:2E:B8:0F:65):
```
FD FC FB FA 0A 00 A5 01 00 00 8F 27 2E B8 0F 65 04 03 02 01
```

---

### 14. Obtain Bluetooth Permissions (0x00A8)

**Authenticates for Bluetooth configuration access**

**Command Word**: `0x00A8`  
**Command Value**: 6 bytes password (little-endian pairs)

**Default Password**: "HiLink"
- 'H' = 0x48, 'i' = 0x69 → 0x4869
- 'L' = 0x4C, 'i' = 0x69 → 0x4C69  
- 'n' = 0x6E, 'k' = 0x6B → 0x6E6B

**Send Data**:
```
FD FC FB FA 08 00 A8 00 48 69 4C 69 6E 6B 04 03 02 01
```

**ACK Response (Success)**:
```
FD FC FB FA 04 00 A8 01 00 00 04 03 02 01
```

**⚠️ Note**: Response only sent via Bluetooth, not UART

---

### 15. Set Bluetooth Password (0x00A9)

**Changes Bluetooth authentication password**

**Command Word**: `0x00A9`  
**Command Value**: 6 bytes password (little-endian pairs)

**Send Data** (same format as Get Permissions):
```
FD FC FB FA 08 00 A9 00 48 69 4C 69 6E 6B 04 03 02 01
```

**ACK Response (Success)**:
```
FD FC FB FA 04 00 A9 01 00 00 04 03 02 01
```

---

### 16. Set Distance Resolution (0x00AA)

**Configures distance gate resolution**

**Command Word**: `0x00AA`  
**Command Value**: 2-byte resolution index

**Resolution Options**:
- `0x0000` = 0.75m per gate (default)
- `0x0001` = 0.2m per gate

**Example** (Set to 0.75m):
```
FD FC FB FA 04 00 AA 00 01 00 04 03 02 01
```

**ACK Response (Success)**:
```
FD FC FB FA 04 00 AA 01 00 00 04 03 02 01
```

**Configuration Persistence**: ✅ Saved on power loss  
**Effective**: After module restart

**Impact**:
- 0.75m mode: 8 gates = 6m max range
- 0.2m mode: 8 gates = 1.6m max range (higher precision)

---

### 17. Query Distance Resolution (0x00AB)

**Reads current distance resolution setting**

**Command Word**: `0x00AB`  
**Command Value**: None

**Send Data**:
```
FD FC FB FA 02 00 AB 00 04 03 02 01
```

**ACK Response Format**:
```
FD FC FB FA 06 00 AB 01 00 00 [RESOLUTION] 04 03 02 01
```

**Example Response** (0.75m resolution):
```
FD FC FB FA 06 00 AB 01 00 00 01 00 04 03 02 01
```

---

## Data Output Protocol

### Continuous Data Reporting

The sensor continuously outputs detection data through UART at the configured baud rate. Data is sent automatically without polling required.

### Report Data Frame Format

| Field | Size | Value | Description |
|-------|------|-------|-------------|
| Frame Header | 4 bytes | `F4 F3 F2 F1` | Fixed start marker |
| Data Length | 2 bytes | Variable | Length of intra-frame data |
| Intra-frame Data | N bytes | See below | Detection results |
| Frame End | 4 bytes | `F8 F7 F6 F5` | Fixed end marker |

### Intra-frame Data Structure

| Field | Size | Value | Description |
|-------|------|-------|-------------|
| Data Type | 1 byte | 0x01 or 0x02 | Mode indicator |
| Head | 1 byte | `0xAA` | Data start marker |
| Target Data | N bytes | Variable | Detection data |
| Tail | 1 byte | `0x55` | Data end marker |
| Calibration | 1 byte | `0x00` | Checksum placeholder |

### Data Type Values

| Value | Mode | Description |
|-------|------|-------------|
| 0x01 | Engineering Mode | Includes energy values per gate |
| 0x02 | Basic Mode | Target information only |

---

### Target Basic Information Data (Always Present)

**Order of fields in target data**:

| Field | Size | Description | Values |
|-------|------|-------------|--------|
| Target Status | 1 byte | Detection state | See table below |
| Movement Target Distance | 2 bytes | Distance to moving target (cm) | 0-65535 |
| Movement Target Energy | 1 byte | Motion detection strength | 0-255 |
| Stationary Target Distance | 2 bytes | Distance to static target (cm) | 0-65535 |
| Stationary Target Energy | 1 byte | Presence detection strength | 0-255 |
| Detection Distance | 2 bytes | Overall detection distance (cm) | 0-65535 |

**Target Status Values**:

| Value | Status | Description |
|-------|--------|-------------|
| 0x00 | No target | No presence detected |
| 0x01 | Moving target | Motion detected |
| 0x02 | Stationary target | Static presence detected |
| 0x03 | Moving + Stationary | Both motion and presence |

---

### Engineering Mode Additional Data

When engineering mode is enabled (command 0x0062), the following data is appended after basic target information:

| Field | Size | Description |
|-------|------|-------------|
| Maximum Movement Distance Gate | 1 byte | Configured max motion gate (N) |
| Maximum Resting Distance Gate | 1 byte | Configured max rest gate (N) |
| Movement Gate 0 Energy | 1 byte | Energy value for gate 0 |
| ... | 1 byte each | Energy values for gates 1 to N |
| Stationary Gate 0 Energy | 1 byte | Energy value for gate 0 |
| ... | 1 byte each | Energy values for gates 1 to N |
| Reserved Data | M bytes | Additional module information |

---

### Data Frame Examples

#### Example 1: Basic Mode Data (No Target)

**Frame**:
```
F4 F3 F2 F1 0D 00 02 AA 02 51 00 00 00 00 3B 00 00 55 00 F8 F7 F6 F5
```

**Breakdown**:
- Header: `F4 F3 F2 F1`
- Length: `0D 00` (13 bytes)
- Data Type: `02` (Basic mode)
- Head: `AA`
- Target Status: `02` (Stationary target)
- Motion Distance: `51 00` (81 cm)
- Motion Energy: `00` (0)
- Static Distance: `00 00` (0 cm)
- Static Energy: `00` (0)
- Detection Distance: `3B 00` (59 cm)
- Tail: `55`
- Checksum: `00`
- End: `F8 F7 F6 F5`

#### Example 2: Engineering Mode Data

**Frame**:
```
F4 F3 F2 F1 23 00 01 AA 03 1E 00 3C 00 00 39 00 00 08 08 
3C 22 05 03 03 04 03 06 05 00 00 
39 10 13 06 06 08 04 03 05 
55 00 F8 F7 F6 F5
```

**Breakdown**:
- Header: `F4 F3 F2 F1`
- Length: `23 00` (35 bytes)
- Data Type: `01` (Engineering mode)
- Head: `AA`
- Target Status: `03` (Moving + Stationary)
- Motion Distance: `1E 00` (30 cm)
- Motion Energy: `3C` (60)
- Static Distance: `00 00` (0 cm)
- Static Energy: `00` (0)
- Detection Distance: `39 00` (57 cm)
- Max Motion Gate: `08` (8)
- Max Rest Gate: `08` (8)
- Motion Energy Gates 0-8: `3C 22 05 03 03 04 03 06 05 00 00`
- Static Energy Gates 0-8: `39 10 13 06 06 08 04 03 05`
- Tail: `55`
- Checksum: `00`
- End: `F8 F7 F6 F5`

---

## Command Configuration Flow

### Standard Configuration Sequence

```
┌──────────────────────────────────────────────────────┐
│  1. Send Enable Configuration (0x00FF)               │
│     FD FC FB FA 04 00 FF 00 01 00 04 03 02 01       │
└─────────────────┬────────────────────────────────────┘
                  │
                  ▼
┌──────────────────────────────────────────────────────┐
│  2. Wait for ACK                                     │
│     FD FC FB FA 08 00 FF 01 00 00 01 00 40 00...    │
│     Check ACK status (byte 10-11 should be 00 00)   │
└─────────────────┬────────────────────────────────────┘
                  │
                  ▼
┌──────────────────────────────────────────────────────┐
│  3. Send Configuration Command(s)                    │
│     (e.g., Read Parameters, Set Sensitivity, etc.)   │
└─────────────────┬────────────────────────────────────┘
                  │
                  ▼
┌──────────────────────────────────────────────────────┐
│  4. Wait for ACK after each command                  │
│     Verify ACK status for success/failure            │
└─────────────────┬────────────────────────────────────┘
                  │
                  ▼
┌──────────────────────────────────────────────────────┐
│  5. Send End Configuration (0x00FE)                  │
│     FD FC FB FA 02 00 FE 00 04 03 02 01             │
└─────────────────┬────────────────────────────────────┘
                  │
                  ▼
┌──────────────────────────────────────────────────────┐
│  6. Wait for ACK                                     │
│     FD FC FB FA 04 00 FE 01 00 00 04 03 02 01       │
└──────────────────────────────────────────────────────┘
```

### Configuration Flow Rules

1. **Enable Configuration MUST be sent first** - All other commands are ignored without it
2. **ACK verification is required** - Wait and check ACK status before proceeding
3. **Multiple commands allowed** - Can send several config commands between Enable/End
4. **End Configuration MUST be sent last** - Radar resumes normal operation after this
5. **Timeout handling** - If no ACK received, retry or abort sequence

### Example: Reading Parameters

```
Step 1: Enable Configuration
  Send: FD FC FB FA 04 00 FF 00 01 00 04 03 02 01
  Wait: ACK with status 00 00

Step 2: Read Parameters
  Send: FD FC FB FA 02 00 61 00 04 03 02 01
  Wait: ACK with configuration data

Step 3: End Configuration
  Send: FD FC FB FA 02 00 FE 00 04 03 02 01
  Wait: ACK with status 00 00
```

### Example: Changing Sensitivity

```
Step 1: Enable Configuration
  Send: FD FC FB FA 04 00 FF 00 01 00 04 03 02 01
  Wait: ACK

Step 2: Set Gate 3 Sensitivity (Motion: 40, Rest: 40)
  Send: FD FC FB FA 14 00 64 00 00 00 03 00 00 00 01 00 28 00 00 00 02 00 28 00 00 00 04 03 02 01
  Wait: ACK

Step 3: End Configuration
  Send: FD FC FB FA 02 00 FE 00 04 03 02 01
  Wait: ACK
```

---

## ESP32-C3 SuperMini Integration

### Hardware Connections

The ESP32-C3 SuperMini can interface with the 24GHz mmWave sensor using UART1.

**Pin Mapping**:

| mmWave Sensor | ESP32-C3 SuperMini | Function |
|---------------|-------------------|----------|
| 3.3V | 3.3V | Power Supply |
| GND | GND | Ground |
| TX | GPIO 6 (RX) | Sensor data output → ESP32 input |
| RX | GPIO 7 (TX) | ESP32 data output → Sensor input |

### UART Configuration for ESP32-C3

```cpp
// UART1 Configuration
#define UART_NUM UART_NUM_1
#define TXD_PIN (GPIO_NUM_7)
#define RXD_PIN (GPIO_NUM_6)
#define BAUD_RATE 256000

void setup() {
  // Configure UART
  const uart_config_t uart_config = {
    .baud_rate = BAUD_RATE,
    .data_bits = UART_DATA_8_BITS,
    .parity = UART_PARITY_DISABLE,
    .stop_bits = UART_STOP_BITS_1,
    .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
  };
  
  uart_param_config(UART_NUM, &uart_config);
  uart_set_pin(UART_NUM, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
  uart_driver_install(UART_NUM, 1024 * 2, 0, 0, NULL, 0);
}
```

### Implementation Considerations

1. **Custom UART Protocol**: Must implement protocol from scratch (no pre-built libraries for ESP32-C3)
2. **Frame Detection**: Implement header/footer detection for frame synchronization
3. **Endianness**: Handle little-endian byte order for multi-byte values
4. **ACK Handling**: Implement timeout and retry logic for command acknowledgments
5. **Buffer Management**: Allocate sufficient buffers for continuous data stream
6. **Checksum**: Currently 0x00, may need validation in future firmware

### Sample Functions Needed

```cpp
// Frame detection and parsing
bool detectFrame(uint8_t* buffer, size_t len);
bool parseCommandACK(uint8_t* frame, uint16_t* ackStatus);
bool parseDataFrame(uint8_t* frame, TargetData* data);

// Command sending
bool sendEnableConfig();
bool sendEndConfig();
bool sendReadParameters();
bool sendSetSensitivity(uint8_t gate, uint8_t motion, uint8_t rest);

// Data reception
void readContinuousData();
void processTargetData(TargetData* data);
```

### Power Considerations

- Sensor requires 5V supply
- ESP32-C3 SuperMini provides 5V output from USB or Vin
- Ensure adequate current supply (check sensor datasheet for current consumption)

---

## Troubleshooting

### Common Issues

**1. No ACK Response**
- Verify baud rate matches sensor configuration (default 256000)
- Check UART TX/RX pin connections (TX → RX, RX → TX)
- Ensure Enable Configuration command sent before other commands
- Check power supply stability (5V)

**2. Invalid Data Frames**
- Verify frame header (F4 F3 F2 F1) and footer (F8 F7 F6 F5)
- Check for buffer overflow or incomplete reads
- Implement proper frame synchronization logic
- Validate data length field matches actual payload

**3. Commands Not Taking Effect**
- Ensure End Configuration command sent after configuration commands
- For persistent settings, verify power cycle or restart command sent
- Check ACK status byte for command success/failure (00 = success, 01 = failure)

**4. Incorrect Readings**
- Calibrate sensitivity values for environment
- Adjust distance gate configuration for desired range
- Enable engineering mode to debug per-gate energy values
- Ensure proper sensor mounting and field of view

**5. Bluetooth Conflicts**
- Disable Bluetooth if not needed (reduces power and potential interference)
- Default password: "HiLink"
- Bluetooth responses not echoed to UART (for permission commands)

---

## Version History

| Version | Date | Changes |
|---------|------|---------|
| 1.00 | 2023-11-07 | Initial release |

---

## References

- **User Manual**: 24GHz mmWave for XIAO User Manual V1.00
- **Original Design**: Seeed Studio XIAO mmWave Sensor
- **Adaptation**: ESP32-C3 SuperMini (custom UART implementation)

---

## License & Disclaimer

This documentation is based on the official user manual for the 24GHz mmWave Sensor for XIAO. Implementation for ESP32-C3 SuperMini requires custom firmware development as original libraries are XIAO-specific.

**Important Notes**:
- Verify voltage compatibility before connecting
- Test commands individually before batch operations
- Implement proper error handling in production code
- Consult original datasheet for electrical specifications

---

## Appendix: Quick Reference Tables

### Command Summary

| Command | Code | Function | Persistent |
|---------|------|----------|------------|
| Enable Configuration | 0x00FF | Start config mode | N/A |
| End Configuration | 0x00FE | Exit config mode | N/A |
| Read Parameters | 0x0061 | Get current config | - |
| Max Distance Gate | 0x0060 | Set detection range | ✅ |
| Gate Sensitivity | 0x0064 | Set sensitivity | ✅ |
| Enable Engineering | 0x0062 | Detailed data mode | ❌ |
| Disable Engineering | 0x0063 | Basic data mode | - |
| Read Firmware | 0x00A0 | Get version | - |
| Set Baud Rate | 0x00A1 | Change UART speed | ✅ |
| Factory Reset | 0x00A2 | Restore defaults | ✅ |
| Restart Module | 0x00A3 | Software reset | - |
| Bluetooth Control | 0x00A4 | Enable/disable BT | ✅ |
| Get MAC Address | 0x00A5 | Read BT MAC | - |
| BT Permissions | 0x00A8 | Authenticate BT | - |
| Set BT Password | 0x00A9 | Change BT auth | ✅ |
| Set Resolution | 0x00AA | 0.75m or 0.2m | ✅ |
| Query Resolution | 0x00AB | Read resolution | - |

### Frame Headers & Footers

| Frame Type | Header | Footer |
|------------|--------|--------|
| Command/ACK | FD FC FB FA | 04 03 02 01 |
| Data Report | F4 F3 F2 F1 | F8 F7 F6 F5 |

### Target Status Codes

| Code | Status | Meaning |
|------|--------|---------|
| 0x00 | None | No detection |
| 0x01 | Moving | Motion only |
| 0x02 | Stationary | Presence only |
| 0x03 | Both | Motion + Presence |

---

**Document End**
