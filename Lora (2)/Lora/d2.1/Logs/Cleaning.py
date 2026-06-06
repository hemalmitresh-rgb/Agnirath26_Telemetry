import pandas as pd

df = pd.read_csv('TestRun.csv')
# df = pd.concat([df1, df2, df3], ignore_index=True)

# print(df['Vehicle_Velocity'][260])

df.query("Vehicle_Velocity != 0", inplace=True)
df.dropna(inplace=True)

# df.to_csv('Dinesh_Run.csv', index=False)