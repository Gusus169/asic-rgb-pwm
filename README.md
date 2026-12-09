![](../../workflows/gds/badge.svg) ![](../../workflows/docs/badge.svg) ![](../../workflows/test/badge.svg) ![](../../workflows/fpga/badge.svg)

# 3-Channel RGB PWM ASIC

## What is Tiny Tapeout?

Tiny Tapeout is an educational project that aims to make it easier and cheaper than ever to get your digital and analog designs manufactured on a real chip.

## What is My Tiny Tapeout about?

My ASIC is a 3-channel PWM that feeds an RGB LED, driven by 3 potentiometers through an external ADC (MCP3008) using the SPI protocol.


## 2D view of my Design


![2D View](assets/2D%20Silicon.png)


## 3D view of my Design

![3D View](assets/3D%20Screenshort.png)



View the GDS visualizer [here](https://gds-viewer.tinytapeout.com/?pdk=gf180mcuD&model=https%3A%2F%2Fgusus169.github.io%2Fasic-rgb-pwm%2F%2Ftinytapeout.oas)


## Simulation Results

![GTKWave simulation showing RGB PWM outputs](assets/gtkwave-rgb-pwm-new.png)

GTKWave shows changing simulated ADC readings, their conversion into RGB brightness values, and the controller clearing its readings and restarting after a reset during an SPI transfer.

## Physical Test on iCEPi Zero and A custom Pico




https://github.com/user-attachments/assets/980bab50-3b79-4401-a481-2ee576aa3395



> [!NOTE]
> The [Test Video](assets/iCEPi Zero_test.mp4) is at 2X speed. 

### What's Happening in the Video?


The FPGA runs my controller’s Verilog. It requests channels 0, 1, and 2 and receives readings over SPI from [Forge](https://github.com/Gusus169/FORGE-V1.0), my custom dev board, which emulates the MCP3008 ADC. Forge cycles through three sets of values written in code, and the FPGA uses these readings to generate the red, green, and blue PWM outputs. These outputs drive the onboard FPGA LEDs and are also connected to three external pins for demonstration.

In the final build, three potentiometers would control the brightness. A real MCP3008 would convert their analog voltages into digital readings and send them to my chip over SPI. The chip would then control the red, green, and blue brightness of a single RGB LED.

## About my Design

This is an 8-bit PWM controller design for a 1 MHz clock. Three potentiometers independently control the red, green, and blue brightness. The chip uses an external MCP3008 ADC to convert their analog voltages into 10-bit readings, which the chip receives over SPI.

The chip has three separate comparators for the R, G, B outputs, all running on a shared 8-bit counter. Each comparator compares the counter value against its channel’s brightness threshold, derived from the ADC reading, to generate PWM.  

The 10-bit ADC readings are converted into brightness thresholds from 0 to 256, allowing fully off and fully on outputs. With a 1 MHz clock and a 256-count PWM period, the PWM frequency is approximately 3.906 kHz.


## The experience

I found out about this amazing opportunity through [HackClub](https://asic.hackclub.com/), which supported teenagers designing their own chips and helped them get their designs manufactured through Tiny Tapeout. When I found out about the program, I was under a lot of pressure; while being a high school senior, I was balancing college applications and a rigorous schedule. On top of that, my knowledge about programming, HDLs, and ASICs was quite limited, but this opportunity was too good to be left out. 

I started researching and working on my projects at night while taking care of school and extracurriculars during the day. I started off by making a small simulation in Wokwi to learn about flip-flops, clock edges, two bit counters, and then combining gates to control the LED duty cycle. I took small steps as I was learning this stuff for the first time. I translated my two-bit design into Verilog and wrote testbenches to check its behavior. I then expanded it into an eight-bit PWM controller and eventually three PWM channels for RGB, sharing one counter. As the gate-level simulations became large and repetitive, I relied more on Verilog testbenches and waveform inspection. Later, I built a four-bit shift register to understand serial data reception before expanding it into the ten-bit receiver used for the ADC.

The toughest part for me was wrapping my brain around concepts that were exponentially increasing in scale, i.e., 2 to 4 to 8 bits, while designing the chip on a time crunch. I handled that challenge by staring at the Wokwi simulations, breaking down the logic, researching, and asking AI for explanations. The HDL Verilog felt much easier than the circuits it is used to describe.


## Heartfelt Gratitude Towards
- [HackClub](https://hackclub.com/)
- [ASIC by Kai Pereira & HackClub](https://asic.hackclub.com/)
- [Kai Pereira](https://github.com/KaiPereira)
- [Tiny Tapeout](https://tinytapeout.com/)
