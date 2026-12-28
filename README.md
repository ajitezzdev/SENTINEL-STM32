# SENTINEL V1 🔐
### STM32-Based UART Electronic Access Control & Security Monitoring System

SENTINEL is an embedded access control and security monitoring prototype developed using **Embedded C, STM32 HAL, and an STM32C031C6 Nucleo board**.

The system uses UART communication as its command-line interface, allowing users and administrators to interact with the access control system through a serial terminal.

## 🚀 Features

- **UART Communication:** Serial command interface operating at 115200 baud.
- **Interrupt-Driven Reception:** UART input handled using STM32 HAL receive interrupts.
- **User Authentication:** Password-based access control.
- **Administrator Authentication:** Separate administrator credentials and privileged commands.
- **Alarm System:** Activates after repeated failed authentication attempts.
- **LED Indicators:** Visual indication of system status and access decisions.
- **Buzzer Alert:** Audible alarm indication.
- **Event Logging:** Circular buffer-based event logging with timestamps.
- **Credential Management:** Administrator commands for changing user passwords and admin keys.
- **Finite State Machine:** Structured control of system behaviour.

## 🛠️ Hardware & Software

| Component | Details |
|---|---|
| Microcontroller | STM32C031C6 Nucleo |
| Programming Language | Embedded C |
| Framework | STM32 HAL |
| Communication | UART (USART2) |
| Baud Rate | 115200 |
| Simulation | Wokwi |
| Development Environment | PlatformIO / VS Code |

### GPIO Configuration

| Pin | Function |
|---|---|
| PA2 | USART2 TX |
| PA3 | USART2 RX |
| PB3 | Green LED: Access Granted |
| PB4 | Red LED: Access Denied / Alarm |
| PB5 | Yellow LED: Armed / Locked |
| PB6 | Buzzer |

## ⚙️ System Operation

SENTINEL operates through a command-driven interface over UART.

The system has four primary states:

- **LOCKED:** Default armed state, awaiting commands and authentication.
- **GRANTED:** Access has been granted temporarily. The system automatically relocks after 10 seconds.
- **ADMIN:** Provides access to privileged system management commands.
- **ALARM:** Triggered after repeated failed authentication attempts.

The system uses a finite state machine to manage transitions between these states.

See [`fsm-diagram.png`](fsm-diagram.png) for the state transition diagram.

## 💻 Available Commands

| Command | Description |
|---|---|
| `HELP` | Displays available commands |
| `ACCESS` | Initiates user authentication |
| `ADMIN` | Initiates administrator authentication |
| `STATUS` | Displays system status (admin only) |
| `LOG` | Displays event history (admin only) |
| `CLEARLOG` | Clears the event log (admin only) |
| `CHANGEPASS` | Changes the user password (admin only) |
| `CHANGEKEY` | Changes the administrator key (admin only) |
| `RESET` | Resets the alarm (admin only) |
| `UPTIME` | Uptime command (implementation may vary by revision) |
| `EXIT` | Exits administrator mode |

## 📂 Repository Contents

```text
SENTINEL-STM32/
│
├── main.c
├── diagram.json
├── fsm-diagram.png
└── README.md
```

- `main.c` – Main embedded application source code.
- `diagram.json` – Wokwi simulation circuit configuration.
- `fsm-diagram.png` – System finite state machine diagram.
- `README.md` – Project documentation.

## 🧪 Simulation

The project was developed and tested using Wokwi simulation.

The access lock is represented through LED indicators rather than a physical electronic locking mechanism. UART communication is used for all user and administrator interactions.

## 📚 Learning Outcomes

Through this project, I gained practical experience with:

- Embedded C programming.
- STM32 HAL libraries.
- UART communication and interrupt handling.
- GPIO control.
- Finite State Machine design.
- Circular buffers and event logging.
- Time-based operations using the STM32 HAL tick.

## ⚠️ Limitations

SENTINEL V1 is an educational prototype, not a production-grade security system.

- Credentials are stored in RAM.
- Passwords are not cryptographically protected.
- The locking mechanism is simulated using LEDs.
- No physical door sensor or tamper detection is implemented.

## 👨‍💻 Author

**Ajitesh**

Electronics & Communication Engineering Student

Interested in Embedded Systems, Robotics, and Microcontroller-Based Development.

---

*Built as a hands-on exploration of embedded systems and STM32 development.*
