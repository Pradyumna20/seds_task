# SEDS BPHC Avionics Induction 2026-2027 — Athena's Intern

Name: Pradyumna Pathak
ID: 2025AAPS0291H

## Task 1: Finding the Sea Floor

For this task I used matplotlib and its animation module for the animation. Then I used pandas to read the CSV file, where "seconds" holds the time of each reading and "depths" holds the depth value, or None if that reading is broken. Some readings are broken and show the text "#VALUE!" instea  of a number, so I catch the error trying to convert to float and store None for now to define missing/corrupted data.

Then, to avoid spikes and jumps which are phyysically not possible, I check and analyse the data first to see what should be considered normla. For every pair of adjacent readings, the jump is calculated, and then those changes are sorted descending so I can see where ordinary sensor noise ends and actual corrupted data appears. The printed lst looks like `[1006.3, 1000.6, 160.3, 135.5, 53.9, 49.4, ...]` the first 4 numbers belong to the two corrupted points, and after that the jumps drop straight down to around 54 and below, which is just normal noise. So any threshold between 54 and 135 separates the noise from corrupted data, so I picked 80 as a round number in the middle of that gap.

After that, I remove those spike errors: a real depth senor cannot suddenly jump 80+ metres in one second and then jump straight back th next second, so the reading in the middle has to be corrupted, and I set it to None t0o.

Next, I fill the missing values using linear interpolation. For every None, I find the nearest good reading before it and the nearest good reading after it, then draw a straight line between them to estimate what the missing value probably was. I don't actually need a dynamic method like this since this dataset has minimal corrupted points which I could fix manually, but in case of a larger dataset it helps.

Then, I fill the sensor noise with a moving average for each point, average it together with a few neighbours on either side. This prevents sudden spikes and gives a noise-free, better understanding of the depth flow.

Finally, the last step is drawing the graph and animating it — I experimented with different sizes and colors and AI prompting to find the right graph setup. I used AI to learn the matplotlib library and used prompts to make the graph look good and figure out the appropriate methods in the library, along with sizing and the main part was to sync it every second as in the original 1 sec dataset. I plotted two graphs on the same axes so they could be compared directly,the cleaned but still noisy depth reading, and the smoothed depth on top of it.

## Task 2: Keeping Watch Over Odysseus

First I made all the possible states the ship can be in using an enum instead of plain text, so comparing states in the code is just comparing numbers instead of strings.

Then I wrote a function that reads how far away the nearest object is using the ultrasonic sensor, sending a short pulse and timing how long it takes to bounce back to get a distance in cm. For the push button I only count it once per press instead of every loop while its held down, so tapping it toggles the anchor cleanly.

The state machine checks the button first since dropping the anchor protects the ship from anything. While already in a storm or near charybdis I onl check the sensor matching whatever danger is already active, so whichever one triggered first stays labelled as active. I used milis for a five second timer, and if the ship stays in danger for five seconds without escaping or anchoring it becomes wrecked for good. A senior clarified that this timer belongs to being in danger continuously, not to whichever specific danger is active, so if the storm ends while still near charybdis I switch the label to charybdis instead of resetting to open sea, and the timer keeps counting from the same starting point. It only actually resets to open sea once neither danger is true anymore.

Then I turn the LED and buzer on or off to match the state, blinking the LED during a storm using millis so the rest of the program doesn't freeze, and finally print the current state's name on the LCD so its visible without watching the ship directly.

Testing this in Tinkercad came with its own issues. The code kept giving an invalid header file error even though it compiled fine in the real Arduino IDE, turns out Tinkercad doesn't auto generate function prototypes like the real IDE does, so I had to add forward declarations for functions used before they're defined. Even after it compiled the LCD stayed blank, since Tinkercad's PCF8574 based LCD type has a bug where nothing renders even with correct wiring so I switched to MCP23008 based with the Adafruit_LiquidCrystal library instead, which worked. Lastly the light sensor never triggered a storm because I was computing the threshold as half of whatever it read at startup, but Tinkercad's simulated range only goes from about 54 to 900, so that could fall below the sensor's own minimum I fixed it with a fixed threshold of 477, the middle of that real range, instead of depending on the startup reading.

## Assumptions

- Assumed "Point" numbers correspond directly to elapsed seconds (Point 1 = t=1s), as stated in the task
- Chose a fixed 80m/second jump threshold for spike detection since it directly matched the physical constraint described in the task and cleanly caught only the 2 genuine spikes
- Went with linear interpolation (instead of just dropping the broken points) so the animation stays at exactly 1 point per second with no gaps or reducing the data points instead
- Smoothing window is 11 points (5s on either side) it is small enough to still track the ship's real up/down movement, big enough to flatten out the second-to-second noises
- Only 3 of 300 points needed fixing, which can be done easily but i used simple interpolation. For more complex data different methods can be used.
- Used Adafruit_LiquidCrystal instead of LiquidCrystal_I2C for the LCD, since Tinkercad's PCF8574 emulation has a bug where nothing renders even with correct wiring
- Ligh sensor storm threshold is a fixed 477 instead of half of whatever the sensor reads at startup, since Tinkercad's simulated range (54 to 900) in my case it was that so made the dynamic version sometimes unreachable depending on where the slider happened to be

