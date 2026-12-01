# SPDX-FileCopyrightText: © 2024 Tiny Tapeout
# SPDX-License-Identifier: Apache-2.0


import cocotb
from cocotb.clock import Clock
from cocotb.triggers import ClockCycles, Timer, with_timeout, FallingEdge

def output_bit(dut, bit_number):
    return (int(dut.uo_out.value) >> bit_number) & 1
async def adc_reply(dut, expected_channel, reading):
    while output_bit(dut, 3) == 1:
        await Timer(100, unit="ns")
       
    dut._log.info("ADC selected")
    clocks_seen = 0
    command = 0
    previous_sclk = output_bit(dut, 4)

    while output_bit(dut, 3) == 0:
        await Timer(100, unit="ns")
        current_sclk = output_bit(dut, 4)

        if previous_sclk == 0 and current_sclk == 1:
            clocks_seen += 1
            command = (command << 1) | output_bit(dut, 5)
        if previous_sclk == 1 and current_sclk == 0:
            if 14 <= clocks_seen <= 23:
                bit_number = 23 - clocks_seen
                dut.ui_in.value = (reading >> bit_number) & 1

        previous_sclk = current_sclk

    expected_command = 0x018000 | (expected_channel << 12)
    assert clocks_seen == 24, f"Expected 24 clocks, got {clocks_seen}"
    assert command == expected_command, f"Wrong ADC command: {command:06x}"

async def keep_replying(dut, readings):
    while True:
        await adc_reply(dut, 0, readings[0])
        await adc_reply(dut, 1, readings[1])
        await adc_reply(dut, 2, readings[2])

async def wait_for_new_transfer(dut):
    # Finish the current transfer and wait for the next one
    while output_bit(dut, 3) == 0:
        await Timer(100, unit="ns")

    while output_bit(dut, 3) == 1:
        await Timer(100, unit="ns")

@cocotb.test()
async def test_project(dut):
    dut._log.info("Start")

    # Set the clock period to 1 us (1 MHz)
    clock = Clock(dut.clk, 1, unit="us")
    cocotb.start_soon(clock.start())

    # Reset
    dut._log.info("Reset")
    dut.ena.value = 1
    dut.ui_in.value = 0
    dut.uio_in.value = 0
    dut.rst_n.value = 0
    await ClockCycles(dut.clk, 10)
    assert int(dut.uo_out.value) == 8
    assert int(dut.uio_out.value) == 0
    assert int(dut.uio_oe.value) == 0  
    dut.rst_n.value = 1

    await with_timeout(adc_reply(dut, 0, 0), 300, "us")
    await with_timeout(adc_reply(dut, 1, 512), 300, "us")
    await with_timeout(adc_reply(dut, 2, 1023), 300, "us")

    readings = [0, 512, 1023]
    adc_task = cocotb.start_soon(keep_replying(dut, readings))
    await ClockCycles(dut.clk, 2)

    red_on = 0
    green_on = 0
    blue_on = 0

    for sample in range(256):
        await FallingEdge(dut.clk)
        await Timer(10, unit="ns")
        red_on += output_bit(dut, 0)
        green_on += output_bit(dut, 1)
        blue_on += output_bit(dut, 2)

    assert red_on == 0, f"Red ON count: {red_on}"
    assert green_on == 128, f"Green ON count: {green_on}"
    assert blue_on == 256, f"Blue ON count: {blue_on}"

    
    # Check another set of readings.
    readings[0] = 4
    readings[1] = 256
    readings[2] = 768

    await ClockCycles(dut.clk, 1300)

    red_on = 0
    green_on = 0
    blue_on = 0

    for sample in range(256):
        await FallingEdge(dut.clk)
        await Timer(10, unit="ns")
        red_on += output_bit(dut, 0)
        green_on += output_bit(dut, 1)
        blue_on += output_bit(dut, 2)

    assert red_on == 1, f"Red ON count: {red_on}"
    assert green_on == 64, f"Green ON count: {green_on}"
    assert blue_on == 192, f"Blue ON count: {blue_on}"

    # Changes the ADC readings while the controller is running
    readings[0] = 3
    readings[1] = 1022
    readings[2] = 1023

    # Allowing the time for all three channels to receive the new readings
    await ClockCycles(dut.clk, 1300)

    red_on = 0
    green_on = 0
    blue_on = 0

    for sample in range(256):
        await FallingEdge(dut.clk)
        await Timer(10, unit="ns")
        red_on += output_bit(dut, 0)
        green_on += output_bit(dut, 1)
        blue_on += output_bit(dut, 2)

    assert red_on == 0, f"Red ON count: {red_on}"
    assert green_on == 255, f"Green ON count: {green_on}"
    assert blue_on == 256, f"Blue ON count: {blue_on}"

    await ClockCycles(dut.clk, 1024)


    # Reset during an SPI transfer 
    await with_timeout(wait_for_new_transfer(dut), 300, "us")
    await Timer(40, unit="us")
    assert output_bit(dut, 3) == 0

    # Stop the fake ADC before interrupting its transfer
    adc_task.cancel()

    await FallingEdge(dut.clk)
    dut.rst_n.value = 0
    dut.ui_in.value = 0

    await ClockCycles(dut.clk, 10)
    await Timer(10, unit="ns")

    assert int(dut.uo_out.value) == 8
    assert int(dut.uio_out.value) == 0
    assert int(dut.uio_oe.value) == 0

    # Release reset and check that requests restart at channel 0
    readings[0] = 1023
    readings[1] = 0
    readings[2] = 512

    await FallingEdge(dut.clk)
    dut.rst_n.value = 1

    await with_timeout(adc_reply(dut, 0, readings[0]), 300, "us")
    await with_timeout(adc_reply(dut, 1, readings[1]), 300, "us")
    await with_timeout(adc_reply(dut, 2, readings[2]), 300, "us")

    adc_task = cocotb.start_soon(keep_replying(dut, readings))
    await ClockCycles(dut.clk, 2)

    red_on = 0
    green_on = 0
    blue_on = 0

    for sample in range(256):
        await FallingEdge(dut.clk)
        await Timer(10, unit="ns")
        red_on += output_bit(dut, 0)
        green_on += output_bit(dut, 1)
        blue_on += output_bit(dut, 2)

    assert red_on == 256, f"Red ON count: {red_on}"
    assert green_on == 0, f"Green ON count: {green_on}"
    assert blue_on == 128, f"Blue ON count: {blue_on}"

    adc_task.cancel()

    await ClockCycles(dut.clk, 2)
    clock.stop()
    await Timer(1, unit="ns")