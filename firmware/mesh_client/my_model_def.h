/***************************************************************************//**
 * @file my_model_def.h
 * @brief Vendor model definitions
 *******************************************************************************
 * # License
 * <b>Copyright 2022 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * SPDX-License-Identifier: Zlib
 *
 * The licensor of this software is Silicon Laboratories Inc.
 *
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 *
 ******************************************************************************
 * # Experimental Quality
 * This code has not been formally tested and is provided as-is. It is not
 * suitable for production environments. In addition, this code will not be
 * maintained and there may be no bug maintenance planned for these resources.
 * Silicon Labs may update projects from time to time.
 ******************************************************************************/

#ifndef MY_MODEL_DEF_H_
#define MY_MODEL_DEF_H_

#define PRIMARY_ELEMENT                 0
#define VENDOR_ID                       0x1221

#define MY_VENDOR_CLIENT_ID             0x2222

#define DATA_LENGTH                     8

#define NUMBER_OF_OPCODES               7

#define sensor_status                   0x1
#define student_id_status 0x2 //list of student IDs
#define uptime_status 0x3 //uptime in seconds (Button 0)
#define led_status  0x4 //2-bit LED state (Button 1)
#define secure_sensor_status 0x5 //Client -> Server: 6 byte so do nen + 2 byte thap bo dem sensor node
#define ping_request 0x6 //Server -> Client: 2 byte so thu tu, dung de do do tre mesh
#define ping_response 0x7 //Client -> Server: tra lai nguyen 2 byte so thu tu
#define SECURE_SENSOR_PAYLOAD_LENGTH 8 //8 byte vua 1 goi mesh khong phan doan (vendor opcode 3 byte)

typedef struct {
  uint16_t elem_index;
  uint16_t vendor_id;
  uint16_t model_id;
  uint8_t publish; // publish - 1, not - 0
  uint8_t opcodes_len;
  uint8_t opcodes_data[NUMBER_OF_OPCODES];
} my_model_t;

#endif /* MY_MODEL_DEF_H_ */
