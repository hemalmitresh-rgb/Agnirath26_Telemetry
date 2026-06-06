#include "wifi_ap.h"
#include "uplink.h"
#include "codec.h"
#include <Arduino.h>
#include <WiFi.h>
#include <stdio.h>

static WiFiServer  server(WIFI_PORT);
static WiFiClient  client;

// ---------------------------------------------------------------------------
// JSON-to-buffer helpers
// ---------------------------------------------------------------------------

static char buf[4096];
static int  bpos;
static bool bfirst;

static void jopen()  { bpos = 0; buf[bpos++] = '{'; bfirst = true; }
static void jclose() { buf[bpos++] = '}'; buf[bpos++] = '\n'; buf[bpos] = '\0'; }
static void jsep()   { if (!bfirst) buf[bpos++] = ','; bfirst = false; }

static void jf(const char* k, float v) {
    jsep();
    v = safe_float(v);   // guard NaN / Inf → 0.0
    bpos += snprintf(buf + bpos, sizeof(buf) - bpos, "\"%s\":%.4f", k, v);
}
static void ji(const char* k, int32_t v) {
    jsep();
    bpos += snprintf(buf + bpos, sizeof(buf) - bpos, "\"%s\":%d", k, (int)v);
}
static void ju(const char* k, uint32_t v) {
    jsep();
    bpos += snprintf(buf + bpos, sizeof(buf) - bpos, "\"%s\":%u", k, (unsigned)v);
}

static void jsend() {
    // accept a new client if none is connected
    if (!client || !client.connected()) {
        WiFiClient nc = server.accept();
        if (nc) {
            client = nc;
            Serial.println("WiFi: client connected");
        }
    }
    if (client && client.connected())
        client.write((const uint8_t*)buf, (size_t)bpos);
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void wifi_ap_init() {
    WiFi.softAP(WIFI_SSID, WIFI_PASS[0] ? WIFI_PASS : nullptr);
    server.begin();
    server.setNoDelay(true);
    Serial.printf("WiFi AP: %s  TCP port: %d  IP: %s\n",
                  WIFI_SSID, WIFI_PORT, WiFi.softAPIP().toString().c_str());
}

void wifi_ap_send_A() {
    jopen();
    jf("Timestamp",       data_buf[IDX_Timestamp]);
    jf("SOC_Ah",          data_buf[IDX_SOC_Ah]);
    jf("Pack_Voltage",    data_buf[IDX_Pack_Voltage]);
    jf("Pack_Current",    data_buf[IDX_Pack_Current]);
    jf("Bus_Voltage",     data_buf[IDX_Bus_Voltage]);
    jf("Bus_Current",     data_buf[IDX_Bus_Current]);
    jf("Motor_Velocity",  data_buf[IDX_Motor_Velocity]);
    jf("Vehicle_Velocity",data_buf[IDX_Vehicle_Velocity]);
    jf("PhaseC_Current",  data_buf[IDX_PhaseC_Current]);
    jf("PhaseB_Current",  data_buf[IDX_PhaseB_Current]);
    jf("Input_Voltage_A", data_buf[IDX_Input_Voltage_A]);
    jf("Input_Current_A", data_buf[IDX_Input_Current_A]);
    jf("Output_Voltage_A",data_buf[IDX_Output_Voltage_A]);
    jf("Output_Current_A",data_buf[IDX_Output_Current_A]);
    jf("Input_Voltage_B", data_buf[IDX_Input_Voltage_B]);
    jf("Input_Current_B", data_buf[IDX_Input_Current_B]);
    jf("Output_Voltage_B",data_buf[IDX_Output_Voltage_B]);
    jf("Output_Current_B",data_buf[IDX_Output_Current_B]);
    jf("Input_Voltage_C", data_buf[IDX_Input_Voltage_C]);
    jf("Input_Current_C", data_buf[IDX_Input_Current_C]);
    jf("Output_Voltage_C",data_buf[IDX_Output_Voltage_C]);
    jf("Output_Current_C",data_buf[IDX_Output_Current_C]);
    jf("Input_Voltage_D", data_buf[IDX_Input_Voltage_D]);
    jf("Input_Current_D", data_buf[IDX_Input_Current_D]);
    jf("Output_Voltage_D",data_buf[IDX_Output_Voltage_D]);
    jf("Output_Current_D",data_buf[IDX_Output_Current_D]);
    jf("Latitude",        data_buf[IDX_Latitude]);
    jf("Longitude",       data_buf[IDX_Longitude]);
    jf("Altitude",        data_buf[IDX_Altitude]);
    jf("Speed",           data_buf[IDX_Speed]);
    jf("acc_X",           data_buf[IDX_acc_X]);
    jf("acc_Y",           data_buf[IDX_acc_Y]);
    jf("acc_Z",           data_buf[IDX_acc_Z]);
    jf("Throttle_Perc",   data_buf[IDX_Throttle_Perc]);
    ji("Brake_Status",    (int32_t)data_buf[IDX_Brake_Status]);
    ju("Precharge_Contactor_Flags", (uint32_t)data_buf[IDX_Precharge_Contactor_Flags]);
    ju("Precharge_State_Flags",     (uint32_t)data_buf[IDX_Precharge_State_Flags]);
    ju("BMS_Flags",                 (uint32_t)data_buf[IDX_BMS_Flags]);
    ju("MC_Limit_Flags",            (uint32_t)data_buf[IDX_MC_Limit_Flags]);
    ju("MC_Error_Flags",            (uint32_t)data_buf[IDX_MC_Error_Flags]);
    ju("MPPT_A_Flags",              (uint32_t)data_buf[IDX_MPPT_A_Flags]);
    ju("MPPT_B_Flags",              (uint32_t)data_buf[IDX_MPPT_B_Flags]);
    ju("MPPT_C_Flags",              (uint32_t)data_buf[IDX_MPPT_C_Flags]);
    ju("MPPT_D_Flags",              (uint32_t)data_buf[IDX_MPPT_D_Flags]);
    jclose();
    jsend();
}

void wifi_ap_send_B() {
    jopen();
    jf("Timestamp",          data_buf[IDX_Timestamp]);
    jf("CMU1_Temp",          data_buf[IDX_CMU1_Temp]);
    jf("Cell1_Temp",         data_buf[IDX_Cell1_Temp]);
    jf("CMU2_Temp",          data_buf[IDX_CMU2_Temp]);
    jf("Cell2_Temp",         data_buf[IDX_Cell2_Temp]);
    jf("CMU3_Temp",          data_buf[IDX_CMU3_Temp]);
    jf("Cell3_Temp",         data_buf[IDX_Cell3_Temp]);
    jf("CMU4_Temp",          data_buf[IDX_CMU4_Temp]);
    jf("Cell4_Temp",         data_buf[IDX_Cell4_Temp]);
    jf("CMU5_Temp",          data_buf[IDX_CMU5_Temp]);
    jf("Cell5_Temp",         data_buf[IDX_Cell5_Temp]);
    jf("Motor_Temp",         data_buf[IDX_Motor_Temp]);
    jf("HeatSink_Temp",      data_buf[IDX_HeatSink_Temp]);
    jf("DSP_Board_Temp",     data_buf[IDX_DSP_Board_Temp]);
    jf("Mosfet_Temp_A",      data_buf[IDX_Mosfet_Temp_A]);
    jf("Controller_Temp_A",  data_buf[IDX_Controller_Temp_A]);
    jf("Mosfet_Temp_B",      data_buf[IDX_Mosfet_Temp_B]);
    jf("Controller_Temp_B",  data_buf[IDX_Controller_Temp_B]);
    jf("Mosfet_Temp_C",      data_buf[IDX_Mosfet_Temp_C]);
    jf("Controller_Temp_C",  data_buf[IDX_Controller_Temp_C]);
    jf("Mosfet_Temp_D",      data_buf[IDX_Mosfet_Temp_D]);
    jf("Controller_Temp_D",  data_buf[IDX_Controller_Temp_D]);
    for (int i = IDX_CMU1_Cell0_Voltage; i <= IDX_CMU5_Cell7_Voltage; i++) {
        int cmu  = (i - IDX_CMU1_Cell0_Voltage) / 8 + 1;
        int cell = (i - IDX_CMU1_Cell0_Voltage) % 8;
        char key[28];
        snprintf(key, sizeof(key), "CMU%d_Cell%d_Voltage", cmu, cell);
        jf(key, data_buf[i]);
    }
    ji("Cabin_CO_Content",  (int32_t)data_buf[IDX_Cabin_CO_Content]);
    ji("Cabin_CH4_Content", (int32_t)data_buf[IDX_Cabin_CH4_Content]);
    ji("Cabin_NH3_Content", (int32_t)data_buf[IDX_Cabin_NH3_Content]);
    ji("Cabin_NO2_Content", (int32_t)data_buf[IDX_Cabin_NO2_Content]);
    ji("Cabin_O2_Content",  (int32_t)data_buf[IDX_Cabin_O2_Content]);
    ji("Cabin_Temperature", (int32_t)data_buf[IDX_Cabin_Temperature]);
    ji("Cabin_Pressure",    (int32_t)data_buf[IDX_Cabin_Pressure]);
    ji("Cabin_CO2_Content", (int32_t)data_buf[IDX_Cabin_CO2_Content]);
    jclose();
    jsend();
}
