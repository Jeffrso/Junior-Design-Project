# Project Overview

This repository contains the source code related to the autonomous robot designed for navigation and task completion related to Tufts University's EE31: Junior Design course taught by Professor Lydia Al-Zogbi.

A picture of the robot can be found below:

![Robot](assets/robot.png)

The robot is based on an ESP32-S3 devkit board and designed to navigate through a predefined environment, avoiding obstacles and completing specific tasks as part of the course requirements. The codebase includes modules for sensor (color and distance) integration and path planning with a focus on modularity and ease of use.

# Project Structure

## PlatformIO File Structure Overview
1. `src/` - Contains the main source code for the robot relied on for PlatformIO uploading.
3. `include/` - Contains header files for the robot's modules and classes.

## SRC File Structure Overview

For this project, the Arduino framework was relied on for simplicity and ease of use across the following files:
1. `main.cpp` - The entry point of the program, initializing the robot and starting the navigation loop.
2. `motor_driver.cpp` - Contains the implementation for controlling the robot's motors.
3. `color_sensor.cpp` - Contains the implementation for reading data from the color sensor.
4. `distance_sensor.cpp` - Contains the implementation for reading data from the distance sensor.
5. `solo_demo_sensor.cpp` - Contains the implementation for the course's required solo demo - testing and demonstration purposes.
5. `joint_demo_sensor.cpp` - Contains the implementation for the course's required join demo - testing and demonstration purposes.
6. `lane_follow.cpp` - Simple lane following following logic used to debug and test color sensor and motor driver modules.
7. `web.cpp` - Contains the implementation for web socket used in join demo to communicate with another team robot.
8. `battery.cpp` - Contains the implementation for battery monitoring related functionality.

## Main Modules
* Distance
    - Flashes IR LEDs and reads in voltage induced by IR light reflected back into the sensor. Voltage levels are used to calculate the distance from an obstacle
* Color
    - Flashes red, green, and blue light and reads in voltage levels processes it to determine the color being read
* Web
    - Sends and read web packets from the host server 

# How to Run
## Code Uploading
PlatformIO is used to manage the build and upload process for the ESP32-S3 board. To run the code, follow these steps:
1. Install PlatformIO IDE or use the PlatformIO extension in Visual Studio Code.
2. Connect the ESP32-S3 board to your computer via USB.
3. Open the project in PlatformIO and select the correct board configuration.
4. Click on the "Upload" button to compile and upload the code to the ESP32-S3 board.

## Robot Functionality and Usage
1. Plug one female to female wire into pin 46 (pin on top of M1_A on the pcb)
2. Run Bot 1 code by plugging in the other end of the wire into pin 47 (M1_A on the PCB) and for Bot 2 plug into pin 48 (M1_B on the PCB)
3. Upload either the solo or joint code to the robots (Note: Must reupload to switch between joint and solo code)

# Teammates
Jesse Flores, Katie Eagan, Dagbegnon Amouzou, and Emilio Aleman
