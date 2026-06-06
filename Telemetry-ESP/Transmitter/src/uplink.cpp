#include "uplink.h"
#include "can_definitions.h"
#include "packet.h"
#include "codec.h"
#include <string.h>

float data_buf[N_SIGNALS] = {0.0f};

// ---------------------------------------------------------------------------
// Bit extraction
// ---------------------------------------------------------------------------

static inline float decode_signal(const uint8_t* d, uint8_t start, uint8_t len,
                                   float scale, float offset, bool is_float) {
    uint64_t raw64 = 0;
    memcpy(&raw64, d, 8);
    uint64_t mask = (len < 64) ? ((1ULL << len) - 1ULL) : ~0ULL;
    uint32_t raw  = (uint32_t)((raw64 >> start) & mask);
    if (is_float) {
        float f;
        memcpy(&f, &raw, 4);
        return f;
    }
    return (float)raw * scale + offset;
}

// ---------------------------------------------------------------------------
// CAN → data_buf
// ---------------------------------------------------------------------------

void decode_can_frame(uint32_t can_id, const uint8_t* d) {
    for (uint16_t i = 0; i < N_CAN_SIGNALS; i++) {
        if (CAN_SIGNALS[i].can_id == can_id) {
            const CanSignal& s = CAN_SIGNALS[i];
            data_buf[s.idx] = decode_signal(d, s.start_bit, s.length,
                                            s.scale, s.offset, s.is_float);
        }
    }
}

// ---------------------------------------------------------------------------
// Packet building helpers
// ---------------------------------------------------------------------------

static void pf32(uint8_t*& p, float v)    { v = safe_float(v); memcpy(p, &v, 4); p += 4; }
static void pf16(uint8_t*& p, float v)    { uint16_t h = to_f16(safe_float(v)); memcpy(p, &h, 2); p += 2; }
static void pi16(uint8_t*& p, float v)    { int16_t  i = (int16_t)safe_float(v); memcpy(p, &i, 2); p += 2; }
static void pi32(uint8_t*& p, float v)    { int32_t  i = (int32_t)safe_float(v); memcpy(p, &i, 4); p += 4; }

// Pack flag bits from each *_Flags field into 10 bytes (80 bits), LSB-first.
// Bit order matches the "Flags" list in packet_structure.json.
// Widths: Precharge_Contactor(8), Precharge_State(5), BMS(13),
//         MC_Limit(7), MC_Error(9), MPPT_A(8), MPPT_B(8), MPPT_C(8), MPPT_D(8) = 74 bits
// The remaining 6 bits are zero padding to reach 80 bits.
static void build_flags_bytes(uint8_t* out) {
    memset(out, 0, 10);
    int bit = 0;
    auto push = [&](uint32_t raw, int n) {
        for (int i = 0; i < n; i++, bit++)
            if ((raw >> i) & 1u)
                out[bit >> 3] |= (uint8_t)(1 << (bit & 7));
    };
    push((uint32_t)data_buf[IDX_Precharge_Contactor_Flags], 8);
    push((uint32_t)data_buf[IDX_Precharge_State_Flags],     5);
    push((uint32_t)data_buf[IDX_BMS_Flags],                13);
    push((uint32_t)data_buf[IDX_MC_Limit_Flags],            7);
    push((uint32_t)data_buf[IDX_MC_Error_Flags],            9);
    push((uint32_t)data_buf[IDX_MPPT_A_Flags],              8);
    push((uint32_t)data_buf[IDX_MPPT_B_Flags],              8);
    push((uint32_t)data_buf[IDX_MPPT_C_Flags],              8);
    push((uint32_t)data_buf[IDX_MPPT_D_Flags],              8);
}

// Write header into the reserved first 9 bytes and return total packet length.
static uint16_t finalize(uint8_t* buf, uint8_t type_char, uint16_t payload_len) {
    buf[0] = 0xDE; buf[1] = 0xAD; buf[2] = 0xBE; buf[3] = 0xEF;
    buf[4] = (uint8_t)(payload_len & 0xFF);
    buf[5] = (uint8_t)(payload_len >> 8);
    buf[8] = type_char;
    uint16_t crc = pkt_crc16(&buf[8], 1 + payload_len);
    buf[6] = (uint8_t)(crc & 0xFF);
    buf[7] = (uint8_t)(crc >> 8);
    return 9 + payload_len;
}

// ---------------------------------------------------------------------------
// Packet A — Output_Order_A (high-rate, ~148 byte payload)
// ---------------------------------------------------------------------------
uint16_t build_packet_A(uint8_t* out) {
    uint8_t* p = out + 9;   // leave 9 bytes for the header

    pf32(p, data_buf[IDX_Timestamp]);
    pf32(p, data_buf[IDX_SOC_Ah]);
    pf32(p, data_buf[IDX_Pack_Voltage]);
    pf32(p, data_buf[IDX_Pack_Current]);
    pf32(p, data_buf[IDX_Bus_Voltage]);
    pf32(p, data_buf[IDX_Bus_Current]);
    pf32(p, data_buf[IDX_Motor_Velocity]);
    pf32(p, data_buf[IDX_Vehicle_Velocity]);
    pf32(p, data_buf[IDX_PhaseC_Current]);
    pf32(p, data_buf[IDX_PhaseB_Current]);
    pf32(p, data_buf[IDX_Input_Voltage_A]);
    pf32(p, data_buf[IDX_Input_Current_A]);
    pf32(p, data_buf[IDX_Output_Voltage_A]);
    pf32(p, data_buf[IDX_Output_Current_A]);
    pf32(p, data_buf[IDX_Input_Voltage_B]);
    pf32(p, data_buf[IDX_Input_Current_B]);
    pf32(p, data_buf[IDX_Output_Voltage_B]);
    pf32(p, data_buf[IDX_Output_Current_B]);
    pf32(p, data_buf[IDX_Input_Voltage_C]);
    pf32(p, data_buf[IDX_Input_Current_C]);
    pf32(p, data_buf[IDX_Output_Voltage_C]);
    pf32(p, data_buf[IDX_Output_Current_C]);
    pf32(p, data_buf[IDX_Input_Voltage_D]);
    pf32(p, data_buf[IDX_Input_Current_D]);
    pf32(p, data_buf[IDX_Output_Voltage_D]);
    pf32(p, data_buf[IDX_Output_Current_D]);
    pf32(p, data_buf[IDX_Latitude]);
    pf32(p, data_buf[IDX_Longitude]);
    pf32(p, data_buf[IDX_Altitude]);
    pf32(p, data_buf[IDX_Speed]);
    pf32(p, data_buf[IDX_acc_X]);
    pf32(p, data_buf[IDX_acc_Y]);
    pf32(p, data_buf[IDX_acc_Z]);
    pf32(p, data_buf[IDX_Throttle_Perc]);
    pi16(p, data_buf[IDX_Brake_Status]);
    build_flags_bytes(p); p += 10;

    return finalize(out, 'A', (uint16_t)(p - (out + 9)));
}

// ---------------------------------------------------------------------------
// Packet B — Output_Order_B (temperatures + cell voltages, ~144 byte payload)
// ---------------------------------------------------------------------------
uint16_t build_packet_B(uint8_t* out) {
    uint8_t* p = out + 9;

    pf32(p, data_buf[IDX_Timestamp]);
    // CMU temperatures
    pf16(p, data_buf[IDX_CMU1_Temp]);
    pf16(p, data_buf[IDX_Cell1_Temp]);
    pf16(p, data_buf[IDX_CMU2_Temp]);
    pf16(p, data_buf[IDX_Cell2_Temp]);
    pf16(p, data_buf[IDX_CMU3_Temp]);
    pf16(p, data_buf[IDX_Cell3_Temp]);
    pf16(p, data_buf[IDX_CMU4_Temp]);
    pf16(p, data_buf[IDX_Cell4_Temp]);
    pf16(p, data_buf[IDX_CMU5_Temp]);
    pf16(p, data_buf[IDX_Cell5_Temp]);
    // Device temperatures
    pf16(p, data_buf[IDX_Motor_Temp]);
    pf16(p, data_buf[IDX_HeatSink_Temp]);
    pf16(p, data_buf[IDX_DSP_Board_Temp]);
    pf16(p, data_buf[IDX_Mosfet_Temp_A]);
    pf16(p, data_buf[IDX_Controller_Temp_A]);
    pf16(p, data_buf[IDX_Mosfet_Temp_B]);
    pf16(p, data_buf[IDX_Controller_Temp_B]);
    pf16(p, data_buf[IDX_Mosfet_Temp_C]);
    pf16(p, data_buf[IDX_Controller_Temp_C]);
    pf16(p, data_buf[IDX_Mosfet_Temp_D]);
    pf16(p, data_buf[IDX_Controller_Temp_D]);
    // Cell voltages (40 × float16)
    for (int i = IDX_CMU1_Cell0_Voltage; i <= IDX_CMU5_Cell7_Voltage; i++)
        pf16(p, data_buf[i]);
    // Cabin sensors
    pi16(p, data_buf[IDX_Cabin_CO_Content]);
    pi16(p, data_buf[IDX_Cabin_CH4_Content]);
    pi16(p, data_buf[IDX_Cabin_NH3_Content]);
    pi16(p, data_buf[IDX_Cabin_NO2_Content]);
    pi16(p, data_buf[IDX_Cabin_O2_Content]);
    pi16(p, data_buf[IDX_Cabin_Temperature]);
    pi32(p, data_buf[IDX_Cabin_Pressure]);
    pi16(p, data_buf[IDX_Cabin_CO2_Content]);

    return finalize(out, 'B', (uint16_t)(p - (out + 9)));
}
