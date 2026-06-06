#pragma once
#include <stdint.h>

// Indices into data_buf — order matches Input_Order in packet_structure.json.
// GPS fields (Timestamp, Latitude, Longitude, Altitude, Speed) are updated
// separately by the GPS parser in main.cpp.
enum Signal {
    // BMS temperatures (CAN 1537/1540/1543/1546/1549)
    IDX_CMU1_Temp = 0,
    IDX_Cell1_Temp,
    IDX_CMU2_Temp,
    IDX_Cell2_Temp,
    IDX_CMU3_Temp,
    IDX_Cell3_Temp,
    IDX_CMU4_Temp,
    IDX_Cell4_Temp,
    IDX_CMU5_Temp,
    IDX_Cell5_Temp,
    // BMS pack (CAN 1780/1783/1786/1789)
    IDX_SOC_Ah,
    IDX_Precharge_Contactor_Flags,
    IDX_Precharge_State_Flags,
    IDX_Pack_Voltage,
    IDX_Pack_Current,
    IDX_BMS_Flags,
    // Cell voltages (CAN 1538-1539, 1541-1542, 1544-1545, 1547-1548, 1550-1551)
    IDX_CMU1_Cell0_Voltage,
    IDX_CMU1_Cell1_Voltage,
    IDX_CMU1_Cell2_Voltage,
    IDX_CMU1_Cell3_Voltage,
    IDX_CMU1_Cell4_Voltage,
    IDX_CMU1_Cell5_Voltage,
    IDX_CMU1_Cell6_Voltage,
    IDX_CMU1_Cell7_Voltage,
    IDX_CMU2_Cell0_Voltage,
    IDX_CMU2_Cell1_Voltage,
    IDX_CMU2_Cell2_Voltage,
    IDX_CMU2_Cell3_Voltage,
    IDX_CMU2_Cell4_Voltage,
    IDX_CMU2_Cell5_Voltage,
    IDX_CMU2_Cell6_Voltage,
    IDX_CMU2_Cell7_Voltage,
    IDX_CMU3_Cell0_Voltage,
    IDX_CMU3_Cell1_Voltage,
    IDX_CMU3_Cell2_Voltage,
    IDX_CMU3_Cell3_Voltage,
    IDX_CMU3_Cell4_Voltage,
    IDX_CMU3_Cell5_Voltage,
    IDX_CMU3_Cell6_Voltage,
    IDX_CMU3_Cell7_Voltage,
    IDX_CMU4_Cell0_Voltage,
    IDX_CMU4_Cell1_Voltage,
    IDX_CMU4_Cell2_Voltage,
    IDX_CMU4_Cell3_Voltage,
    IDX_CMU4_Cell4_Voltage,
    IDX_CMU4_Cell5_Voltage,
    IDX_CMU4_Cell6_Voltage,
    IDX_CMU4_Cell7_Voltage,
    IDX_CMU5_Cell0_Voltage,
    IDX_CMU5_Cell1_Voltage,
    IDX_CMU5_Cell2_Voltage,
    IDX_CMU5_Cell3_Voltage,
    IDX_CMU5_Cell4_Voltage,
    IDX_CMU5_Cell5_Voltage,
    IDX_CMU5_Cell6_Voltage,
    IDX_CMU5_Cell7_Voltage,
    // Motor controller (CAN 1025-1036)
    IDX_MC_Limit_Flags,
    IDX_MC_Error_Flags,
    IDX_Bus_Voltage,
    IDX_Bus_Current,
    IDX_Motor_Velocity,
    IDX_Vehicle_Velocity,
    IDX_PhaseC_Current,
    IDX_PhaseB_Current,
    IDX_Motor_Temp,
    IDX_HeatSink_Temp,
    IDX_DSP_Board_Temp,
    // MPPT 1 (CAN 1696-1701)
    IDX_Input_Voltage_A,
    IDX_Input_Current_A,
    IDX_Output_Voltage_A,
    IDX_Output_Current_A,
    IDX_Mosfet_Temp_A,
    IDX_Controller_Temp_A,
    IDX_MPPT_A_Flags,
    // MPPT 2 (CAN 1712-1717)
    IDX_Input_Voltage_B,
    IDX_Input_Current_B,
    IDX_Output_Voltage_B,
    IDX_Output_Current_B,
    IDX_Mosfet_Temp_B,
    IDX_Controller_Temp_B,
    IDX_MPPT_B_Flags,
    // MPPT 3 (CAN 1728-1733)
    IDX_Input_Voltage_C,
    IDX_Input_Current_C,
    IDX_Output_Voltage_C,
    IDX_Output_Current_C,
    IDX_Mosfet_Temp_C,
    IDX_Controller_Temp_C,
    IDX_MPPT_C_Flags,
    // MPPT 4 (CAN 1744-1749)
    IDX_Input_Voltage_D,
    IDX_Input_Current_D,
    IDX_Output_Voltage_D,
    IDX_Output_Current_D,
    IDX_Mosfet_Temp_D,
    IDX_Controller_Temp_D,
    IDX_MPPT_D_Flags,
    // GPS (written by GPS parser in main.cpp, not from CAN)
    IDX_Timestamp,
    IDX_Latitude,
    IDX_Longitude,
    IDX_Altitude,
    IDX_Speed,
    // IMU (CAN 257)
    IDX_acc_X,
    IDX_acc_Y,
    IDX_acc_Z,
    // Cabin sensors (CAN 1298-1300)
    IDX_Cabin_CO_Content,
    IDX_Cabin_CH4_Content,
    IDX_Cabin_NH3_Content,
    IDX_Cabin_NO2_Content,
    IDX_Cabin_O2_Content,
    IDX_Cabin_Temperature,
    IDX_Cabin_Pressure,
    IDX_Cabin_CO2_Content,
    // Control (CAN 1281/1297)
    IDX_Throttle_Perc,
    IDX_Brake_Status,
    // Extra: decoded but not in packet_structure
    IDX_Vel_Setpoint,
    N_SIGNALS
};

// The live data dictionary. All CAN signals and GPS fields are stored here
// as float. Flag fields (Precharge_Contactor_Flags, BMS_Flags, etc.) hold
// the raw integer bitmask; individual bits are expanded during packet build.
extern float data_buf[N_SIGNALS];

// Decode one received CAN frame and update data_buf.
void decode_can_frame(uint32_t can_id, const uint8_t* data);

// Build a transmission packet into `out` (caller-allocated).
// Returns total packet length (header + payload).
// Packet format: DEADBEEF (4) | payload_len (2 LE) | CRC16 (2 LE) | type (1) | payload
//   Packet A  — high-rate fields + Flags (Output_Order_A)  — type = 'A'  ~157 bytes
//   Packet B  — temperatures + cell voltages (Output_Order_B) — type = 'B'  ~153 bytes
// CRC-16-CCITT (XModem) is computed over type byte + payload.
uint16_t build_packet_A(uint8_t* out);
uint16_t build_packet_B(uint8_t* out);
