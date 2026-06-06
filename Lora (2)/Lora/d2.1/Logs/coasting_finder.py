import pandas as pd

df = pd.read_csv('11-30Run\\11-30Run_cleaned.csv')

df = df[df['Vehicle_Velocity'] != 0].copy()
Coasting_speeds = [40,41,42,43,44, 45,46,47,48,49, 50,51,52,53,54, 55,56,57,58,59, 60,61,62,63,64]
Coasting_speed = 50
for Coasting_speed in Coasting_speeds :
    velocities = df['Vehicle_Velocity'].values
    size = len(velocities)
    count = 0
    pairs = []

    for i in range(size):
        if velocities[i] - Coasting_speed < 0.5 and velocities[i] - Coasting_speed > -0.5:
            count += 1
            if(count >= 10):
                temp_pair = [i-count, i+1]
        elif(count >= 10):
            pairs.append(temp_pair)
            count = 0
        else :
            count = 0
            
    print(pairs)
    
    

