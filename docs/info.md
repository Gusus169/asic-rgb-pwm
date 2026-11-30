<!---

This file is used to generate your project datasheet. Please fill in the information below and delete any unused
sections.

You can also include images in this folder and reference them in the markdown. Each image must be less than
512 kb in size, and the combined size of all images must be less than 1 MB.
-->

## How it works

- This design is an RGB PWM controller intended to run from a 1 MHz clock. It reads three potentiometers through an external MCP3008 ADC using SPI.

- The chip repeatedly requests Channels 0, 1, and 2, which control red, green, and blue, respectively. Each 10-bit reading is stored until another reading is received again

- The readings are converted from the ADC's 0-1023 output to the chip's 0-256 output, which further feeds into brightness thresholds of three structural comparators, which compare it against an 8-bit counter. Each PWM output is high while the counter is below its threshold.

- At a 1 MHz input clock, the PWM frequency is approximately 3.906 kHz. The SPI clock is 125 kHz. The minimum ADC reading produces a continuously low output, and the maximum reading produces a continuously high output.

- The design also includes my initials @Singh silicon artwork, which has no electrical function.


## How to test

### Connections

| Signal | Connection |
|---|---|
| clk | External 1 MHz clock |
| rst_n | Active-low reset |
| ui_in[0] | MCP3008 DOUT / MISO |
| uo_out[0] | Red PWM |
| uo_out[1] | Green PWM |
| uo_out[2] | Blue PWM |
| uo_out[3] | MCP3008 CS/SHDN |
| uo_out[4] | MCP3008 CLK |
| uo_out[5] | MCP3008 DIN / MOSI |


- Select the project on Tiny Tapeout and set the clock to 1 MHz
- Connect the potentiometers to MCP3008 ADC channels 0, 1, 2.
- Connect the ADC using the pinout above
- Hold rst_n low for a few clock cycles, then bring it high to start.
- Turn the potentiometers and check the PWM outputs through an oscilloscope, logic analyzer, or the physical RGB
- For simulation, run make FST= from the test directory to check SPI communication and PWM behavior.

- Make sure to check the voltage compatibility of all the components and that everything has a common ground!

- Play around with my project!!!! I hope you like it!!


## External hardware

- One MCP3008 ADC.
- Three potentiometers.
- An RGB LED
- 1 MHz clock source
