#pragma once
#include <stdint.h>
#include "uplink.h"

// One entry = one CAN signal.
// To add a signal: add a row. To remove: delete the row.
// To change what slot it writes to: change the last column (Signal index).
// is_float == true  → raw 32 bits are IEEE 754 float (no scale/offset applied).
// is_float == false → physical = (raw * scale) + offset.
// start_bit is the LSB position, little-endian (Intel byte order).
struct CanSignal {
    uint32_t can_id;
    uint8_t  start_bit;
    uint8_t  length;
    float    scale;
    float    offset;
    bool     is_float;
    Signal   idx;
};

static const CanSignal CAN_SIGNALS[] = {

    // ---- BMS: CMU temperatures -----------------------------------------------
    {1537, 32, 16, 0.1f, 0.0f, false, IDX_CMU1_Temp},
    {1537, 48, 16, 0.1f, 0.0f, false, IDX_Cell1_Temp},
    {1540, 32, 16, 0.1f, 0.0f, false, IDX_CMU2_Temp},
    {1540, 48, 16, 0.1f, 0.0f, false, IDX_Cell2_Temp},
    {1543, 32, 16, 0.1f, 0.0f, false, IDX_CMU3_Temp},
    {1543, 48, 16, 0.1f, 0.0f, false, IDX_Cell3_Temp},
    {1546, 32, 16, 0.1f, 0.0f, false, IDX_CMU4_Temp},
    {1546, 48, 16, 0.1f, 0.0f, false, IDX_Cell4_Temp},
    {1549, 32, 16, 0.1f, 0.0f, false, IDX_CMU5_Temp},
    {1549, 48, 16, 0.1f, 0.0f, false, IDX_Cell5_Temp},

    // ---- BMS: Pack -----------------------------------------------------------
    {1780,  0, 32, 1.0f, 0.0f, true,  IDX_SOC_Ah},
    {1783,  0,  8, 1.0f, 0.0f, false, IDX_Precharge_Contactor_Flags},
    {1783,  8,  8, 1.0f, 0.0f, false, IDX_Precharge_State_Flags},
    {1786,  0, 32, 1.0f, 0.0f, false, IDX_Pack_Voltage},
    {1786, 32, 32, 1.0f, 0.0f, true,  IDX_Pack_Current},
    {1789,  0, 32, 1.0f, 0.0f, false, IDX_BMS_Flags},

    // ---- BMS: CMU 1 cell voltages --------------------------------------------
    {1538,  0, 16, 1.0f, 0.0f, false, IDX_CMU1_Cell0_Voltage},
    {1538, 16, 16, 1.0f, 0.0f, false, IDX_CMU1_Cell1_Voltage},
    {1538, 32, 16, 1.0f, 0.0f, false, IDX_CMU1_Cell2_Voltage},
    {1538, 48, 16, 1.0f, 0.0f, false, IDX_CMU1_Cell3_Voltage},
    {1539,  0, 16, 1.0f, 0.0f, false, IDX_CMU1_Cell4_Voltage},
    {1539, 16, 16, 1.0f, 0.0f, false, IDX_CMU1_Cell5_Voltage},
    {1539, 32, 16, 1.0f, 0.0f, false, IDX_CMU1_Cell6_Voltage},
    {1539, 48, 16, 1.0f, 0.0f, false, IDX_CMU1_Cell7_Voltage},

    // ---- BMS: CMU 2 cell voltages --------------------------------------------
    {1541,  0, 16, 1.0f, 0.0f, false, IDX_CMU2_Cell0_Voltage},
    {1541, 16, 16, 1.0f, 0.0f, false, IDX_CMU2_Cell1_Voltage},
    {1541, 32, 16, 1.0f, 0.0f, false, IDX_CMU2_Cell2_Voltage},
    {1541, 48, 16, 1.0f, 0.0f, false, IDX_CMU2_Cell3_Voltage},
    {1542,  0, 16, 1.0f, 0.0f, false, IDX_CMU2_Cell4_Voltage},
    {1542, 16, 16, 1.0f, 0.0f, false, IDX_CMU2_Cell5_Voltage},
    {1542, 32, 16, 1.0f, 0.0f, false, IDX_CMU2_Cell6_Voltage},
    {1542, 48, 16, 1.0f, 0.0f, false, IDX_CMU2_Cell7_Voltage},

    // ---- BMS: CMU 3 cell voltages --------------------------------------------
    {1544,  0, 16, 1.0f, 0.0f, false, IDX_CMU3_Cell0_Voltage},
    {1544, 16, 16, 1.0f, 0.0f, false, IDX_CMU3_Cell1_Voltage},
    {1544, 32, 16, 1.0f, 0.0f, false, IDX_CMU3_Cell2_Voltage},
    {1544, 48, 16, 1.0f, 0.0f, false, IDX_CMU3_Cell3_Voltage},
    {1545,  0, 16, 1.0f, 0.0f, false, IDX_CMU3_Cell4_Voltage},
    {1545, 16, 16, 1.0f, 0.0f, false, IDX_CMU3_Cell5_Voltage},
    {1545, 32, 16, 1.0f, 0.0f, false, IDX_CMU3_Cell6_Voltage},
    {1545, 48, 16, 1.0f, 0.0f, false, IDX_CMU3_Cell7_Voltage},

    // ---- BMS: CMU 4 cell voltages --------------------------------------------
    {1547,  0, 16, 1.0f, 0.0f, false, IDX_CMU4_Cell0_Voltage},
    {1547, 16, 16, 1.0f, 0.0f, false, IDX_CMU4_Cell1_Voltage},
    {1547, 32, 16, 1.0f, 0.0f, false, IDX_CMU4_Cell2_Voltage},
    {1547, 48, 16, 1.0f, 0.0f, false, IDX_CMU4_Cell3_Voltage},
    {1548,  0, 16, 1.0f, 0.0f, false, IDX_CMU4_Cell4_Voltage},
    {1548, 16, 16, 1.0f, 0.0f, false, IDX_CMU4_Cell5_Voltage},
    {1548, 32, 16, 1.0f, 0.0f, false, IDX_CMU4_Cell6_Voltage},
    {1548, 48, 16, 1.0f, 0.0f, false, IDX_CMU4_Cell7_Voltage},

    // ---- BMS: CMU 5 cell voltages --------------------------------------------
    {1550,  0, 16, 1.0f, 0.0f, false, IDX_CMU5_Cell0_Voltage},
    {1550, 16, 16, 1.0f, 0.0f, false, IDX_CMU5_Cell1_Voltage},
    {1550, 32, 16, 1.0f, 0.0f, false, IDX_CMU5_Cell2_Voltage},
    {1550, 48, 16, 1.0f, 0.0f, false, IDX_CMU5_Cell3_Voltage},
    {1551,  0, 16, 1.0f, 0.0f, false, IDX_CMU5_Cell4_Voltage},
    {1551, 16, 16, 1.0f, 0.0f, false, IDX_CMU5_Cell5_Voltage},
    {1551, 32, 16, 1.0f, 0.0f, false, IDX_CMU5_Cell6_Voltage},
    {1551, 48, 16, 1.0f, 0.0f, false, IDX_CMU5_Cell7_Voltage},

    // ---- Motor Controller ----------------------------------------------------
    {1025,  0,  6, 1.0f, 0.0f, false, IDX_MC_Limit_Flags},
    {1025, 16,  8, 1.0f, 0.0f, false, IDX_MC_Error_Flags},
    {1026,  0, 32, 1.0f, 0.0f, true,  IDX_Bus_Voltage},
    {1026, 32, 32, 1.0f, 0.0f, true,  IDX_Bus_Current},
    {1027,  0, 32, 1.0f, 0.0f, true,  IDX_Motor_Velocity},
    {1027, 32, 32, 1.0f, 0.0f, true,  IDX_Vehicle_Velocity},
    {1028,  0, 32, 1.0f, 0.0f, true,  IDX_PhaseB_Current},
    {1028, 32, 32, 1.0f, 0.0f, true,  IDX_PhaseC_Current},
    {1035,  0, 32, 1.0f, 0.0f, true,  IDX_Motor_Temp},
    {1035, 32, 32, 1.0f, 0.0f, true,  IDX_HeatSink_Temp},
    {1036,  0, 32, 1.0f, 0.0f, true,  IDX_DSP_Board_Temp},

    // ---- MPPT 1 --------------------------------------------------------------
    {1696,  0, 32, 1.0f, 0.0f, true,  IDX_Input_Voltage_A},
    {1696, 32, 32, 1.0f, 0.0f, true,  IDX_Input_Current_A},
    {1697,  0, 32, 1.0f, 0.0f, true,  IDX_Output_Voltage_A},
    {1697, 32, 32, 1.0f, 0.0f, true,  IDX_Output_Current_A},
    {1698,  0, 32, 1.0f, 0.0f, true,  IDX_Mosfet_Temp_A},
    {1698, 32, 32, 1.0f, 0.0f, true,  IDX_Controller_Temp_A},
    {1701, 24,  8, 1.0f, 0.0f, false, IDX_MPPT_A_Flags},

    // ---- MPPT 2 --------------------------------------------------------------
    {1712,  0, 32, 1.0f, 0.0f, true,  IDX_Input_Voltage_B},
    {1712, 32, 32, 1.0f, 0.0f, true,  IDX_Input_Current_B},
    {1713,  0, 32, 1.0f, 0.0f, true,  IDX_Output_Voltage_B},
    {1713, 32, 32, 1.0f, 0.0f, true,  IDX_Output_Current_B},
    {1714,  0, 32, 1.0f, 0.0f, true,  IDX_Mosfet_Temp_B},
    {1714, 32, 32, 1.0f, 0.0f, true,  IDX_Controller_Temp_B},
    {1717, 24,  8, 1.0f, 0.0f, false, IDX_MPPT_B_Flags},

    // ---- MPPT 3 --------------------------------------------------------------
    {1728,  0, 32, 1.0f, 0.0f, true,  IDX_Input_Voltage_C},
    {1728, 32, 32, 1.0f, 0.0f, true,  IDX_Input_Current_C},
    {1729,  0, 32, 1.0f, 0.0f, true,  IDX_Output_Voltage_C},
    {1729, 32, 32, 1.0f, 0.0f, true,  IDX_Output_Current_C},
    {1730,  0, 32, 1.0f, 0.0f, true,  IDX_Mosfet_Temp_C},
    {1730, 32, 32, 1.0f, 0.0f, true,  IDX_Controller_Temp_C},
    {1733, 24,  8, 1.0f, 0.0f, false, IDX_MPPT_C_Flags},

    // ---- MPPT 4 --------------------------------------------------------------
    {1744,  0, 32, 1.0f, 0.0f, true,  IDX_Input_Voltage_D},
    {1744, 32, 32, 1.0f, 0.0f, true,  IDX_Input_Current_D},
    {1745,  0, 32, 1.0f, 0.0f, true,  IDX_Output_Voltage_D},
    {1745, 32, 32, 1.0f, 0.0f, true,  IDX_Output_Current_D},
    {1746,  0, 32, 1.0f, 0.0f, true,  IDX_Mosfet_Temp_D},
    {1746, 32, 32, 1.0f, 0.0f, true,  IDX_Controller_Temp_D},
    {1749, 24,  8, 1.0f, 0.0f, false, IDX_MPPT_D_Flags},

    // ---- IMU -----------------------------------------------------------------
    { 257,  0, 16, 1.0f, 0.0f, false, IDX_acc_X},
    { 257, 16, 16, 1.0f, 0.0f, false, IDX_acc_Y},
    { 257, 32, 16, 1.0f, 0.0f, false, IDX_acc_Z},

    // ---- Cabin sensors -------------------------------------------------------
    {1298,  0, 16, 1.0f, 0.0f, false, IDX_Cabin_CO_Content},
    {1298, 16, 16, 1.0f, 0.0f, false, IDX_Cabin_CH4_Content},
    {1298, 32, 16, 1.0f, 0.0f, false, IDX_Cabin_NH3_Content},
    {1298, 48, 16, 1.0f, 0.0f, false, IDX_Cabin_NO2_Content},
    {1299,  0, 16, 1.0f, 0.0f, false, IDX_Cabin_Temperature},
    {1299, 16, 24, 1.0f, 0.0f, false, IDX_Cabin_Pressure},
    {1300,  0, 16, 1.0f, 0.0f, false, IDX_Cabin_O2_Content},
    {1300, 40, 16, 1.0f, 0.0f, false, IDX_Cabin_CO2_Content},

    // ---- Control -------------------------------------------------------------
    {1281,  0, 32, 1.0f, 0.0f, false, IDX_Vel_Setpoint},
    {1281, 32, 32, 1.0f, 0.0f, true,  IDX_Throttle_Perc},
    {1297,  0, 16, 1.0f, 0.0f, false, IDX_Brake_Status},
};

static const uint16_t N_CAN_SIGNALS = sizeof(CAN_SIGNALS) / sizeof(CAN_SIGNALS[0]);
