# EFR32 Temperature and Humidity System

Course project 2026 - Computer Interfacing and Data Acquisition Practice
(Thuc hanh Giao tiep may tinh va thu nhan du lieu), FETEL, University of Science, VNU-HCM.

## Hardware
- BRD4180B Radio Board (EFR32xG21) + BRD4001A Wireless Starter Kit Mainboard
- I2C temperature and humidity sensor
- DHT22 temperature and humidity sensor (single-wire)

## Repository structure
- `firmware/sensor_node` - Exercise 1: read sensors, LCD, UART to PC, BLE advertising
- `firmware/mesh_*` - Exercise 3: BLE Mesh (provisioner, client, relay, server)
- `pc_application` - Win32 GUI written in C, SQLite database, sync to Supabase (online PostgreSQL)
- `documents` - report, images, videos

## Tools
- Simplicity Studio 5, Simplicity SDK Suite v2024.6.2
