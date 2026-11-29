# Smart Room Environment & Safety Monitor

![ESP32](https://img.shields.io/badge/ESP32-IoT-blue)
![Arduino](https://img.shields.io/badge/Arduino-C%2B%2B-00979D)
![WiFi](https://img.shields.io/badge/Connectivity-WiFi-green)
![Platform](https://img.shields.io/badge/Platform-Embedded%20Systems-purple)
![License](https://img.shields.io/badge/License-MIT-yellow)

An ESP32-based IoT system designed to monitor indoor environmental conditions, detect motion, provide automated safety alerts, and deliver real-time monitoring through a responsive web dashboard accessible from desktop and mobile devices.

**Designed & Developed by Mohamed Hassan**

---

## Live Monitoring Dashboard

<p align="center">
  <img src="images/dashboard/dashboard-desktop.png" width="100%">
</p>

> The displayed sensor readings were captured during real-world testing of the physical prototype inside my personal room.

## Mobile Experience

<table align="center">
  <tr>
    <td align="center" width="50%">
      <img src="images/dashboard/dashboard-mobile.jpg" width="280">
    </td>
    <td align="center" width="50%">
      <img src="images/dashboard/dashboard-mobile-charts.jpg" width="280">
    </td>
  </tr>
  <tr>
    <td align="center"><b>Live Monitoring</b></td>
    <td align="center"><b>Environmental Analytics</b></td>
  </tr>
</table>

## Environmental Analytics

<p align="center">
  <img src="images/dashboard/dashboard-analytics.png" width="100%">
</p>

---

## Project Overview

The Smart Room Environment & Safety Monitor combines embedded systems, environmental sensors, wireless communication, and web technologies into a single IoT prototype.

The system collects environmental readings, processes sensor data, detects motion, provides visual and audible alerts, and displays real-time information through an integrated web interface.

The project is designed for indoor environmental monitoring and safety awareness in residential rooms, offices, laboratories, and other indoor environments.

## Key Features

- Real-time temperature monitoring.
- Real-time humidity monitoring.
- Relative gas sensor readings.
- PIR motion detection.
- LED-based environmental alerts.
- Audible alarm system.
- Integrated ESP32 web server.
- Responsive desktop and mobile dashboard.
- Environmental data visualization.
- Local Wi-Fi connectivity.
- JSON-based status API.
- Standalone operation without external cloud services.

---

## Hardware Prototype

<table align="center">
  <tr>
    <td width="50%">
      <img src="images/hardware/final-project.jpg" width="100%">
    </td>
    <td width="50%">
      <img src="images/hardware/hardware-overview.jpg" width="100%">
    </td>
  </tr>
  <tr>
    <td align="center"><b>Final Prototype</b></td>
    <td align="center"><b>Hardware Overview</b></td>
  </tr>
</table>

## Hardware Components

| Component | Function |
|---|---|
| ESP32 DevKit V1 | Main microcontroller |
| DHT22 | Temperature and humidity monitoring |
| MQ-135 | Relative gas sensor readings |
| HC-SR501 | Motion detection |
| Green LED | Visual alert indicator |
| 12V Buzzer | Audible alert indicator |
| Transistor Driver Circuit | Buzzer switching |
| 220Ω Resistor | LED current limiting |
| 2 × 10kΩ Resistors | Analog voltage divider |
| 10kΩ Resistor | DHT22 data pull-up |
| Breadboard | Circuit assembly |
| Jumper Wires | Electrical connections |

## GPIO Configuration

| Component | ESP32 Pin | Power Supply |
|---|---|---|
| DHT22 Data | GPIO 4 | 3.3V |
| MQ-135 Analog Output | GPIO 34 | 5V |
| HC-SR501 Output | GPIO 27 | 5V |
| Green LED | GPIO 25 | GPIO Output |
| Buzzer Driver | GPIO 26 | External 12V |

All components share a common ground.

The MQ-135 analog output is connected through a voltage divider to protect the ESP32 ADC input.

The 12V buzzer is controlled through a transistor driver circuit rather than directly from the ESP32 GPIO pin.

---

## Engineering Design

### System Architecture

The system architecture illustrates the relationship between environmental sensors, ESP32 processing, automated alerts, wireless communication, and the responsive web dashboard.

<p align="center">
  <img src="diagrams/architecture/System_Architecture.svg" width="100%">
</p>

[View SVG](diagrams/architecture/System_Architecture.svg) | [Editable Draw.io Source](diagrams/architecture/System_Architecture.drawio)

### Breadboard Wiring Diagram

The breadboard simulation was developed using Wokwi to demonstrate sensor connections, GPIO configuration, and basic system behavior.

<p align="center">
  <img src="diagrams/wokwi/breadboard-wiring.png" width="100%">
</p>

**Simulation Resources**

- [Wokwi Project Link](diagrams/wokwi/wokwi-project.txt)
- [Wiring Configuration](diagrams/wokwi/diagram.json)
- [Simulation Source Code](diagrams/wokwi/sketch.ino)
- [Required Libraries](diagrams/wokwi/libraries.txt)
- [Simulation Demonstration Video](diagrams/wokwi/wokwi-simulation.mp4)

Note: The Wokwi simulation uses an MQ-2 sensor model as a substitute for the physical MQ-135 sensor. The simulated buzzer represents the audible alert functionality.

### Electrical Schematic

The electrical schematic was developed using KiCad to document the sensor interfaces, voltage divider, power connections, LED indicator, and buzzer driver circuit.

<p align="center">
  <img src="diagrams/schematic/Smart_Room_Schematic.svg" width="100%">
</p>

[View SVG](diagrams/schematic/Smart_Room_Schematic.svg) | [Download PDF](diagrams/schematic/Smart_Room_Schematic.pdf)

### Electrical Rules Check (ERC)

The schematic was checked using KiCad Electrical Rules Check.

![ERC Errors](https://img.shields.io/badge/ERC%20Errors-0-brightgreen)
![ERC Warnings](https://img.shields.io/badge/ERC%20Warnings-0-brightgreen)

<p align="center">
  <img src="diagrams/schematic/kicad-erc-validation.png" width="100%">
</p>

The ERC result documents the schematic validation under the configured electrical rules. It does not constitute hardware safety certification.

### Software Flowchart

The software flowchart illustrates the high-level firmware workflow, from system initialization and Wi-Fi connection to sensor acquisition, alarm decisions, dashboard updates, and continuous monitoring.

<p align="center">
  <img src="diagrams/flowchart/Software_Flowchart.svg" width="65%">
</p>

[View SVG](diagrams/flowchart/Software_Flowchart.svg) | [Editable Draw.io Source](diagrams/flowchart/Software_Flowchart.drawio)

---

## Software Architecture

The system consists of five main layers:

1. Environmental sensor data acquisition.
2. ESP32 data processing.
3. Environmental alert management.
4. Integrated HTTP web server.
5. Responsive web dashboard.

## Technologies Used

| Category | Technologies |
|---|---|
| Microcontroller | ESP32 |
| Firmware | Arduino Framework, C++ |
| Web Interface | HTML, CSS, JavaScript |
| Communication | HTTP, JSON, Wi-Fi |
| Circuit Simulation | Wokwi |
| Electrical Design | KiCad |
| Engineering Diagrams | Draw.io |
| Version Control | Git, GitHub |

## Getting Started

1. Install Arduino IDE.
2. Install the ESP32 board package.
3. Install the required DHT sensor libraries.
4. Open `Smart_Room_Monitor.ino`.
5. Configure your local Wi-Fi credentials.
6. Select the ESP32 board and COM port.
7. Compile and upload the firmware.
8. Open Serial Monitor at 115200 baud.
9. Open the displayed IP address in your web browser.

---

## Demonstration Videos

| Demonstration | Video |
|---|---|
| Desktop Dashboard | [Watch Demo](demo/dashboard-desktop.mp4) |
| Mobile Dashboard | [Watch Demo](demo/dashboard-mobile.mp4) |
| Gas Sensor Testing | [Watch Demo](demo/gas-sensor-test.mp4) |
| Motion Detection | [Watch Demo](demo/motion-detection.mp4) |
| Environmental Alarm | [Watch Demo](demo/alarm-test.mp4) |
| Wokwi Simulation | [Watch Demo](diagrams/wokwi/wokwi-simulation.mp4) |

---

## Real-World Testing Environment

The system was physically assembled, deployed, and tested inside my personal room to evaluate its functionality under real indoor environmental conditions.

The dashboard screenshots, environmental charts, and physical hardware demonstration videos presented in this repository were captured during practical testing of the actual ESP32-based prototype, rather than generated using simulated or artificial sensor data.

### Practical Testing Conditions

| Test | Testing Environment and Method |
|---|---|
| Temperature Monitoring | Actual ambient temperature measurements inside my room. |
| Humidity Monitoring | Actual indoor humidity measurements during system operation. |
| Gas Sensor Response | A nearby gas source was intentionally introduced during functional testing to observe changes in the sensor readings. |
| Motion Detection | Physical movement within the monitored room to verify PIR sensor responsiveness. |
| Visual and Audible Alerts | Observation of the system's response to sensor-triggered alarm conditions. |
| Desktop and Mobile Monitoring | Accessing the ESP32-hosted dashboard from desktop and mobile devices over the local Wi-Fi network. |

### Interpretation of Recorded Measurements

The environmental readings displayed throughout this repository reflect the actual conditions of my room at the time of testing.

Elevated gas sensor readings observed in the dashboard screenshots, environmental charts, or demonstration videos may correspond to intentional gas sensor response testing and should not be interpreted as evidence of an actual gas leak or hazardous indoor air conditions.

The MQ-135 sensor readings are relative and uncalibrated. They demonstrate sensor responsiveness and system functionality rather than precise gas concentrations, certified air quality measurements, or validated safety thresholds.

The physical prototype testing and Wokwi simulation are documented separately to distinguish real-world measurements from simulated system behavior.

## Testing & Validation

| Function | Status |
|---|---|
| Firmware Compilation | Verified |
| ESP32 Firmware Upload | Verified |
| Wi-Fi Connectivity | Verified |
| Temperature Monitoring | Verified |
| Humidity Monitoring | Verified |
| Motion Detection | Verified |
| LED Alert System | Verified |
| Audible Alert System | Verified |
| Desktop Dashboard | Verified |
| Mobile Dashboard | Verified |
| Physical Indoor Testing | Completed |
| Gas Sensor Response Testing | Functionally Verified |
| Wokwi Circuit Simulation | Verified |
| KiCad Electrical Rules Check | 0 Errors / 0 Warnings |
| Gas Sensor Calibration | Further validation required |

---

## Project Poster

The engineering project poster presents the complete system overview, hardware design, software workflow, dashboard interface, and project applications.

<p align="center">
  <img src="diagrams/poster/Smart_Room_Poster.png" width="100%">
</p>

<p align="center">
  <a href="diagrams/poster/Smart_Room_Poster.pdf"><b>Download Full Engineering Poster (PDF)</b></a>
</p>

---

## Project Documentation

- [Hardware Components](images/hardware/)
- [Assembly Process](images/assembly/)
- [Testing and Validation](images/testing/)
- [Dashboard Screenshots](images/dashboard/)
- [Demonstration Videos](demo/)
- [Wokwi Simulation](diagrams/wokwi/)
- [Electrical Schematic](diagrams/schematic/)
- [System Architecture](diagrams/architecture/)
- [Software Flowchart](diagrams/flowchart/)
- [Project Poster](diagrams/poster/)

## Repository Structure

```
Smart-Room-Environment-Monitor/
├── Smart_Room_Monitor.ino
├── README.md
├── LICENSE
├── images/
│   ├── hardware/
│   ├── assembly/
│   ├── testing/
│   └── dashboard/
├── demo/
│   ├── dashboard-desktop.mp4
│   ├── dashboard-mobile.mp4
│   ├── gas-sensor-test.mp4
│   ├── motion-detection.mp4
│   └── alarm-test.mp4
└── diagrams/
    ├── wokwi/
    │   ├── diagram.json
    │   ├── sketch.ino
    │   ├── libraries.txt
    │   ├── wokwi-project.txt
    │   ├── breadboard-wiring.png
    │   └── wokwi-simulation.mp4
    ├── schematic/
    │   ├── Smart_Room_Schematic.pdf
    │   ├── Smart_Room_Schematic.svg
    │   └── kicad-erc-validation.png
    ├── architecture/
    │   ├── System_Architecture.svg
    │   └── System_Architecture.drawio
    ├── flowchart/
    │   ├── Software_Flowchart.svg
    │   └── Software_Flowchart.drawio
    └── poster/
        ├── Smart_Room_Poster.pdf
        └── Smart_Room_Poster.png
```

## Future Improvements

- Gas sensor calibration and validation.
- Historical data storage.
- Remote notifications.
- Configurable alert thresholds.
- Cloud integration.
- Dedicated protective enclosure.

## Disclaimer

This project is an educational IoT prototype designed for indoor environmental monitoring and safety awareness.

The environmental measurements documented in this repository were collected under specific real-world testing conditions and should not be considered representative of all indoor environments.

The MQ-135 readings are not calibrated gas concentration measurements. The system is not intended to replace certified gas detectors, fire alarms, or professional safety equipment.

## Author

**Mohamed Hassan**

Designed, developed, assembled, and tested as an individual engineering project focused on embedded systems, IoT, environmental monitoring, and indoor safety awareness.

## License

This project is licensed under the MIT License.

See the [LICENSE](LICENSE) file for details.

---

<p align="center">
  <b>Smart Room Environment & Safety Monitor</b>
  <br>
  Designed & Developed by Mohamed Hassan
  <br>
  Embedded Systems | Internet of Things | Environmental Monitoring
</p>