

\# Smart Room Environment \& Safety Monitor



!\[ESP32](https://img.shields.io/badge/ESP32-IoT-blue)

!\[Arduino](https://img.shields.io/badge/Arduino-C%2B%2B-00979D)

!\[WiFi](https://img.shields.io/badge/Connectivity-WiFi-green)

!\[License](https://img.shields.io/badge/License-MIT-yellow)



An ESP32-based IoT prototype designed to monitor indoor environmental conditions, detect motion, and provide a responsive web dashboard accessible from desktop and mobile devices.



\## Live Monitoring Dashboard



<p align="center">

&#x20; <img src="images/dashboard/dashboard-desktop.png" width="100%">

</p>



\## Mobile Experience



<p align="center">

&#x20; <img src="images/dashboard/dashboard-mobile.jpg" width="32%">

&#x20; <img src="images/dashboard/dashboard-mobile-charts.jpg" width="32%">

</p>



\## Environmental Analytics



<p align="center">

&#x20; <img src="images/dashboard/dashboard-analytics.png" width="100%">

</p>



\## Key Features



\- Real-time temperature and humidity monitoring.

\- MQ-135 analog gas sensor monitoring.

\- PIR-based motion detection.

\- LED-based environmental alerts.

\- ESP32-hosted web dashboard.

\- Responsive desktop and mobile interface.

\- Local Wi-Fi connectivity.

\- Environmental data visualization.

\- JSON-based status API.



\## Hardware Prototype



<p align="center">

&#x20; <img src="images/hardware/final-project.jpg" width="48%">

&#x20; <img src="images/hardware/hardware-overview.jpg" width="48%">

</p>



\## Hardware Components



| Component | Function |

|---|---|

| ESP32 DevKit V1 | Main microcontroller |

| DHT22 | Temperature and humidity |

| MQ-135 | Relative gas sensor readings |

| HC-SR501 | Motion detection |

| Green LED | Visual status indicator |

| 220Ω resistor | LED current limiting |

| 2 × 10kΩ resistors | Analog voltage divider |

| Breadboard | Circuit assembly |

| Jumper wires | Electrical connections |



\## GPIO Configuration



| Component | ESP32 Pin | Supply |

|---|---|---|

| DHT22 | GPIO 4 | 3.3V |

| MQ-135 AO | GPIO 34 | 5V |

| PIR OUT | GPIO 27 | 5V |

| LED | GPIO 25 | GPIO output |



All components share a common ground.



The MQ-135 analog output is connected through a voltage divider to protect the ESP32 ADC input.



\## Software Architecture



The ESP32 collects sensor readings, processes environmental conditions, and serves a local web dashboard through its integrated Wi-Fi interface.



The dashboard displays sensor readings and system status without requiring an external cloud service.



\## Getting Started



1\. Install Arduino IDE.

2\. Install the ESP32 board package.

3\. Install the required DHT sensor libraries.

4\. Open `Smart\_Room\_Monitor.ino`.

5\. Configure your local Wi-Fi credentials.

6\. Select your ESP32 board and COM port.

7\. Compile and upload the firmware.

8\. Open Serial Monitor at 115200 baud.

9\. Access the displayed IP address through your browser.



\## Demonstration Videos



| Demonstration | Video |

|---|---|

| Desktop Dashboard | \[Watch Video](demo/dashboard-desktop.mp4) |

| Mobile Dashboard | \[Watch Video](demo/dashboard-mobile.mp4) |

| Gas Sensor Testing | \[Watch Video](demo/gas-sensor-test.mp4) |



\## Project Documentation



\- \[Hardware Components](images/hardware/)

\- \[Assembly Process](images/assembly/)

\- \[Testing and Validation](images/testing/)

\- \[Dashboard Screenshots](images/dashboard/)

\- \[Demonstration Videos](demo/)



\## Testing and Validation



| Function | Status |

|---|---|

| ESP32 firmware upload | Verified |

| Wi-Fi connectivity | Verified |

| Temperature monitoring | Verified |

| Humidity monitoring | Verified |

| Motion detection | Verified |

| Desktop dashboard | Verified |

| Mobile dashboard | Verified |

| Gas sensor calibration | Further validation required |



\## Engineering Diagrams



Detailed circuit schematics, breadboard layouts, system architecture diagrams, and software flowcharts will be added in a future documentation update.



\## Future Improvements



\- Gas sensor calibration and validation.

\- Historical data storage.

\- Remote notifications.

\- Configurable alert thresholds.

\- Dedicated protective enclosure.



\## Disclaimer



This project is an educational IoT prototype and is not intended to replace certified gas detectors or professional safety equipment.



\## License



This project is licensed under the MIT License.



