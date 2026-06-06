#include <Arduino.h>
#include <string.h>
#include "codec.h"

#define OUT_SERIAL   Serial

// ---------------------------------------------------------------------------
// JSON streaming helpers (write directly to OUT_SERIAL — no large buffer)
// ---------------------------------------------------------------------------

static bool _first;
static void json_open()  { OUT_SERIAL.print("{"); _first = true; }
static void json_close() { OUT_SERIAL.println("}"); }
static void _sep() { if (!_first) OUT_SERIAL.print(","); _first = false; }

static void jf(const char* k, float v)   { _sep(); OUT_SERIAL.print("\""); OUT_SERIAL.print(k); OUT_SERIAL.print("\":"); OUT_SERIAL.print(v, 4); }
static void ji(const char* k, int32_t v) { _sep(); OUT_SERIAL.print("\""); OUT_SERIAL.print(k); OUT_SERIAL.print("\":"); OUT_SERIAL.print(v); }
static void jb(const char* k, bool v)    { _sep(); OUT_SERIAL.print("\""); OUT_SERIAL.print(k); OUT_SERIAL.print("\":"); OUT_SERIAL.print(v ? "true" : "false"); }

// ---------------------------------------------------------------------------
// Flag names — same order as "Flags" list in packet_structure.json
// 74 named flags packed into 80 bits (10 bytes); last 6 bits are padding.
// ---------------------------------------------------------------------------
static const char* FLAG_NAMES[74] = {
    "Precharge_Contactor_Flag1","Precharge_Contactor_Flag2","Precharge_Contactor_Flag3",
    "Precharge_Contactor_Flag4","Precharge_Contactor_Flag5","Precharge_Contactor_Flag6",
    "Precharge_Contactor_Flag7","Precharge_Contactor_Flag8",
    "Precharge_State_Flag1","Precharge_State_Flag2","Precharge_State_Flag3",
    "Precharge_State_Flag4","Precharge_State_Flag5",
    "BMS_Flag1","BMS_Flag2","BMS_Flag3","BMS_Flag4","BMS_Flag5","BMS_Flag6","BMS_Flag7",
    "BMS_Flag8","BMS_Flag9","BMS_Flag10","BMS_Flag11","BMS_Flag12","BMS_Flag13",
    "MC_Limit_Flag1","MC_Limit_Flag2","MC_Limit_Flag3","MC_Limit_Flag4",
    "MC_Limit_Flag5","MC_Limit_Flag6","MC_Limit_Flag7",
    "MC_Error_Flag1","MC_Error_Flag2","MC_Error_Flag3","MC_Error_Flag4",
    "MC_Error_Flag5","MC_Error_Flag6","MC_Error_Flag7","MC_Error_Flag8","MC_Error_Flag9",
    "MPPT_A_Flag1","MPPT_A_Flag2","MPPT_A_Flag3","MPPT_A_Flag4",
    "MPPT_A_Flag5","MPPT_A_Flag6","MPPT_A_Flag7","MPPT_A_Flag8",
    "MPPT_B_Flag1","MPPT_B_Flag2","MPPT_B_Flag3","MPPT_B_Flag4",
    "MPPT_B_Flag5","MPPT_B_Flag6","MPPT_B_Flag7","MPPT_B_Flag8",
    "MPPT_C_Flag1","MPPT_C_Flag2","MPPT_C_Flag3","MPPT_C_Flag4",
    "MPPT_C_Flag5","MPPT_C_Flag6","MPPT_C_Flag7","MPPT_C_Flag8",
    "MPPT_D_Flag1","MPPT_D_Flag2","MPPT_D_Flag3","MPPT_D_Flag4",
    "MPPT_D_Flag5","MPPT_D_Flag6","MPPT_D_Flag7","MPPT_D_Flag8",
};

static void unpack_flags(const uint8_t* flag_bytes) {
    int bit = 0;
    for (int byte = 0; byte < 10 && bit < 74; byte++)
        for (int b = 0; b < 8 && bit < 74; b++, bit++)
            jb(FLAG_NAMES[bit], (flag_bytes[byte] >> b) & 1);
}

// ---------------------------------------------------------------------------
// Typed field readers (advance pointer and emit JSON)
// ---------------------------------------------------------------------------
static void rf32(const uint8_t*& p, const char* k) { float    v; memcpy(&v, p, 4); p += 4; jf(k, v); }
static void rf16(const uint8_t*& p, const char* k) { uint16_t h; memcpy(&h, p, 2); p += 2; jf(k, f16_to_f32(h)); }
static void ri16(const uint8_t*& p, const char* k) { int16_t  v; memcpy(&v, p, 2); p += 2; ji(k, v); }
static void ri32(const uint8_t*& p, const char* k) { int32_t  v; memcpy(&v, p, 4); p += 4; ji(k, v); }

// ---------------------------------------------------------------------------
// Packet parsers — field order matches build_packet_A / build_packet_B
// ---------------------------------------------------------------------------

void parse_packet_A(const uint8_t* payload) {
    const uint8_t* p = payload;
    json_open();
    rf32(p,"Timestamp");
    rf32(p,"SOC_Ah");
    rf32(p,"Pack_Voltage");      rf32(p,"Pack_Current");
    rf32(p,"Bus_Voltage");       rf32(p,"Bus_Current");
    rf32(p,"Motor_Velocity");    rf32(p,"Vehicle_Velocity");
    rf32(p,"PhaseC_Current");    rf32(p,"PhaseB_Current");
    rf32(p,"Input_Voltage_A");   rf32(p,"Input_Current_A");
    rf32(p,"Output_Voltage_A");  rf32(p,"Output_Current_A");
    rf32(p,"Input_Voltage_B");   rf32(p,"Input_Current_B");
    rf32(p,"Output_Voltage_B");  rf32(p,"Output_Current_B");
    rf32(p,"Input_Voltage_C");   rf32(p,"Input_Current_C");
    rf32(p,"Output_Voltage_C");  rf32(p,"Output_Current_C");
    rf32(p,"Input_Voltage_D");   rf32(p,"Input_Current_D");
    rf32(p,"Output_Voltage_D");  rf32(p,"Output_Current_D");
    rf32(p,"Latitude");          rf32(p,"Longitude");
    rf32(p,"Altitude");          rf32(p,"Speed");
    rf32(p,"acc_X");             rf32(p,"acc_Y");   rf32(p,"acc_Z");
    rf32(p,"Throttle_Perc");
    ri16(p,"Brake_Status");
    unpack_flags(p); p += 10;
    json_close();
}

void parse_packet_B(const uint8_t* payload) {
    const uint8_t* p = payload;
    json_open();
    rf32(p,"Timestamp");
    rf16(p,"CMU1_Temp");          rf16(p,"Cell1_Temp");
    rf16(p,"CMU2_Temp");          rf16(p,"Cell2_Temp");
    rf16(p,"CMU3_Temp");          rf16(p,"Cell3_Temp");
    rf16(p,"CMU4_Temp");          rf16(p,"Cell4_Temp");
    rf16(p,"CMU5_Temp");          rf16(p,"Cell5_Temp");
    rf16(p,"Motor_Temp");         rf16(p,"HeatSink_Temp");
    rf16(p,"DSP_Board_Temp");
    rf16(p,"Mosfet_Temp_A");      rf16(p,"Controller_Temp_A");
    rf16(p,"Mosfet_Temp_B");      rf16(p,"Controller_Temp_B");
    rf16(p,"Mosfet_Temp_C");      rf16(p,"Controller_Temp_C");
    rf16(p,"Mosfet_Temp_D");      rf16(p,"Controller_Temp_D");
    rf16(p,"CMU1_Cell0_Voltage"); rf16(p,"CMU1_Cell1_Voltage");
    rf16(p,"CMU1_Cell2_Voltage"); rf16(p,"CMU1_Cell3_Voltage");
    rf16(p,"CMU1_Cell4_Voltage"); rf16(p,"CMU1_Cell5_Voltage");
    rf16(p,"CMU1_Cell6_Voltage"); rf16(p,"CMU1_Cell7_Voltage");
    rf16(p,"CMU2_Cell0_Voltage"); rf16(p,"CMU2_Cell1_Voltage");
    rf16(p,"CMU2_Cell2_Voltage"); rf16(p,"CMU2_Cell3_Voltage");
    rf16(p,"CMU2_Cell4_Voltage"); rf16(p,"CMU2_Cell5_Voltage");
    rf16(p,"CMU2_Cell6_Voltage"); rf16(p,"CMU2_Cell7_Voltage");
    rf16(p,"CMU3_Cell0_Voltage"); rf16(p,"CMU3_Cell1_Voltage");
    rf16(p,"CMU3_Cell2_Voltage"); rf16(p,"CMU3_Cell3_Voltage");
    rf16(p,"CMU3_Cell4_Voltage"); rf16(p,"CMU3_Cell5_Voltage");
    rf16(p,"CMU3_Cell6_Voltage"); rf16(p,"CMU3_Cell7_Voltage");
    rf16(p,"CMU4_Cell0_Voltage"); rf16(p,"CMU4_Cell1_Voltage");
    rf16(p,"CMU4_Cell2_Voltage"); rf16(p,"CMU4_Cell3_Voltage");
    rf16(p,"CMU4_Cell4_Voltage"); rf16(p,"CMU4_Cell5_Voltage");
    rf16(p,"CMU4_Cell6_Voltage"); rf16(p,"CMU4_Cell7_Voltage");
    rf16(p,"CMU5_Cell0_Voltage"); rf16(p,"CMU5_Cell1_Voltage");
    rf16(p,"CMU5_Cell2_Voltage"); rf16(p,"CMU5_Cell3_Voltage");
    rf16(p,"CMU5_Cell4_Voltage"); rf16(p,"CMU5_Cell5_Voltage");
    rf16(p,"CMU5_Cell6_Voltage"); rf16(p,"CMU5_Cell7_Voltage");
    ri16(p,"Cabin_CO_Content");   ri16(p,"Cabin_CH4_Content");
    ri16(p,"Cabin_NH3_Content");  ri16(p,"Cabin_NO2_Content");
    ri16(p,"Cabin_O2_Content");   ri16(p,"Cabin_Temperature");
    ri32(p,"Cabin_Pressure");
    ri16(p,"Cabin_CO2_Content");
    json_close();
}