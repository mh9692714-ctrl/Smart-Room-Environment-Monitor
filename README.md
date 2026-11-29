
# Smart Room Environment & Safety Monitor

![ESP32](https://img.shields.io/badge/ESP32-IoT-blue)
![Arduino](https://img.shields.io/badge/Arduino-C%2B%2B-00979D)
![WiFi](https://img.shields.io/badge/Connectivity-WiFi-green)
![Platform](https://img.shields.io/badge/Platform-Embedded%20Systems-purple)
![License](https://img.shields.io/badge/License-MIT-yellow)

An ESP32-based IoT system designed to monitor indoor environmental conditions, detect motion, and provide real-time monitoring through a responsive web dashboard accessible from desktop and mobile devices.

---

## Live Monitoring Dashboard

<p align="center">
  <img src="images/dashboard/dashboard-desktop.png" width="100%">
</p>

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

The system collects environmental readings, processes sensor data, detects motion, and provides visual alerts through an integrated web interface.

## Key Features

- Real-time temperature monitoring.
- Real-time humidity monitoring.
- Relative gas sensor readings.
- PIR motion detection.
- LED-based environmental alerts.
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
| 220Ω Resistor | LED current limiting |
| 2 × 10kΩ Resistors | Analog voltage divider |
| Breadboard | Circuit assembly |
| Jumper Wires | Electrical connections |

## GPIO Configuration

| Component | ESP32 Pin | Power Supply |
|---|---|---|
| DHT22 Data | GPIO 4 | 3.3V |
| MQ-135 Analog Output | GPIO 34 | 5V |
| HC-SR501 Output | GPIO 27 | 5V |
| Green LED | GPIO 25 | GPIO Output |

All components share a common ground.

The MQ-135 analog output is connected through a voltage divider to protect the ESP32 ADC input.

---

## Software Architecture

The system consists of five main layers:

1. Environmental sensor data acquisition.
2. ESP32 data processing.
3. Environmental alert management.
4. Integrated HTTP web server.
5. Responsive web dashboard.

## Technologies Used

- ESP32
- Arduino Framework
- C++
- HTML
- CSS
- JavaScript
- HTTP
- JSON
- Wi-Fi Networking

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
| Desktop Dashboard | Verified |
| Mobile Dashboard | Verified |
| Gas Sensor Calibration | Further validation required |

---

## Project Documentation

- [Hardware Components](images/hardware/)
- [Assembly Process](images/assembly/)
- [Testing and Validation](images/testing/)
- [Dashboard Screenshots](images/dashboard/)
- [Demonstration Videos](demo/)

## Repository Structure

```text
Smart-Room-Environment-Monitor/
├── Smart_Room_Monitor.ino
├── README.md
├── LICENSE
├── images/
│   ├── hardware/
│   ├── assembly/
│   ├── testing/
│   └── dashboard/
└── demo/
    ├── dashboard-desktop.mp4
    ├── dashboard-mobile.mp4
    ├── gas-sensor-test.mp4
    ├── motion-detection.mp4
    └── alarm-test.mp4
```

## Engineering Diagrams

The following engineering documents are planned for the next documentation update:

- Electrical Schematic
- Breadboard Wiring Diagram
- System Architecture Diagram
- Software Flowchart
- Project Poster

## Future Improvements

- Gas sensor calibration and validation.
- Historical data storage.
- Remote notifications.
- Configurable alert thresholds.
- Cloud integration.
- Dedicated protective enclosure.

## Disclaimer

This project is an educational IoT prototype. The MQ-135 readings are not calibrated gas concentration measurements. The system is not intended to replace certified gas detectors or professional safety equipment.

## License

This project is licensed under the MIT License.

See the [LICENSE](LICENSE) file for details.

---

<p align="center">
  <b>Smart Room Environment & Safety Monitor</b>
  <br>
  Embedded Systems | Internet of Things | Environmental Monitoring
</p>
