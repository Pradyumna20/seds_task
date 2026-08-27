"""
SEDS BPHC Avionics Induction 2026-2027 - Task 1: Finding the Sea Floor
Name: Pradyumna Pathak
ID: 2025AAPS0291H

This program reads depth sensor readings from a CSV file, fixes any
broken readings, smooths out sensor noise, and draws a graph that fills
in one point every second (like watching the ship's journey happen live).
"""

import pandas as pd
import matplotlib.pyplot as plt
import matplotlib.animation as animation

DATA_FILE = "Depth Data.csv"
SMOOTHING_POINTS = 11  # how many neighbouring points to avg, used later for smoothening


"""
1) use pandas to read the CSV file
"seconds" holds the time of each reading.
"depths" holds the depth value, or None if that reading is broken.
"""
data = pd.read_csv(DATA_FILE)  # pandas reads the CSV into a table
seconds = data["Point"].tolist()
depth_texts = data["Depth (m)"].tolist()  # still mixed numbers/text at this point

depths = []
for depth_text in depth_texts:
    """Some readings are broken and show the text "#VALUE!" instead of a
     number, so we catch the error trying to convert to float and store
     None for now to define missing/corrupted data """
    try:
        depths.append(float(depth_text))
    except ValueError:
        depths.append(None)


"""
2) To avoid spikes and jumps which are phyysically not possible we check and analyse the data first to see what should be considered normla.
For every pair of adjacent readings, the jump is calculated
Then those changes are sorted, biggest-first so we can see where
ordinary sensor noise ends and actual corrupted data appears.
"""
jumps = []
for i in range(1, len(depths)):
    previous_value = depths[i - 1]
    current_value = depths[i]
    if previous_value is None or current_value is None:
        continue  # skips null values
    jumps.append(round(abs(current_value - previous_value), 1)) # store the rounded differences

jumps_sorted_biggest_first = sorted(jumps, reverse=True) #sorting them
print("10 biggest second-to-second jumps in the data:")
print(jumps_sorted_biggest_first[:10])

""" The printed lst looks like [1006.3, 1000.6, 160.3, 135.5, 53.9, 49.4, ...]
 The first 4 numbers belong to the two corrupted points. After that, jumps drop
 straight down to around 54 and below, which is just normal noisy movement.
 So any threshold between 54 and 135 separates the noise from corrupted data. So i picked 
 picked 80 as a round number in the middle of that gap."""

MAX_NORMAL_JUMP = 80  # so basically a real reading can't change by more than this many metres in 1 second

"""
3) Removing those spike errors here
A real depth senor cannot suddenly jump MAX_NORMAL_JUMP+ metres in one
second and then jump straight back th next second. The reading in middle has to be corrupted so we set it
to None t0o.
"""
for i in range(1, len(depths) - 1):
    before_value = depths[i - 1]
    current_value = depths[i]
    after_value = depths[i + 1]

    if before_value is None or current_value is None or after_value is None:
        continue  

    jump_in = abs(current_value - before_value)
    jump_out = abs(after_value - current_value)

    if jump_in > MAX_NORMAL_JUMP and jump_out > MAX_NORMAL_JUMP:
        depths[i] = None

# Count how many readings ended up broken/missing in total
broken_count = 0
for value in depths:
    if value is None:
        broken_count += 1
print(f"Fixed {broken_count} corrupted reading(s) out of {len(depths)}.")


"""
4) Ill fill the missing values by using linear interpolation.
For every None, we find the nearest good reading before it and the
nearest good reading after it, then draw a straight line between them
to estimate what the missing value probably was.
"""
for i in range(len(depths)):
    if depths[i] is not None:
        continue  # continue if data is not None

    # search backwards for the nearest known (non-None) value
    before_index = i - 1
    while before_index >= 0 and depths[before_index] is None:
        before_index -= 1

    # search forwards for the nearest known (non-None) value
    after_index = i + 1
    while after_index < len(depths) and depths[after_index] is None:
        after_index += 1

    if before_index < 0:
        # missing value is at the very start, just copy the next known one
        depths[i] = depths[after_index]
    elif after_index >= len(depths):
        # missing value is at the very end, just copy the previous known one
        depths[i] = depths[before_index]
    else:
        # just interpolate a value between the nearest non null values, based on how far they are using a fraction
        before_value = depths[before_index]
        after_value = depths[after_index]
        fraction = (i - before_index) / (after_index - before_index)
        depths[i] = before_value + (after_value - before_value) * fraction
# alko we dont actually need a dynamic method like this since this has minimal corrupted points which i can manually fix, but in case of a large dataset it helps.

"""
5)Here i filled the sensor noise with a moving average.
For each point, average it together with a few neighbours on either
side. This will prevent sudden spikes and gives a noise free better understanding of depth flow.
"""
smoothed_depths = []
half_window = SMOOTHING_POINTS // 2

for i in range(len(depths)):
    window_start = max(0, i - half_window)  #starting half before it, 0 if first val, so max func used here
    window_end = min(len(depths), i + half_window + 1) #after it, max len if the last val so min func used
    nearby_values = depths[window_start:window_end] 
    average = sum(nearby_values) / len(nearby_values) #add the values and find avg
    smoothed_depths.append(average)


"""
6) final step of drawing the graph and animating it, experimented with different sizes and colors and AI prompting to find the right graph setup.
"""

# figure = the window, plot_area = the graph inside it
figure, plot_area = plt.subplots(figsize=(10, 6))

""" We're plotting two graphs on the same axes here so we can compare them:
depth_line is the cleaned but still noisy reading, smooth_line is the
 moving-average version. both start as empty lines, we fill them in as
 the animation plays """
depth_line, = plot_area.plot([], [], color="tab:blue", alpha=0.4, label="Depth reading")
smooth_line, = plot_area.plot([], [], color="tab:orange", linewidth=2, label="Smoothed depth")

# fix the axis ranges up front  so the graph doesn't resize while animating
plot_area.set_xlim(min(seconds), max(seconds))
plot_area.set_ylim(min(depths) - 20, max(depths) + 20)
plot_area.set_xlabel("Time (s)")
plot_area.set_ylabel("Depth (m)")
plot_area.set_title("Odysseus's Ship — Sea Floor Depth Over Time")
plot_area.grid(True, alpha=0.3)
plot_area.legend(loc="upper right")


def draw_up_to(frame_number):
    """Called once per second by FuncAnimation. Shows only the data up
    to frame_number, so the line looks like it's growing live."""
    visible_seconds = seconds[: frame_number + 1]
    visible_depths = depths[: frame_number + 1]
    visible_smoothed = smoothed_depths[: frame_number + 1]

    depth_line.set_data(visible_seconds, visible_depths)
    smooth_line.set_data(visible_seconds, visible_smoothed)
    return depth_line, smooth_line


# interval=1000 = 1 new point per second, matching the sensor's real rate
animation_player = animation.FuncAnimation(
    figure, draw_up_to, frames=len(seconds), interval=1000, blit=True, repeat=False
)

plt.tight_layout()
plt.show()
