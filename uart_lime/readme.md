# 📡 Nordic BLE Scanning & Configuration System

<p align="center">
  <img src="https://github-profile-trophy.vercel.app/?username=pratham550&theme=tokyonight&column=7&no-bg=true" alt="trophy" />
</p>

<p align="center">
  <img src="https://img.shields.io/badge/SoC-nRF52832-blue?style=for-the-badge&logo=nordic-semiconductor" />
  <img src="https://img.shields.io/badge/RTOS-Bare--Metal-green?style=for-the-badge" />
  <img src="https://img.shields.io/badge/Stack-BLE_Stack_S132-orange?style=for-the-badge" />
  <img src="https://img.shields.io/badge/UI-SSD1305_OLED-lightgrey?style=for-the-badge" />
</p>

## 📖 Overview
An advanced nRF52-based firmware designed to scan for specific BLE devices, filter them by RSSI and data patterns, and cycle through **Scanning**, **Advertising**, and **Low-Power Sleep** modes. The system is fully configurable via UART using a custom state-machine-driven command interface.

---

## 🎮 System Workflow (FSM)
The firmware operates on a **Finite State Machine (FSM)**. Upon startup, it enters a configuration phase before beginning its operational loop:

### 1. Configuration Phase (UART)
The user is prompted to set the following parameters via terminal:
- **SCAN:** Max number of top devices to track.
- **SLEEP:** Duration of the low-power sleep period (ms).
- **ADV:** Duration of the advertising period (ms).
- **SCANTIME:** Active scanning window (ms).
- **RSSI:** Minimum signal strength threshold.

### 2. Operational Loop

1.  **Scanning Mode:** Filters for devices with manufacturer pattern `0x49 0x54`.
2.  **Processing:** Sorts discovered devices by RSSI (strongest first).
3.  **Advertising Mode:** Broadcasts a "Scanning" status beacon.
4.  **Sleep Mode:** Powers down the OLED and enters low-power state to conserve energy.

---

### 🛠️ Technical Ecosystem
<p align="left">
  <img src="https://skillicons.dev/icons?i=c,cpp,python,asm,visualstudio,vscode,git,github,linux,svg,docker,prow&theme=dark" />
</p>

---


---

## 🔁 Conceptual Project Workflow (FSM)
<p align="center">
  <img src="https://raw.githubusercontent.com/AnuragHazra/github-readme-stats/master/themes/tokyonight.png" width="0" />
  <svg width="100%" height="250px" viewBox="0 0 800 250" version="1.1" xmlns="http://www.w3.org/2000/svg">
    <style>
      .state { fill: #1a1b26; stroke: #c0caf5; stroke-width: 2px; }
      .text { fill: #c0caf5; font-family: 'Segoe UI', Roboto, sans-serif; font-size: 14px; font-weight: 600; text-anchor: middle; }
      .arrow { stroke: #c0caf5; stroke-width: 1.5px; fill: none; }
      .label { fill: #7982a9; font-family: 'Segoe UI', Roboto, sans-serif; font-size: 11px; text-anchor: middle; }
      .active { fill: #bb9af7; }
      
      /* Animation */
      @keyframes cycle {
        0%, 15% { opacity: 1; stroke: #bb9af7; }
        20%, 35% { opacity: 0; }
        40%, 100% { opacity: 0; }
      }
      .flow-path { stroke: #ff9e64; stroke-width: 3px; fill: none; stroke-dasharray: 200; stroke-dashoffset: 200; animation: trace 8s infinite linear; }
      @keyframes trace {
        0% { stroke-dashoffset: 200; }
        25% { stroke-dashoffset: 0; }
        100% { stroke-dashoffset: 0; opacity: 0; }
      }
    </style>
    
    <rect width="800" height="250" rx="8" fill="#1a1b26" stroke="#c0caf5" stroke-width="0.5"/>
    
    <rect x="50" y="75" width="130" height="60" rx="5" class="state" id="start-state"/>
    <text x="115" y="110" class="text">🔄 Configure</text>
    <text x="115" y="128" class="label">(UART Setup)</text>
    
    <circle cx="350" cy="105" r="45" class="state" />
    <text x="350" y="110" class="text">📡 Scanning</text>
    
    <rect x="580" y="75" width="130" height="60" rx="5" class="state" />
    <text x="645" y="110" class="text">😴 Sleep</text>
    <text x="645" y="128" class="label">(Low Power)</text>
    
    <rect x="300" y="180" width="100" height="50" rx="5" class="state" />
    <text x="350" y="205" class="text">📢 Adv.</text>
    <text x="350" y="218" class="label">(Beacon)</text>
    
    <path d="M 180 105 L 305 105" class="arrow" marker-end="url(#arrowhead)" />
    <path d="M 395 105 L 580 105" class="arrow" marker-end="url(#arrowhead)" />
    <path d="M 580 105 C 480 80, 480 15, 395 70" class="arrow" marker-end="url(#arrowhead)" />
    
    <path d="M 180 105 L 305 105" class="flow-path" style="animation-delay: 0s;"/>
    <path d="M 395 105 L 580 105" class="flow-path" style="animation-delay: 2s;"/>
    <path d="M 580 105 C 480 80, 480 15, 395 70" class="flow-path" style="animation-delay: 4s;"/>
    
    <defs>
      <marker id="arrowhead" markerWidth="10" markerHeight="7" refX="10" refY="3.5" orient="auto">
        <polygon points="0 0, 10 3.5, 0 7" fill="#c0caf5" />
      </marker>
    </defs>
  </svg>
</p>

---

## 🛠️ Key Technical Features
- **Pattern Matching:** Targeted scanning for specific data signatures in advertising reports.
- **RSSI Sorting:** Real-time Bubble Sort implementation for signal optimization.
- **Checksum Security:** XOR-based checksum verification for scanned data integrity.
- **Dynamic Power Management:** Integrated `nrf_pwr_mgmt` to minimize current draw.
- **Hardware Reset:** Physical button interrupt (GPIO 13) to reset the FSM and re-configure parameters.

---

## 📟 Hardware Setup
- **Development Kit:** nRF52832 (PCA10040)
- **Display:** SSD1305 OLED via TWI (I2C)
- **UART Pins:** - TX: `6` | RX: `8`
  - Baud: `115200` | Flow Control: `None`

---

## 🚀 How to use
1. **Flash:** Build and flash the project using IAR or SES.
2. **Connect:** Open a Serial Terminal (Putty/TeraTerm) at 115200 Baud.
3. **Configure:** Follow the prompts to enter your timings and thresholds.
4. **Monitor:** Watch the OLED and Terminal for real-time BLE discovery reports.

---

## 📫 Connect with me:
<p align="left">
<a href="https://www.linkedin.com/in/pratham-chudiwal-914478154/" target="blank"><img src="https://img.shields.io/badge/LinkedIn-0077B5?style=for-the-badge&logo=linkedin&logoColor=white" /></a>
<a href="mailto:prathamchudiwal123@gmail.com" target="blank"><img src="https://img.shields.io/badge/Email-D14836?style=for-the-badge&logo=gmail&logoColor=white" /></a>
</p>

---
<p align="center">
  <i>Developed with ❤️ for the Embedded Community</i>
</p>