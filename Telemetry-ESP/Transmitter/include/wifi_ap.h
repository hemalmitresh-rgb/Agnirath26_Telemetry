#pragma once

#define WIFI_SSID  "AgniRath_Telemetry"
#define WIFI_PASS  ""     // open network — set a password if needed
#define WIFI_PORT  4210   // TCP port; connect laptop to AgniRath_Telemetry then use wifi_receiver.py

// Start the soft AP and TCP server.
void wifi_ap_init();

// Read data_buf and send the corresponding fields as a newline-terminated JSON
// line to any connected TCP client.
void wifi_ap_send_A();
void wifi_ap_send_B();
