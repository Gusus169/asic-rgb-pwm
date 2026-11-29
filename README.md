![](../../workflows/gds/badge.svg) ![](../../workflows/docs/badge.svg) ![](../../workflows/test/badge.svg) ![](../../workflows/fpga/badge.svg)

# Asic-RGB-PWM

## What is Tiny Tapeout?

Tiny Tapeout is an educational project that aims to make it easier and cheaper than ever to get your digital and analog designs manufactured on a real chip.

## What is My Tiny Tapeout about?

My ASIC is a 3-channel PWM that feeds an RGB LED, driven by 3 potentiometers through an external ADC (MCP3008) using the SPI protocol.


## 2D view of my Design


![2D View](assets/2D%20Silicon.png)


## 3D view of my Design

![3D View](assets/3D%20Screenshort.png)



View the GDS visualizer [here](https://gds-viewer.tinytapeout.com/?pdk=gf180mcuD&model=https%3A%2F%2Fgusus169.github.io%2Fasic-rgb-pwm%2F%2Ftinytapeout.oas)




## About my Design

This is an 8-bit PWM controller design for a 1 MHz clock. Three potentiometers independently control the red, green, and blue brightness. The chip uses an external MCP3008 ADC to convert their analog voltages into 10-bit readings, which the chip receives over SPI.

The chip has three separate comparators for the R, G, B outputs, all running on a shared 8-bit counter. Each comparator compares the counter value against its channel’s brightness threshold, derived from the ADC reading, to generate PWM.  


## The experience





## Resources

- [FAQ](https://tinytapeout.com/faq/)
- [Digital design lessons](https://tinytapeout.com/digital_design/)
- [Learn how semiconductors work](https://tinytapeout.com/siliwiz/)
- [Join the community](https://tinytapeout.com/discord)
- [Build your design locally](https://www.tinytapeout.com/guides/local-hardening/)
