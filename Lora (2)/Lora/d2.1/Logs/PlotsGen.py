import os
import pandas as pd
import matplotlib.pyplot as plt
from sklearn.cluster import KMeans
import numpy as np
import struct

# ==========================================
# Data Loading & Preprocessing
# ==========================================
input_file = 'SaiRun\\SaiRun_cleaned.csv'
output_folder = os.path.splitext(os.path.basename(input_file))[0]
print(output_folder)
os.makedirs(output_folder, exist_ok=True)


df = pd.read_csv(input_file)

df['Power_consumed'] = df['Bus_Current'] * df['Bus_Voltage']
df['Total_Input_Power'] = df['Input_Current_A'] * df['Input_Voltage_A'] + df['Input_Current_B'] * df['Input_Voltage_B'] + df['Input_Current_C'] * df['Input_Voltage_C'] + df['Input_Current_D'] * df['Input_Voltage_D']

def save_fig(name):
    plt.tight_layout()
    fig_path = os.path.join(output_folder, f"{name}.png")
    plt.savefig(fig_path, dpi=200)
    print(f"Saved figure: {fig_path}")
    plt.close()


df['_rx_time'] = pd.to_datetime(df['_rx_time'], format='ISO8601').dt.tz_convert('Asia/Kolkata')
# Derive a numeric seconds-since-midnight column for clean time-axis plots
df['_time_sec'] = (df['_rx_time'].dt.hour * 3600
                   + df['_rx_time'].dt.minute * 60
                   + df['_rx_time'].dt.second
                   + df['_rx_time'].dt.microsecond / 1e6)
# Human-readable HH:MM:SS label column
df['_time_str'] = df['_rx_time'].dt.strftime('%H:%M:%S')
df['Vehicle_Velocity'] = df['Vehicle_Velocity'] 
# df = df[(df['Vehicle_Velocity'] < 80) & (df['Power_consumed'] < 3000) & (df['Vehicle_Velocity'] > 0)]

# Fix SOC_Ah formatting issue (stored as raw bytes instead of float)
def fix_soc_float(val):
    if pd.isna(val): return val
    if val > 1e6: 
        try:
            return struct.unpack('f', struct.pack('I', int(val)))[0]
        except:
            return val
    return val

df['SOC_Ah'] = df['SOC_Ah'].apply(fix_soc_float)

# Calculate Acceleration and setup low acceleration dataframe
df['Time_diff'] = df['_rx_time'].diff().dt.total_seconds()
df['Acceleration'] = df['Vehicle_Velocity'].diff() / df['Time_diff']
df_low_accel = df[df['Acceleration'].abs() < 0.1].copy()

# Derived columns for Power and Velocity
df['Output_Power'] = df['Bus_Voltage'] * df['Bus_Current']
df_low_accel['Output_Power'] = df_low_accel['Bus_Voltage'] * df_low_accel['Bus_Current']
df_low_accel['Vehicle_Velocity_kmph'] = df_low_accel['Vehicle_Velocity'] 

# Derived columns for Battery Level
df['Pack_Voltage_V'] = df['Pack_Voltage'] / 1000.0
df['Battery_Level_Pct'] = ((df['SOC_Ah'] * df['Pack_Voltage_V']) / 3055.0) * 100

mppt_mapping = [('A', '1'), ('B', '2'), ('C', '3'), ('D', '4')]



# plt.figure(figsize=(10, 6))
# plt.scatter(df['_time_sec'],df['Bus_Voltage'], alpha = 0.5, c = "blue")
# # Tick labels: pick ~8 evenly spaced samples and show HH:MM:SS
# _tick_idx = np.linspace(0, len(df) - 1, 8, dtype=int)
# _tick_sec = df['_time_sec'].iloc[_tick_idx].values
# _tick_lbl = df['_time_str'].iloc[_tick_idx].values
# plt.xticks(_tick_sec, _tick_lbl, rotation=45)
# plt.xlabel("Time of Day (HH:MM:SS)")
# plt.ylabel("Bus Voltage (V)")
# plt.grid(True, linestyle='--', alpha=0.6)
# plt.tight_layout()
# plt.show()

plt.figure(figsize=(10, 6))
plt.plot(df['_time_sec'], df['Vehicle_Velocity'], alpha = 0.5, c = "red")
# Tick labels: pick ~8 evenly spaced samples and show HH:MM:SS
_tick_idx = np.linspace(0, len(df) - 1, 8, dtype=int)
_tick_sec = df['_time_sec'].iloc[_tick_idx].values
_tick_lbl = df['_time_str'].iloc[_tick_idx].values
plt.xticks(_tick_sec, _tick_lbl, rotation=45)
plt.xlabel("Time of Day (HH:MM:SS)")
plt.ylabel("Vehicle Velocity (kmph)")
plt.title("Vehicle Velocity vs Time")
plt.grid(True, linestyle='--', alpha=0.6)
plt.tight_layout()
plt.show()




# # ==========================================
# # Plot 1: Vehicle Velocity vs Power Consumed
# # ==========================================
# plt.figure(figsize=(8, 5))
# plt.scatter(df['Vehicle_Velocity'], df['Power_consumed'], alpha=0.5)
# plt.xlabel('Vehicle Velocity (m/s)')
# plt.ylabel('Power Consumed (W)')
# plt.title('Vehicle Velocity vs Power Consumed')
# plt.grid(True, linestyle='--', alpha=0.6)
# save_fig('Vehicle Velocity vs Power Consumed')



# # ==========================================
# # Plot 2: CMU temp vs time
# # ==========================================
# plt.figure(figsize=(10, 6))
# plt.scatter(df['_time_sec'], df['CMU1_Temp'], alpha=0.5, label='CMU1', color='blue')
# plt.scatter(df['_time_sec'], df['CMU2_Temp'], alpha=0.5, label='CMU2', color='red')
# # Tick labels: pick ~8 evenly spaced samples and show HH:MM:SS
# _tick_idx = np.linspace(0, len(df) - 1, 8, dtype=int)
# _tick_sec = df['_time_sec'].iloc[_tick_idx].values
# _tick_lbl = df['_time_str'].iloc[_tick_idx].values
# plt.xticks(_tick_sec, _tick_lbl, rotation=45)
# plt.xlabel('Time of Day (HH:MM:SS)')
# plt.grid()
# plt.ylabel('CMU Temperature (°C)')
# plt.title('CMU Temperature vs Time')
# plt.legend()
# save_fig('CMU Temperature vs Time')




# # ==========================================
# # Plot 2: Vehicle Velocity vs Output Power (Low Acceleration)
# # ==========================================
# # Target velocities in km/h
# target_velocities_kmph = [30,40,50,60] 
# # Range of +/- 5 m/s converted to km/h

# range_kmph = 5

# plt.figure(figsize=(10, 6))
# plt.scatter(df_low_accel['Vehicle_Velocity_kmph'], df_low_accel['Output_Power'], 
#             alpha=0.5, color='orange', label='Data Points')

# # Compute and plot custom averages
# for i, target in enumerate(target_velocities_kmph):
#     mask = (df_low_accel['Vehicle_Velocity_kmph'] >= target - range_kmph) & \
#            (df_low_accel['Vehicle_Velocity_kmph'] <= target + range_kmph)
#     subset = df_low_accel[mask]
    
#     if not subset.empty:
#         avg_power = subset['Output_Power'].mean()
#         plt.scatter(target, avg_power, color='red', s=200, marker='o', edgecolor='black', zorder=5, 
#                     label='Avg within +/- 5 m/s' if i == 0 else "")
#         plt.annotate(f'Target: {target} km/h\nAvg: {avg_power:.0f} W\n(+/- 5 m/s)', 
#                      (target, avg_power), textcoords="offset points", xytext=(0, 15), 
#                      ha='center', bbox=dict(boxstyle="round,pad=0.3", fc="white", ec="black", lw=1, alpha=0.8),
#                      fontweight='bold', zorder=6)

# plt.xlabel('Vehicle Velocity (km/h)')
# plt.ylabel('Output Power (W)')
# plt.title('Vehicle Velocity vs Output Power (Low Acceleration)')
# plt.legend()
# plt.grid(True, linestyle='--', alpha=0.6)
# save_fig('Vehicle Velocity vs Output Power (Low Acceleration)')


# # ==========================================
# # Plot 3: Input Power (Solar) vs Time
# # ==========================================
# df1 = df.iloc[:800]
# plt.figure(figsize=(10, 5))
# plt.scatter(df1['_time_sec'], df1['Total_Input_Power'], color='green', s=10, alpha=0.5)
# _tick_idx1 = np.linspace(0, len(df1) - 1, 8, dtype=int)
# _tick_sec1 = df1['_time_sec'].iloc[_tick_idx1].values
# _tick_lbl1 = df1['_time_str'].iloc[_tick_idx1].values
# plt.xticks(_tick_sec1, _tick_lbl1, rotation=45)
# plt.xlabel('Time of Day (HH:MM:SS)')
# plt.ylabel('Total Solar Input Power (W)')
# plt.title('Input Power (Solar) vs Time')
# plt.grid(True, linestyle='--', alpha=0.6)
# save_fig('Input Power (Solar) vs Time')


# # ==========================================
# # Plot 4: Input Power vs Mosfet Temps w/ Cluster Timestamps
# # ==========================================
# plt.figure(figsize=(12, 8))

# def plot_and_cluster(temp_col, marker, color, label):
#     valid = df[[temp_col, 'Total_Input_Power', '_rx_time']].dropna()
#     if len(valid) == 0: return
    
#     kmeans = KMeans(n_clusters=3, random_state=42, n_init=10)
#     X = valid[[temp_col, 'Total_Input_Power']].values
#     valid['cluster'] = kmeans.fit_predict(X)
    
#     plt.scatter(valid[temp_col], valid['Total_Input_Power'], label=f'{label}', alpha=0.3, marker=marker, color=color)
    
#     for cluster_id in range(3):
#         c_data = valid[valid['cluster'] == cluster_id]
#         if len(c_data) == 0: continue
        
#         cx = c_data[temp_col].mean()
#         cy = c_data['Total_Input_Power'].mean()
        
#         avg_ts_val = c_data['_rx_time'].astype('int64').mean()
#         avg_ts = pd.to_datetime(avg_ts_val)
#         time_str = avg_ts.strftime('%H:%M:%S')
        
#         plt.scatter(cx, cy, color='black', s=80, edgecolor='white', zorder=5)
#         plt.annotate(f'{time_str}', (cx, cy), xytext=(5, 5), textcoords='offset points',
#                      bbox=dict(boxstyle="round,pad=0.2", fc="white", ec="black", lw=1, alpha=0.8),
#                      fontsize=8, fontweight='bold', zorder=6)

# plot_and_cluster('Mosfet_Temp_A', 'o', 'blue', 'MPPT A Mosfet')
# plot_and_cluster('Mosfet_Temp_B', 'x', 'red', 'MPPT B Mosfet')
# plot_and_cluster('Mosfet_Temp_C', '^', 'green', 'MPPT C Mosfet')
# plot_and_cluster('Mosfet_Temp_D', 's', 'purple', 'MPPT D Mosfet')

# plt.xlabel('Mosfet Temperature (°C)')
# plt.ylabel('Total Input Power (W)')
# plt.title('Total Input Power vs Mosfet Temps (with Cluster Avg Timestamps)')
# plt.legend()
# plt.grid(True, linestyle='--', alpha=0.6)
# save_fig('Total Input Power vs Mosfet Temps (with Cluster Avg Timestamps)')


# # ==========================================
# # Plot 5: Each MPPT Power Input vs Time of Day
# # ==========================================
# plt.figure(figsize=(10, 6))
# for letter, num in mppt_mapping:
#     power = df[f'Input_Voltage_{letter}'] * df[f'Input_Current_{letter}']
#     plt.scatter(df['_time_sec'], power, label=f'MPPT {num}', s=10, alpha=0.5)
# _tick_idx5 = np.linspace(0, len(df) - 1, 8, dtype=int)
# _tick_sec5 = df['_time_sec'].iloc[_tick_idx5].values
# _tick_lbl5 = df['_time_str'].iloc[_tick_idx5].values
# plt.xticks(_tick_sec5, _tick_lbl5, rotation=45)
# plt.xlabel('Time of Day (HH:MM:SS)')
# plt.ylabel('MPPT Input Power (W)')
# plt.title('Each MPPT Power Input vs Time of Day')
# plt.legend()
# plt.grid(True, linestyle='--', alpha=0.6)
# save_fig('Each MPPT Power Input vs Time of Day')


# # ==========================================
# # Plot 6: Each MPPT Power Input vs ITS OWN Mosfet Temp
# # ==========================================
# fig, axs = plt.subplots(2, 2, figsize=(14, 10))
# axs = axs.flatten()

# for i, (letter, num) in enumerate(mppt_mapping):
#     power = df[f'Input_Voltage_{letter}'] * df[f'Input_Current_{letter}']
#     temp_col = f'Mosfet_Temp_{letter}'
    
#     axs[i].scatter(df[temp_col], power, alpha=0.5, label=f'Mosfet {letter} Temp', color='darkblue')
#     axs[i].set_xlabel(f'Mosfet Temperature {letter} (°C)')
#     axs[i].set_ylabel(f'MPPT {num} Power (W)')
#     axs[i].set_title(f'MPPT {num} Power Input vs Mosfet Temp {letter}')
#     axs[i].legend()
#     axs[i].grid(True, linestyle='--', alpha=0.6)

# plt.tight_layout()
# save_fig('Each MPPT Power Input vs Its Own Mosfet Temp')


# # ==========================================
# # Plot 7: Battery Level vs Time
# # ==========================================
# plt.figure(figsize=(10, 5))
# plt.scatter(df['_time_sec'], df['Battery_Level_Pct'], color='purple', s=10, alpha=0.5)
# _tick_idx7 = np.linspace(0, len(df) - 1, 8, dtype=int)
# _tick_sec7 = df['_time_sec'].iloc[_tick_idx7].values
# _tick_lbl7 = df['_time_str'].iloc[_tick_idx7].values
# plt.xticks(_tick_sec7, _tick_lbl7, rotation=45)
# plt.xlabel('Time of Day (HH:MM:SS)')
# plt.ylabel('Battery Level (%)')
# plt.title('Battery Level vs Time (%)')
# plt.grid(True, linestyle='--', alpha=0.6)
# save_fig('Battery Level vs Time')