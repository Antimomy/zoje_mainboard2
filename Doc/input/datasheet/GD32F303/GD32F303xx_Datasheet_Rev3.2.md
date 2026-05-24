# GigaDevice Semiconductor Inc.

# GD32F303xx

# Arm® Cortex®-M4 32-bit MCU

Datasheet 

Revision 3.1 

(Oct. 2024) 

# Table of Contents

# Table of Contents .....

# List of Figures ......

# List of Tables ......

# 1. General description .......

# 2. Device overview... 8

2.1. Device information .. 8 

2.2. Block diagram..... .11 

2.3. Pinouts and pin assignment ...... 12 

2.4. Memory map ........ . 16 

2.5. Clock tree .... . 20 

2.6. Pin definitions ...... .. 21 

2.6.1. GD32F303Zx LQFP144 pin definitions.. . 21 

2.6.2. GD32F303Vx LQFP100 pin definitions . . 30 

2.6.3. GD32F303Rx LQFP64 pin definitions . . 37 

2.6.4. GD32F303Cx LQFP48/QFN48 pin definitions... .. 41 

# 3. Functional description ...... . 44

3.1. Arm® Cortex®-M4 core... 44 

3.2. On-chip memory ........ . 44 

3.3. Clock, reset and supply management..... 45 

3.4. Boot modes.. . 45 

3.5. Power saving modes. .. 46 

3.6. Analog to digital converter (ADC)..... .... 46 

3.7. Digital to analog converter (DAC)... . 47 

3.8. DMA .. 47 

3.9. General-purpose inputs/outputs (GPIOs) ........... .... 47 

3.10. Timers and PWM generation .... 48 

3.11. Real time clock (RTC)... . 49 

3.12. Inter-integrated circuit (I2C) ........ ..... 49 

3.13. Serial peripheral interface (SPI) ... . 50 

3.14. Universal synchronous asynchronous receiver transmitter (USART) ... .... 50 

3.15. Inter-IC sound (I2S) ..... .. 50 

3.16. Universal serial bus full-speed device interface (USBD) ......... . 51 

3.17. Controller area network (CAN) ...... . 51 

3.18. Secure digital input and output card interface (SDIO) .......... . 51 

3.19. External memory controller (EXMC) ........ ... 51 

3.20. Debug mode... . 52 

3.21. Package and operation temperature ...... . 52 

# 4. Electrical characteristics ..... . 53

4.1. Absolute maximum ratings ...... .. 53 

4.2. Operating conditions characteristics.. . 54 

4.3. Power consumption ..... 55 

4.4. EMC characteristics ... 61 

4.5. Power supply supervisor characteristics .. 62 

4.6. Electrical sensitivity ..... 62 

4.7. External clock characteristics.. 63 

4.8. Internal clock characteristics... . 65 

4.9. PLL characteristics ... .. 67 

4.10. Memory characteristics ... 67 

4.11. NRST pin characteristics ... . 68 

4.12. GPIO characteristics ... . 68 

4.13. ADC characteristics ..... . 71 

4.14. Temperature sensor characteristics ........ 72 

4.15. DAC characteristics .. . 73 

4.16. I2C characteristics.. . 74 

4.17. SPI characteristics ... . 75 

4.18. I2S characteristics. . 77 

4.19. USART characteristics....... . 79 

4.20. SDIO characteristics ... 79 

4.21. CAN characteristics .. . 79 

4.22. USBD characteristics ... 80 

4.23. EXMC characteristics... .. 81 

4.24. TIMER characteristics .. .. 85 

4.25. WDGT characteristics .. .. 85 

4.26. Parameter conditions... .. 85 

# 5. Package information ....... .. 86

5.1. LQFP144 package outline dimensions ....... ..... 86 

5.2. LQFP100 package outline dimensions ... .. 88 

5.3. LQFP64 package outline dimensions .. .. 90 

5.4. LQFP48 package outline dimensions .... . 92 

5.5. QFN48 package outline dimensions .... .. 94 

5.6. Thermal characteristics ... .. 96 

# 6. Ordering information..... .. 98

# 7. Revision history..... .. 100

# List of Figures

Figure 2-1. GD32F303xx block diagram.. 11 

Figure 2-2. GD32F303Zx LQFP144 pinouts............ ... 12 

Figure 2-3. GD32F303Vx LQFP100 pinouts.. 13 

Figure 2-4. GD32F303Rx LQFP64 pinouts.. 14 

Figure 2-5. GD32F303Cx LQFP48 pinouts.. 14 

Figure 2-6. GD32F303Cx QFN48 pinouts... 15 

Figure 2-7. GD32F303xx clock tree .. .20 

Figure 4-1. Recommended power supply decoupling capacitors(1)(2).. .54 

Figure 4-2. Typical supply current consumption in Run mode ............. .... 60 

Figure 4-3. Typical supply current consumption in Sleep mode . ..60 

Figure 4-4. Recommended external NRST pin circuit(1). .68 

Figure 4-5. I2C bus timing diagram... .75 

Figure 4-6. SPI timing diagram - master mode .......... ..... 76 

Figure 4-7. SPI timing diagram - slave mode . .76 

Figure 4-8. I2S timing diagram - master mode.. .78 

Figure 4-9. I2S timing diagram - slave mode... .78 

Figure 4-10. USBD timings: definition of data signal rise and fall time... ..80 

Figure 5-1. LQFP144 package outline . .86 

Figure 5-2. LQFP144 recommended footprint.. .87 

Figure 5-3. LQFP100 package outline ........... ..... 88 

Figure 5-4. LQFP100 recommended footprint............ ..... 89 

Figure 5-5. LQFP64 package outline .. .90 

Figure 5-6. LQFP64 recommended footprint.. .91 

Figure 5-7. LQFP48 package outline .............. .... 92 

Figure 5-8. LQFP48 recommended footprint... .93 

Figure 5-9. QFN48 package outline.. .94 

Figure 5-10. QFN48 recommended footprint.. .95 

# List of Tables

Table 2-1. GD32F303xx devices features and peripheral list . 8 

Table 2-2. GD32F303xx devices features and peripheral list (Cont.) ................ ...... 9 

Table 2-3. GD32F303xx memory map... . 16 

Table 2-4. GD32F303Zx LQFP144 pin definitions.. 21 

Table 2-5. GD32F303Vx LQFP100 pin definitions... .30 

Table 2-6. GD32F303Rx LQFP64 pin definitions... .37 

Table 2-7. GD32F303Cx LQFP48/QFN48 pin definitions... .41 

Table 4-1. Absolute maximum ratings (1) (4) .. .53 

Table 4-2. DC operating conditions .. .. 54 

Table 4-3. Clock frequency(1) . .54 

Table 4-4. Operating conditions at Power up/ Power down(1) . ..54 

Table 4-5. Start-up timings of Operating conditions(1)(2)(3).. .55 

Table 4-6. Power saving mode wakeup timings characteristics(1)(2).. .. 55 

Table 4-7. Power consumption characteristics(2)(3)(4)(5)(6).. .. 55 

Table 4-8. EMS characteristics(1) . .61 

Table 4-9. EMI characteristics(1) . .61 

Table 4-10. Power supply supervisor characteristics. ..62 

Table 4-11. ESD characteristics(1).. ..63 

Table 4-12. Static latch-up characteristics(1).. .63 

Table 4-13. High speed external clock (HXTAL) generated from a crystal/ceramic characteristics..63 

Table 4-14. High speed external clock characteristics (HXTAL in bypass mode) .................................. 63 

Table 4-15. Low speed external clock (LXTAL) generated from a crystal/ceramic characteristics ...64 

Table 4-16. Low speed external user clock characteristics (LXTAL in bypass mode)... ... 65 

Table 4-17. High speed internal clock (IRC8M) characteristics.. . 65 

Table 4-18. Low speed internal clock (IRC40K) characteristics .. .. 66 

Table 4-19. High speed internal clock (IRC48M) characteristics.. ... 66 

Table 4-20. PLL characteristics.. .67 

Table 4-21. Flash memory characteristics(1).. .67 

Table 4-22. NRST pin characteristics .. .. 68 

Table 4-23. I/O port DC characteristics(1)(3). ..68 

Table 4-24. I/O port AC characteristics(1)(2)(4)(5) . ..70 

Table 4-25. ADC characteristics .. .71 

Table 4-26. ADC RAIN max for fADC = 40 MHz . .71 

Table 4-27. ADC dynamic accuracy at $\mathbf { \mathit { f } } _ { A D C } = 1 4 \mathbf { \mathit { M H z } } ^ { ( 1 ) }$ . .72 

Table 4-28. ADC dynamic accuracy at $\mathbf { \mathit { f } } _ { A D C } = 4 0 \mathbf { \mathit { M H z } } ^ { ( 1 ) }$ . .72 

Table 4-29. ADC static accuracy at $\mathbf { \mathit { f } } _ { A D C } = 1 4 \mathbf { \mathit { M H z } } ^ { ( 1 ) }$ .. .72 

Table 4-30. Temperature sensor characteristics(1).. .72 

Table 4-31. DAC characteristics .. ..73 

Table 4-32. I2C characteristics(1)(2). ..74 

Table 4-33. Standard SPI characteristics(1) . ..75 

Table 4-34. I2S characteristics(1)(2).. . 77 

Table 4-35. USART characteristics(1) .. .79 

Table 4-36. SDIO characteristics(1)(2) . ... 79 

Table 4-37. USBD start up time. .. 80 

Table 4-38. USBD DC electrical characteristics.. ..80 

Table 4-39. USBD full speed-electrical characteristics(1) . ..80 

Table 4-40. Asynchronous non-multiplexed SRAM/PSRAM/NOR read timings(1)(2)(3) . .. 81 

Table 4-41. Asynchronous non-multiplexed SRAM/PSRAM/NOR write timings(1)(2)(3) . ... 81 

Table 4-42. Asynchronous multiplexed PSRAM/NOR read timings(1)(2)(3).. .. 82 

Table 4-43. Asynchronous multiplexed PSRAM/NOR write timings(1)(2)(3).. ..82 

Table 4-44. Synchronous multiplexed PSRAM/NOR read timings(1)(2)(3) . ..83 

Table 4-45. Synchronous multiplexed PSRAM write timings(1)(2)(3) .. ... 83 

Table 4-46. Synchronous non-multiplexed PSRAM/NOR read timings(1)(2)(3).. ... 84 

Table 4-47. Synchronous non-multiplexed PSRAM write timings(1)(2)(3).. .. 84 

Table 4-48. TIMER characteristics(1).. ..85 

Table 4-49. FWDGT min/max timeout period at 40 kHz (IRC40K)(1) . ..85 

Table 4-50. WWDGT min-max timeout value at 60 MHz (fPCLK1)(1) . .85 

Table 5-1. LQFP144 package dimensions .. .86 

Table 5-2. LQFP100 package dimensions . .. 88 

Table 5-3. LQFP64 package dimensions . .90 

Table 5-4. LQFP48 package dimensions . .92 

Table 5-5. QFN48 package dimensions .. .94 

Table 5-6. Package thermal characteristics(1).. .96 

Table 6-1. Part ordering code for GD32F303xx devices ... .98 

Table 7-1. Revision history... .100 

# 1. General description

The GD32F303xx device belongs to the mainstream line of GD32 MCU Family. It is a new 32-bit general-purpose microcontroller based on the Arm® Cortex®-M4 RISC core with best cost-performance ratio in terms of enhanced processing capacity, reduced power consumption and peripheral set. The Cortex®-M4 core features implements a full set of DSP instructions to address digital signal control markets that demand an efficient, easy-to-use blend of control and signal processing capabilities. It also provides a Memory Protection Unit (MPU) and powerful trace technology for enhanced application security and advanced debug support. 

The GD32F303xx device incorporates the Arm® Cortex®-M4 32-bit processor core operating at 120 MHz frequency with Flash accesses zero wait states to obtain maximum efficiency. It provides up to 3072 KB on-chip Flash memory and 96 KB SRAM memory. An extensive range of enhanced I/Os and peripherals connected to two APB buses. The devices offer up to three 12-bit 2.6 MSPS ADCs, one 12-bit DAC, up to ten general 16-bit timers, two 16-bit PWM advanced timers, and two 16-bit basic timers, as well as standard and advanced communication interfaces: up to three SPIs, two I2Cs, three USARTs and two UARTs, two I2Ss, a USBD, a CAN and a SDIO. 

The device operates from a 2.6 to 3.6 V power supply and available in $\scriptscriptstyle - 4 0 ^ { \circ } \mathsf { C }$ to $+ 8 5 ^ { \circ } \mathsf { C }$ temperature range for grade 6 devices, $\scriptscriptstyle - 4 0 ^ { \circ } \mathsf { C }$ to $+ 1 0 5 ^ { \circ } \mathrm { C }$ temperature range for for grade 7 devices and $\mathsf { - } 2 0 \textdegree$ to $+ 8 5 ^ { \circ } \mathsf { C }$ temperature range for for grade 5 devices. Several power saving modes provide the flexibility for maximum optimization between wakeup latency and power consumption, an especially important consideration in low power applications. 

The above features make GD32F303xx devices suitable for a wide range of interconnection and advanced applications, especially in areas such as industrial control, motor drives, consumer and handheld equipment, human machine interface, security and alarm systems, POS, automotive navigation, IoT and so on. 

![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/7eb7170de939adba456964aea665dca35f1852c34525be10e999f3cf7b3924f3.jpg)


# 2. Device overview

# 2.1. Device information


Table 2-1. GD32F303xx devices features and peripheral list


<table><tr><td colspan="2" rowspan="2">Part Number</td><td colspan="9">GD32F303xx</td></tr><tr><td>CCTx</td><td>CCUX</td><td>CE</td><td>CG</td><td>RC</td><td>RE</td><td>RG</td><td>RI</td><td>RK</td></tr><tr><td rowspan="3">Flash</td><td>Code area (KB)</td><td>256</td><td>256</td><td>256</td><td>256</td><td>256</td><td>256</td><td>256</td><td>256</td><td>256</td></tr><tr><td>Data area (KB)</td><td>0</td><td>0</td><td>256</td><td>768</td><td>0</td><td>256</td><td>768</td><td>1792</td><td>2816</td></tr><tr><td>Total (KB)</td><td>256</td><td>256</td><td>512</td><td>1024</td><td>256</td><td>512</td><td>1024</td><td>2048</td><td>3072</td></tr><tr><td colspan="2">SRAM (KB)</td><td>48</td><td>48</td><td>64</td><td>96</td><td>48</td><td>64</td><td>96</td><td>96</td><td>96</td></tr><tr><td rowspan="6">Timers</td><td>General timer(16-bit)</td><td>4(1-4)</td><td>4(1-4)</td><td>4(1-4)</td><td>10(1-4,8-13)</td><td>4(1-4)</td><td>4(1-4)</td><td>10(1-4,8-13)</td><td>10(1-4,8-13)</td><td>10(1-4,8-13)</td></tr><tr><td>Advanced timer(16-bit)</td><td>1(0)</td><td>1(0)</td><td>1(0)</td><td>1(0)</td><td>2(0,7)</td><td>2(0,7)</td><td>2(0,7)</td><td>2(0,7)</td><td>2(0,7)</td></tr><tr><td>Basic timer(16-bit)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td></tr><tr><td>SysTick</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td></tr><tr><td>Watchdog</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td></tr><tr><td>RTC</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td></tr><tr><td rowspan="7">Connectivity</td><td>USART</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td></tr><tr><td>UART</td><td>0</td><td>0</td><td>0</td><td>0</td><td>2(3-4)</td><td>2(3-4)</td><td>2(3-4)</td><td>2(3-4)</td><td>2(3-4)</td></tr><tr><td>I2C</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td></tr><tr><td>SPI/I2S</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td></tr><tr><td>SDIO</td><td>0</td><td>0</td><td>0</td><td>0</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td></tr><tr><td>CAN</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td></tr><tr><td>USBD</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td></tr><tr><td colspan="2">GPIO</td><td>37</td><td>37</td><td>37</td><td>37</td><td>51</td><td>51</td><td>51</td><td>51</td><td>51</td></tr><tr><td colspan="2">EXMC</td><td>0</td><td>0</td><td>0</td><td>0</td><td>0</td><td>0</td><td>0</td><td>0</td><td>0</td></tr><tr><td colspan="2">EXTI</td><td>16</td><td>16</td><td>16</td><td>16</td><td>16</td><td>16</td><td>16</td><td>16</td><td>16</td></tr><tr><td colspan="2">ADC Unit (CHs)</td><td>3(10)</td><td>3(10)</td><td>3(10)</td><td>3(10)</td><td>3(16)</td><td>3(16)</td><td>3(16)</td><td>3(16)</td><td>3(16)</td></tr><tr><td rowspan="2">DAC</td><td>Units</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td></tr><tr><td>Channels</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td></tr><tr><td colspan="2">Package</td><td>LQFP48</td><td>QFN48</td><td colspan="2">LQFP48</td><td colspan="5">LQFP64</td></tr></table>


Table 2-2. GD32F303xx devices features and peripheral list (Cont.)


<table><tr><td colspan="2" rowspan="2">Part Number</td><td colspan="10">GD32F303xx</td></tr><tr><td>VC</td><td>VE</td><td>VG</td><td>VI</td><td>VK</td><td>ZC</td><td>ZE</td><td>ZG</td><td>ZI</td><td>ZK</td></tr><tr><td rowspan="3">Flash</td><td>Code area (KB)</td><td>256</td><td>256</td><td>256</td><td>256</td><td>256</td><td>256</td><td>256</td><td>256</td><td>256</td><td>256</td></tr><tr><td>Data area (KB)</td><td>0</td><td>256</td><td>768</td><td>1792</td><td>2816</td><td>0</td><td>256</td><td>768</td><td>1792</td><td>2816</td></tr><tr><td>Total (KB)</td><td>256</td><td>512</td><td>1024</td><td>2048</td><td>3072</td><td>256</td><td>512</td><td>1024</td><td>2048</td><td>3072</td></tr><tr><td colspan="2">SRAM (KB)</td><td>48</td><td>64</td><td>96</td><td>96</td><td>96</td><td>48</td><td>64</td><td>96</td><td>96</td><td>96</td></tr><tr><td rowspan="6">Timers</td><td>General timer(16-bit)</td><td>4(1-4)</td><td>4(1-4)</td><td>10(1-4,8-13)</td><td>10(1-4,8-13)</td><td>10(1-4,8-13)</td><td>4(1-4)</td><td>4(1-4)</td><td>10(1-4,8-13)</td><td>10(1-4,8-13)</td><td>10(1-4,8-13)</td></tr><tr><td>Advanced timer(16-bit)</td><td>2(0,7)</td><td>2(0,7)</td><td>2(0,7)</td><td>2(0,7)</td><td>2(0,7)</td><td>2(0,7)</td><td>2(0,7)</td><td>2(0,7)</td><td>2(0,7)</td><td>2(0,7)</td></tr><tr><td>Basic timer(16-bit)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td><td>2(5-6)</td></tr><tr><td>SysTick</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td></tr><tr><td>Watchdog</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td></tr><tr><td>RTC</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td></tr><tr><td rowspan="7">Connectivity</td><td>USART</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td><td>3(0-2)</td></tr><tr><td>UART</td><td>2(3-4)</td><td>2(3-4)</td><td>2(3-4)</td><td>2(3-4)</td><td>2(3-4)</td><td>2(3-4)</td><td>2(3-4)</td><td>2(3-4)</td><td>2(3-4)</td><td>2(3-4)</td></tr><tr><td>I2C</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td></tr><tr><td>SPI/I2S</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td><td>3/2(0-2)/(1-2)</td></tr><tr><td>SDIO</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td></tr><tr><td>CAN</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td></tr><tr><td>USBD</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td></tr><tr><td colspan="2">GPIO</td><td>80</td><td>80</td><td>80</td><td>80</td><td>80</td><td>112</td><td>112</td><td>112</td><td>112</td><td>112</td></tr><tr><td colspan="2">EXMC</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td></tr><tr><td colspan="2">EXTI</td><td>16</td><td>16</td><td>16</td><td>16</td><td>16</td><td>16</td><td>16</td><td>16</td><td>16</td><td>16</td></tr><tr><td colspan="2">ADC Unit (CHs)</td><td>3(16)</td><td>3(16)</td><td>3(16)</td><td>3(16)</td><td>3(16)</td><td>3(21)</td><td>3(21)</td><td>3(21)</td><td>3(21)</td><td>3(21)</td></tr><tr><td rowspan="2">DAC</td><td>Units</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td><td>1</td></tr><tr><td>Channels</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td><td>2</td></tr><tr><td colspan="2">Package</td><td colspan="5">LQFP100</td><td colspan="5">LQFP144</td></tr></table>

# 2.2. Block diagram


Figure 2-1. GD32F303xx block diagram


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/271c79d350f60b88f2119b2b86608d66541e2f4f4ec042404af21ed47088788f.jpg)


# 2.3. Pinouts and pin assignment


Figure 2-2. GD32F303Zx LQFP144 pinouts


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/564bd320a685def6910292b19a135a188304edb9e7e65226675e2f6ebd9e4f2f.jpg)



Figure 2-3. GD32F303Vx LQFP100 pinouts


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/79acaa60236a8aa0edd97f8a1e9c987a1da0324cb7864f458856bbf7e8b8de61.jpg)



Figure 2-4. GD32F303Rx LQFP64 pinouts


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/f8a8c80e966c136f14027663064597cf260ced02cd8d2cabef6a2f019b8e6943.jpg)



Figure 2-5. GD32F303Cx LQFP48 pinouts


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/621a2bad807d895031b551d6b1c819689825895514bf80b194f063ca31ca05be.jpg)



Figure 2-6. GD32F303Cx QFN48 pinouts


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/c1d1087e67103c15b5aa140d8329b92c6446f1086504c10a389bd8d7e7d5fd21.jpg)


# 2.4. Memory map


Table 2-3. GD32F303xx memory map


<table><tr><td>Pre-defined Regions</td><td>Bus</td><td>Address</td><td>Peripherals</td></tr><tr><td>External device</td><td rowspan="4">AHB3</td><td>0xA000 0000 - 0xA000 0FFF</td><td>EXMC - SWREG</td></tr><tr><td rowspan="3">External RAM</td><td>0x9000 0000 - 0x9FFF FFFF</td><td>EXMC - PC CARD</td></tr><tr><td>0x7000 0000 - 0x8FFF FFFF</td><td>EXMC - NAND</td></tr><tr><td>0x6000 0000 - 0x6FFF FFFF</td><td>EXMC - NOR/PSRAM/SRAM</td></tr><tr><td rowspan="33">Peripheral</td><td rowspan="30">AHB1</td><td>0x5000 0000 - 0x5003 FFFF</td><td>Reserved</td></tr><tr><td>0x4008 0000 - 0x4FFF FFFF</td><td>Reserved</td></tr><tr><td>0x4004 0000 - 0x4007 FFFF</td><td>Reserved</td></tr><tr><td>0x4002 BC00 - 0x4003 FFFF</td><td>Reserved</td></tr><tr><td>0x4002 B000 - 0x4002 BBFF</td><td>Reserved</td></tr><tr><td>0x4002 A000 - 0x4002 AFFF</td><td>Reserved</td></tr><tr><td>0x4002 8000 - 0x4002 9FFF</td><td>Reserved</td></tr><tr><td>0x4002 6800 - 0x4002 7FFF</td><td>Reserved</td></tr><tr><td>0x4002 6400 - 0x4002 67FF</td><td>Reserved</td></tr><tr><td>0x4002 6000 - 0x4002 63FF</td><td>Reserved</td></tr><tr><td>0x4002 5000 - 0x4002 5FFF</td><td>Reserved</td></tr><tr><td>0x4002 4000 - 0x4002 4FFF</td><td>Reserved</td></tr><tr><td>0x4002 3C00 - 0x4002 3FFF</td><td>Reserved</td></tr><tr><td>0x4002 3800 - 0x4002 3BFF</td><td>Reserved</td></tr><tr><td>0x4002 3400 - 0x4002 37FF</td><td>Reserved</td></tr><tr><td>0x4002 3000 - 0x4002 33FF</td><td>CRC</td></tr><tr><td>0x4002 2C00 - 0x4002 2FFF</td><td>Reserved</td></tr><tr><td>0x4002 2800 - 0x4002 2BFF</td><td>Reserved</td></tr><tr><td>0x4002 2400 - 0x4002 27FF</td><td>Reserved</td></tr><tr><td>0x4002 2000 - 0x4002 23FF</td><td>FMC</td></tr><tr><td>0x4002 1C00 - 0x4002 1FFF</td><td>Reserved</td></tr><tr><td>0x4002 1800 - 0x4002 1BFF</td><td>Reserved</td></tr><tr><td>0x4002 1400 - 0x4002 17FF</td><td>Reserved</td></tr><tr><td>0x4002 1000 - 0x4002 13FF</td><td>RCU</td></tr><tr><td>0x4002 0C00 - 0x4002 0FFF</td><td>Reserved</td></tr><tr><td>0x4002 0800 - 0x4002 0BFF</td><td>Reserved</td></tr><tr><td>0x4002 0400 - 0x4002 07FF</td><td>DMA1</td></tr><tr><td>0x4002 0000 - 0x4002 03FF</td><td>DMA0</td></tr><tr><td>0x4001 8400 - 0x4001 FFFF</td><td>Reserved</td></tr><tr><td>0x4001 8000 - 0x4001 83FF</td><td>SDIO</td></tr><tr><td rowspan="3">APB2</td><td>0x4001 7C00 - 0x4001 7FFF</td><td>Reserved</td></tr><tr><td>0x4001 7800 - 0x4001 7BFF</td><td>Reserved</td></tr><tr><td>0x4001 7400 - 0x4001 77FF</td><td>Reserved</td></tr><tr><td rowspan="39"></td><td rowspan="27"></td><td>0x4001 7000 - 0x4001 73FF</td><td>Reserved</td></tr><tr><td>0x4001 6C00 - 0x4001 6FFF</td><td>Reserved</td></tr><tr><td>0x4001 6800 - 0x4001 6BFF</td><td>Reserved</td></tr><tr><td>0x4001 5C00 - 0x4001 67FF</td><td>Reserved</td></tr><tr><td>0x4001 5800 - 0x4001 5BFF</td><td>Reserved</td></tr><tr><td>0x4001 5400 - 0x4001 57FF</td><td>TIMER10</td></tr><tr><td>0x4001 5000 - 0x4001 53FF</td><td>TIMER9</td></tr><tr><td>0x4001 4C00 - 0x4001 4FFF</td><td>TIMER8</td></tr><tr><td>0x4001 4800 - 0x4001 4BFF</td><td>Reserved</td></tr><tr><td>0x4001 4400 - 0x4001 47FF</td><td>Reserved</td></tr><tr><td>0x4001 4000 - 0x4001 43FF</td><td>Reserved</td></tr><tr><td>0x4001 3C00 - 0x4001 3FFF</td><td>ADC2</td></tr><tr><td>0x4001 3800 - 0x4001 3BFF</td><td>USART0</td></tr><tr><td>0x4001 3400 - 0x4001 37FF</td><td>TIMER7</td></tr><tr><td>0x4001 3000 - 0x4001 33FF</td><td>SPI0</td></tr><tr><td>0x4001 2C00 - 0x4001 2FFF</td><td>TIMER0</td></tr><tr><td>0x4001 2800 - 0x4001 2BFF</td><td>ADC1</td></tr><tr><td>0x4001 2400 - 0x4001 27FF</td><td>ADC0</td></tr><tr><td>0x4001 2000 - 0x4001 23FF</td><td>GPIOG</td></tr><tr><td>0x4001 1C00 - 0x4001 1FFF</td><td>GPIOF</td></tr><tr><td>0x4001 1800 - 0x4001 1BFF</td><td>GPIOE</td></tr><tr><td>0x4001 1400 - 0x4001 17FF</td><td>GPIOD</td></tr><tr><td>0x4001 1000 - 0x4001 13FF</td><td>GPIOC</td></tr><tr><td>0x4001 0C00 - 0x4001 0FFF</td><td>GPIOB</td></tr><tr><td>0x4001 0800 - 0x4001 0BFF</td><td>GPIOA</td></tr><tr><td>0x4001 0400 - 0x4001 07FF</td><td>EXTI</td></tr><tr><td>0x4001 0000 - 0x4001 03FF</td><td>AFIO</td></tr><tr><td rowspan="12">APB1</td><td>0x4000 CC00 - 0x4000 FFFF</td><td>Reserved</td></tr><tr><td>0x4000 C800 - 0x4000 CBFF</td><td>CTC</td></tr><tr><td>0x4000 C400 - 0x4000 C7FF</td><td>Reserved</td></tr><tr><td>0x4000 C000 - 0x4000 C3FF</td><td>Reserved</td></tr><tr><td>0x4000 8000 - 0x4000 BFFF</td><td>Reserved</td></tr><tr><td>0x4000 7C00 - 0x4000 7FFF</td><td>Reserved</td></tr><tr><td>0x4000 7800 - 0x4000 7BFF</td><td>Reserved</td></tr><tr><td>0x4000 7400 - 0x4000 77FF</td><td>DAC0</td></tr><tr><td>0x4000 7000 - 0x4000 73FF</td><td>PMU</td></tr><tr><td>0x4000 6C00 - 0x4000 6FFF</td><td>BKP</td></tr><tr><td>0x4000 6800 - 0x4000 6BFF</td><td>Reserved</td></tr><tr><td>0x4000 6400 - 0x4000 67FF</td><td>CAN0</td></tr><tr><td rowspan="25"></td><td rowspan="25"></td><td>0x4000 6000 - 0x4000 63FF</td><td>Shared USBD/CAN SRAM 512 bytes</td></tr><tr><td>0x4000 5C00 - 0x4000 5FFF</td><td>USBD</td></tr><tr><td>0x4000 5800 - 0x4000 5BFF</td><td>I2C1</td></tr><tr><td>0x4000 5400 - 0x4000 57FF</td><td>I2C0</td></tr><tr><td>0x4000 5000 - 0x4000 53FF</td><td>UART4</td></tr><tr><td>0x4000 4C00 - 0x4000 4FFF</td><td>UART3</td></tr><tr><td>0x4000 4800 - 0x4000 4BFF</td><td>USART2</td></tr><tr><td>0x4000 4400 - 0x4000 47FF</td><td>USART1</td></tr><tr><td>0x4000 4000 - 0x4000 43FF</td><td>Reserved</td></tr><tr><td>0x4000 3C00 - 0x4000 3FFF</td><td>SPI2/I2S2</td></tr><tr><td>0x4000 3800 - 0x4000 3BFF</td><td>SPI1/I2S1</td></tr><tr><td>0x4000 3400 - 0x4000 37FF</td><td>Reserved</td></tr><tr><td>0x4000 3000 - 0x4000 33FF</td><td>FWDGT</td></tr><tr><td>0x4000 2C00 - 0x4000 2FFF</td><td>WWDGT</td></tr><tr><td>0x4000 2800 - 0x4000 2BFF</td><td>RTC</td></tr><tr><td>0x4000 2400 - 0x4000 27FF</td><td>Reserved</td></tr><tr><td>0x4000 2000 - 0x4000 23FF</td><td>TIMER13</td></tr><tr><td>0x4000 1C00 - 0x4000 1FFF</td><td>TIMER12</td></tr><tr><td>0x4000 1800 - 0x4000 1BFF</td><td>TIMER11</td></tr><tr><td>0x4000 1400 - 0x4000 17FF</td><td>TIMER6</td></tr><tr><td>0x4000 1000 - 0x4000 13FF</td><td>TIMER5</td></tr><tr><td>0x4000 0C00 - 0x4000 0FFF</td><td>TIMER4</td></tr><tr><td>0x4000 0800 - 0x4000 0BFF</td><td>TIMER3</td></tr><tr><td>0x4000 0400 - 0x4000 07FF</td><td>TIMER2</td></tr><tr><td>0x4000 0000 - 0x4000 03FF</td><td>TIMER1</td></tr><tr><td rowspan="5">SRAM</td><td rowspan="5">AHB</td><td>0x2007 0000 - 0x3FFF FFFF</td><td>Reserved</td></tr><tr><td>0x2006 0000 - 0x2006 FFFF</td><td>Reserved</td></tr><tr><td>0x2003 0000 - 0x2005 FFFF</td><td>Reserved</td></tr><tr><td>0x2001 8000 - 0x2002 FFFF</td><td>Reserved</td></tr><tr><td>0x2000 0000 - 0x2001 7FFF</td><td>SRAM</td></tr><tr><td rowspan="9">Code</td><td rowspan="9">AHB</td><td>0x1FFF F810 - 0x1FFF FFFF</td><td>Reserved</td></tr><tr><td>0x1FFF F800 - 0x1FFF F80F</td><td>Option Bytes</td></tr><tr><td>0x1FFF F000 - 0x1FFF F7FF</td><td rowspan="4">Boot loader</td></tr><tr><td>0x1FFF C010 - 0x1FFF EFFF</td></tr><tr><td>0x1FFF C000 - 0x1FFF C00F</td></tr><tr><td>0x1FFF B000 - 0x1FFF BFFF</td></tr><tr><td>0x1FFF 7A10 - 0x1FFF AFFF</td><td>Reserved</td></tr><tr><td>0x1FFF 7800 - 0x1FFF 7A0F</td><td>Reserved</td></tr><tr><td>0x1FFF 0000 - 0x1FFF 77FF</td><td>Reserved</td></tr><tr><td></td><td></td><td>0x1FFE C010 - 0x1FFE FFFF</td><td>Reserved</td></tr><tr><td></td><td></td><td>0x1FFE C000 - 0x1FFE C00F</td><td>Reserved</td></tr><tr><td></td><td></td><td>0x1001 0000 - 0x1FFE BFFF</td><td>Reserved</td></tr><tr><td></td><td></td><td>0x1000 0000 - 0x1000 FFFF</td><td>Reserved</td></tr><tr><td></td><td></td><td>0x083C 0000 - 0x0FFF FFFF</td><td>Reserved</td></tr><tr><td></td><td></td><td>0x0830 0000 - 0x083B FFFF</td><td>Reserved</td></tr><tr><td></td><td></td><td>0x0800 0000 - 0x082F FFFF</td><td>Main Flash</td></tr><tr><td></td><td></td><td>0x0030 0000 - 0x07FF FFFF</td><td>Reserved</td></tr><tr><td></td><td></td><td>0x0010 0000 - 0x002F FFFF</td><td rowspan="3">Aliased to Main Flash or Boot loader</td></tr><tr><td></td><td></td><td>0x0002 0000 - 0x000F FFFF</td></tr><tr><td></td><td></td><td>0x0000 0000 - 0x0001 FFFF</td></tr></table>

# 2.5. Clock tree


Figure 2-7. GD32F303xx clock tree


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/8924c6e97e20ccb4fc28120d0613f76fdcece2bcc88926f6bf40358de5f4881b.jpg)


# Legend:

HXTAL: High speed crystal oscillator 

LXTAL: Low speed crystal oscillator 

IRC8M: Internal 8 M RC oscillators 

IRC40K: Internal 40 K RC oscillator 

IRC48M: Internal 48 M RC oscillators 

# 2.6. Pin definitions

# 2.6.1. GD32F303Zx LQFP144 pin definitions


Table 2-4. GD32F303Zx LQFP144 pin definitions


<table><tr><td>Pin Name</td><td>Pins</td><td>Pin Type(1)</td><td>I/O Level(2)</td><td>Functions description</td></tr><tr><td>PE2</td><td>1</td><td>I/O</td><td>5VT</td><td>Default: PE2
Alternate: TRACECK, EXMC_A23</td></tr><tr><td>PE3</td><td>2</td><td>I/O</td><td>5VT</td><td>Default: PE3
Alternate: TRACED0, EXMC_A19</td></tr><tr><td>PE4</td><td>3</td><td>I/O</td><td>5VT</td><td>Default: PE4
Alternate: TRACED1, EXMC_A20</td></tr><tr><td>PE5</td><td>4</td><td>I/O</td><td>5VT</td><td>Default: PE5
Alternate: TRACED2, EXMC_A21
Remap: TIMER8_CH0(3)</td></tr><tr><td>PE6</td><td>5</td><td>I/O</td><td>5VT</td><td>Default: PE6
Alternate: TRACED3, EXMC_A22
Remap: TIMER8_CH1(3)</td></tr><tr><td>VBAT</td><td>6</td><td>P</td><td></td><td>Default: VBAT</td></tr><tr><td>PC13-TAMPER-RTC</td><td>7</td><td>I/O</td><td></td><td>Default: PC13
Alternate: TAMPER-RTC</td></tr><tr><td>PC14-OSC32IN</td><td>8</td><td>I/O</td><td></td><td>Default: PC14
Alternate: OSC32IN</td></tr><tr><td>PC15-OSC32OUT</td><td>9</td><td>I/O</td><td></td><td>Default: PC15
Alternate: OSC32OUT</td></tr><tr><td>PF0</td><td>10</td><td>I/O</td><td>5VT</td><td>Default: PF0
Alternate: EXMC_A0
Remap: CTC_SYNC</td></tr><tr><td>PF1</td><td>11</td><td>I/O</td><td>5VT</td><td>Default: PF1
Alternate: EXMC_A1</td></tr><tr><td>PF2</td><td>12</td><td>I/O</td><td>5VT</td><td>Default: PF2
Alternate: EXMC_A2</td></tr><tr><td>PF3</td><td>13</td><td>I/O</td><td>5VT</td><td>Default: PF3
Alternate: EXMC_A3</td></tr><tr><td>PF4</td><td>14</td><td>I/O</td><td>5VT</td><td>Default: PF4
Alternate: EXMC_A4</td></tr><tr><td>PF5</td><td>15</td><td>I/O</td><td>5VT</td><td>Default: PF5
Alternate: EXMC_A5</td></tr><tr><td>VSS_5</td><td>16</td><td>P</td><td></td><td>Default: Vss_5</td></tr><tr><td>VDD_5</td><td>17</td><td>P</td><td></td><td>Default: VDD_5</td></tr><tr><td>PF6</td><td>18</td><td>I/O</td><td></td><td>Default: PF6Alternate: ADC2_IN4, EXMC_NIORDRemap: TIMER9_CH0(3)</td></tr><tr><td>PF7</td><td>19</td><td>I/O</td><td></td><td>Default: PF7Alternate: ADC2_IN5, EXMC_NREGRemap: TIMER10_CH0(3)</td></tr><tr><td>PF8</td><td>20</td><td>I/O</td><td></td><td>Default: PF8Alternate: ADC2_IN6, EXMC_NIOWRRemap: TIMER12_CH0(3)</td></tr><tr><td>PF9</td><td>21</td><td>I/O</td><td></td><td>Default: PF9Alternate: ADC2_IN7, EXMC_CDRemap: TIMER13_CH0(3)</td></tr><tr><td>PF10</td><td>22</td><td>I/O</td><td></td><td>Default: PF10Alternate: ADC2_IN8, EXMC_INTR</td></tr><tr><td>OSCIN</td><td>23</td><td>I</td><td></td><td>Default: OSCINRemap: PD0</td></tr><tr><td>OSCOUT</td><td>24</td><td>O</td><td></td><td>Default: OSCOUTRemap: PD1</td></tr><tr><td>NRST</td><td>25</td><td>I/O</td><td></td><td>Default: NRST</td></tr><tr><td>PC0</td><td>26</td><td>I/O</td><td></td><td>Default: PC0Alternate: ADC012_IN10</td></tr><tr><td>PC1</td><td>27</td><td>I/O</td><td></td><td>Default: PC1Alternate: ADC012_IN11</td></tr><tr><td>PC2</td><td>28</td><td>I/O</td><td></td><td>Default: PC2Alternate: ADC012_IN12</td></tr><tr><td>PC3</td><td>29</td><td>I/O</td><td></td><td>Default: PC3Alternate: ADC012_IN13</td></tr><tr><td>VSSA</td><td>30</td><td>P</td><td></td><td>Default: VSSA</td></tr><tr><td>VREF-</td><td>31</td><td>P</td><td></td><td>Default: VREF-</td></tr><tr><td>VREF+</td><td>32</td><td>P</td><td></td><td>Default: VREF+</td></tr><tr><td>VDDA</td><td>33</td><td>P</td><td></td><td>Default: VDDA</td></tr><tr><td>PA0-WKUP</td><td>34</td><td>I/O</td><td></td><td>Default: PA0Alternate: WKUP, USART1_CTS, ADC012_IN0, TIMER1_CH0, TIMER1_ETI, TIMER4_CH0, TIMER7_ETI</td></tr><tr><td>PA1</td><td>35</td><td>I/O</td><td></td><td>Default: PA1Alternate: USART1_RTS, ADC012_IN1, TIMER1_CH1, TIMER4_CH1</td></tr><tr><td>PA2</td><td>36</td><td>I/O</td><td></td><td>Default: PA2Alternate: USART1_TX, ADC012_IN2, TIMER1_CH2, TIMER4_CH2, TIMER8_CH0(3), SPI0_IO2</td></tr><tr><td>PA3</td><td>37</td><td>I/O</td><td></td><td>Default: PA3Alternate:USART1_RX, ADC012_IN3, TIMER1_CH3, TIMER4_CH3, TIMER8_CH1(3), SPI0_IO3</td></tr><tr><td>VSS_4</td><td>38</td><td>P</td><td></td><td>Default: VSS_4</td></tr><tr><td>VDD_4</td><td>39</td><td>P</td><td></td><td>Default: VDD_4</td></tr><tr><td>PA4</td><td>40</td><td>I/O</td><td></td><td>Default: PA4Alternate:SPI0_NSS,USART1_CK, ADC01_IN4, DAC0_OUT0Remap:SPI2_NSS, I2S2_WS</td></tr><tr><td>PA5</td><td>41</td><td>I/O</td><td></td><td>Default: PA5Alternate:SPI0_SCK, ADC01_IN5, DAC0_OUT1</td></tr><tr><td>PA6</td><td>42</td><td>I/O</td><td></td><td>Default: PA6Alternate:SPI0_MISO, ADC01_IN6, TIMER2_CH0, TIMER7_BRKIN, TIMER12_CH0(3)Remap:TIMER0_BRKIN</td></tr><tr><td>PA7</td><td>43</td><td>I/O</td><td></td><td>Default: PA7Alternate:SPI0_MOSI, ADC01_IN7, TIMER2_CH1, TIMER7_CH0_ON, TIMER13_CH0(3)Remap:TIMER0_CH0_ON</td></tr><tr><td>PC4</td><td>44</td><td>I/O</td><td></td><td>Default: PC4Alternate:ADC01_IN14</td></tr><tr><td>PC5</td><td>45</td><td>I/O</td><td></td><td>Default: PC5Alternate:ADC01_IN15</td></tr><tr><td>PB0</td><td>46</td><td>I/O</td><td></td><td>Default: PB0Alternate:ADC01_IN8, TIMER2_CH2, TIMER7_CH1_ONRemap:TIMER0_CH1_ON</td></tr><tr><td>PB1</td><td>47</td><td>I/O</td><td></td><td>Default: PB1Alternate:ADC01_IN9, TIMER2_CH3, TIMER7_CH2_ONRemap:TIMER0_CH2_ON</td></tr><tr><td>PB2</td><td>48</td><td>I/O</td><td>5VT</td><td>Default: PB2, BOOT1</td></tr><tr><td>PF11</td><td>49</td><td>I/O</td><td>5VT</td><td>Default: PF11Alternate: EXMC_NIOS16</td></tr><tr><td>PF12</td><td>50</td><td>I/O</td><td>5VT</td><td>Default: PF12Alternate: EXMC_A6</td></tr><tr><td>VSS_6</td><td>51</td><td>P</td><td></td><td>Default: VSS_6</td></tr><tr><td>VDD_6</td><td>52</td><td>P</td><td></td><td>Default: VDD_6</td></tr><tr><td>PF13</td><td>53</td><td>I/O</td><td>5VT</td><td>Default: PF13Alternate: EXMC_A7</td></tr><tr><td>PF14</td><td>54</td><td>I/O</td><td>5VT</td><td>Default: PF14Alternate: EXMC_A8</td></tr><tr><td>PF15</td><td>55</td><td>I/O</td><td>5VT</td><td>Default: PF15Alternate: EXMC_A9</td></tr><tr><td>PG0</td><td>56</td><td>I/O</td><td>5VT</td><td>Default: PG0Alternate: EXMC_A10</td></tr><tr><td>PG1</td><td>57</td><td>I/O</td><td>5VT</td><td>Default: PG1Alternate: EXMC_A11</td></tr><tr><td>PE7</td><td>58</td><td>I/O</td><td>5VT</td><td>Default: PE7Alternate: EXMC_D4Remap: TIMER0_ETI</td></tr><tr><td>PE8</td><td>59</td><td>I/O</td><td>5VT</td><td>Default: PE8Alternate: EXMC_D5Remap: TIMER0_CH0_ON</td></tr><tr><td>PE9</td><td>60</td><td>I/O</td><td>5VT</td><td>Default: PE9Alternate: EXMC_D6Remap: TIMER0_CH0</td></tr><tr><td>VSS_7</td><td>61</td><td>P</td><td></td><td>Default: VSS_7</td></tr><tr><td>VDD_7</td><td>62</td><td>P</td><td></td><td>Default: VDD_7</td></tr><tr><td>PE10</td><td>63</td><td>I/O</td><td>5VT</td><td>Default: PE10Alternate: EXMC_D7Remap: TIMER0_CH1_ON</td></tr><tr><td>PE11</td><td>64</td><td>I/O</td><td>5VT</td><td>Default: PE11Alternate: EXMC_D8Remap: TIMER0_CH1</td></tr><tr><td>PE12</td><td>65</td><td>I/O</td><td>5VT</td><td>Default: PE12Alternate: EXMC_D9Remap: TIMER0_CH2_ON</td></tr><tr><td>PE13</td><td>66</td><td>I/O</td><td>5VT</td><td>Default: PE13Alternate: EXMC_D10Remap: TIMER0_CH2</td></tr><tr><td>PE14</td><td>67</td><td>I/O</td><td>5VT</td><td>Default: PE14Alternate: EXMC_D11Remap: TIMER0_CH3</td></tr><tr><td>PE15</td><td>68</td><td>I/O</td><td>5VT</td><td>Default: PE15Alternate: EXMC_D12Remap: TIMER0_BRKIN</td></tr><tr><td>PB10</td><td>69</td><td>I/O</td><td>5VT</td><td>Default: PB10Alternate: I2C1_SCL,USART2_TXRemap: TIMER1_CH2</td></tr><tr><td>PB11</td><td>70</td><td>I/O</td><td>5VT</td><td>Default: PB11Alternate: I2C1_SDA,USART2_RXRemap: TIMER1_CH3</td></tr><tr><td>VSS_1</td><td>71</td><td>P</td><td></td><td>Default: VSS_1</td></tr><tr><td>VDD_1</td><td>72</td><td>P</td><td></td><td>Default: VDD_1</td></tr><tr><td>PB12</td><td>73</td><td>I/O</td><td>5VT</td><td>Default: PB12
Alternate: SPI1 NSS, I2C1_SMBA,USART2_CK, TIMER0_BRKIN, I2S1_WS</td></tr><tr><td>PB13</td><td>74</td><td>I/O</td><td>5VT</td><td>Default: PB13
Alternate: SPI1_SCK,USART2_CTS, TIMER0_CH0_ON, I2S1_CK</td></tr><tr><td>PB14</td><td>75</td><td>I/O</td><td>5VT</td><td>Default: PB14
Alternate: SPI1_MISO,USART2_RTS, TIMER0_CH1_ON, TIMER11_CH0(3)</td></tr><tr><td>PB15</td><td>76</td><td>I/O</td><td>5VT</td><td>Default: PB15
Alternate: SPI1_MOSI, TIMER0_CH2_ON, I2S1_SD, TIMER11_CH1(3)</td></tr><tr><td>PD8</td><td>77</td><td>I/O</td><td>5VT</td><td>Default: PD8
Alternate: EXMC_D13
Remap:USART2_TX</td></tr><tr><td>PD9</td><td>78</td><td>I/O</td><td>5VT</td><td>Default: PD9
Alternate: EXMC_D14
Remap:USART2_RX</td></tr><tr><td>PD10</td><td>79</td><td>I/O</td><td>5VT</td><td>Default: PD10
Alternate: EXMC_D15
Remap:USART2_CK</td></tr><tr><td>PD11</td><td>80</td><td>I/O</td><td>5VT</td><td>Default: PD11
Alternate: EXMC_A16
Remap:USART2_CTS</td></tr><tr><td>PD12</td><td>81</td><td>I/O</td><td>5VT</td><td>Default: PD12
Alternate: EXMC_A17
Remap:TIMER3_CH0,USART2_RTS</td></tr><tr><td>PD13</td><td>82</td><td>I/O</td><td>5VT</td><td>Default: PD13
Alternate: EXMC_A18
Remap:TIMER3_CH1</td></tr><tr><td>VSS_8</td><td>83</td><td>P</td><td></td><td>Default: VSS_8</td></tr><tr><td>VDD_8</td><td>84</td><td>P</td><td></td><td>Default: VDD_8</td></tr><tr><td>PD14</td><td>85</td><td>I/O</td><td>5VT</td><td>Default: PD14
Alternate: EXMC_D0
Remap:TIMER3_CH2</td></tr><tr><td>PD15</td><td>86</td><td>I/O</td><td>5VT</td><td>Default: PD15
Alternate: EXMC_D1
Remap:TIMER3_CH3,CTC_SYNC</td></tr><tr><td>PG2</td><td>87</td><td>I/O</td><td>5VT</td><td>Default: PG2
Alternate: EXMC_A12</td></tr><tr><td>PG3</td><td>88</td><td>I/O</td><td>5VT</td><td>Default: PG3
Alternate: EXMC_A13</td></tr><tr><td>PG4</td><td>89</td><td>I/O</td><td>5VT</td><td>Default: PG4</td></tr><tr><td></td><td></td><td></td><td></td><td>Alternate: EXMC_A14</td></tr><tr><td>PG5</td><td>90</td><td>I/O</td><td>5VT</td><td>Default: PG5
Alternate: EXMC_A15</td></tr><tr><td>PG6</td><td>91</td><td>I/O</td><td>5VT</td><td>Default: PG6
Alternate: EXMC_INT1</td></tr><tr><td>PG7</td><td>92</td><td>I/O</td><td>5VT</td><td>Default: PG7
Alternate: EXMC_INT2</td></tr><tr><td>PG8</td><td>93</td><td>I/O</td><td>5VT</td><td>Default: PG8</td></tr><tr><td>VSS_9</td><td>94</td><td>P</td><td></td><td>Default: VSS_9</td></tr><tr><td>VDD_9</td><td>95</td><td>P</td><td></td><td>Default: VDD_9</td></tr><tr><td>PC6</td><td>96</td><td>I/O</td><td>5VT</td><td>Default: PC6
Alternate: I2S1_MCK, TIMER7_CH0, SDIO_D6
Remap: TIMER2_CH0</td></tr><tr><td>PC7</td><td>97</td><td>I/O</td><td>5VT</td><td>Default: PC7
Alternate: I2S2_MCK, TIMER7_CH1, SDIO_D7
Remap: TIMER2_CH1</td></tr><tr><td>PC8</td><td>98</td><td>I/O</td><td>5VT</td><td>Default: PC8
Alternate: TIMER7_CH2, SDIO_D0
Remap: TIMER2_CH2</td></tr><tr><td>PC9</td><td>99</td><td>I/O</td><td>5VT</td><td>Default: PC9
Alternate: TIMER7_CH3, SDIO_D1
Remap: TIMER2_CH3</td></tr><tr><td>PA8</td><td>100</td><td>I/O</td><td>5VT</td><td>Default: PA8
Alternate: USART0_CK, TIMER0_CH0, CK_OUT0, CTC_SYNC</td></tr><tr><td>PA9</td><td>101</td><td>I/O</td><td>5VT</td><td>Default: PA9
Alternate: USART0_TX, TIMER0_CH1</td></tr><tr><td>PA10</td><td>102</td><td>I/O</td><td>5VT</td><td>Default: PA10
Alternate: USART0_RX, TIMER0_CH2</td></tr><tr><td>PA11</td><td>103</td><td>I/O</td><td>5VT</td><td>Default: PA11
Alternate: USART0_CTS, CAN0_RX, USBDM, TIMER0_CH3</td></tr><tr><td>PA12</td><td>104</td><td>I/O</td><td>5VT</td><td>Default: PA12
Alternate: USART0_RTS, CAN0_TX, TIMER0_ETI, USBDP</td></tr><tr><td>PA13</td><td>105</td><td>I/O</td><td>5VT</td><td>Default: JTMS, SWDIO
Remap: PA13</td></tr><tr><td>NC</td><td>106</td><td>-</td><td></td><td>-</td></tr><tr><td>VSS_2</td><td>107</td><td>P</td><td></td><td>Default: VSS_2</td></tr><tr><td>VDD_2</td><td>108</td><td>P</td><td></td><td>Default: VDD_2</td></tr><tr><td>PA14</td><td>109</td><td>I/O</td><td>5VT</td><td>Default: JTCK, SWCLK
Remap: PA14</td></tr><tr><td>PA15</td><td>110</td><td>I/O</td><td>5VT</td><td>Default: JTDIAlternate: SPI2 NSS, I2S2_WSRemap: TIMER1_CH0, TIMER1_ETI, PA15, SPI0_NSS</td></tr><tr><td>PC10</td><td>111</td><td>I/O</td><td>5VT</td><td>Default: PC10Alternate: UART3_TX, SDIO_D2Remap:USART2_TX, SPI2_SCK, I2S2_CK</td></tr><tr><td>PC11</td><td>112</td><td>I/O</td><td>5VT</td><td>Default: PC11Alternate: UART3_RX, SDIO_D3Remap:USART2_RX, SPI2_MISO</td></tr><tr><td>PC12</td><td>113</td><td>I/O</td><td>5VT</td><td>Default: PC12Alternate: UART4_TX, SDIO_CKRemap:USART2_CK, SPI2_MOSI, I2S2_SD</td></tr><tr><td>PD0</td><td>114</td><td>I/O</td><td>5VT</td><td>Default: PD0Alternate: EXMC_D2Remap: CAN0_RX</td></tr><tr><td>PD1</td><td>115</td><td>I/O</td><td>5VT</td><td>Default: PD1Alternate: EXMC_D3Remap: CAN0_TX</td></tr><tr><td>PD2</td><td>116</td><td>I/O</td><td>5VT</td><td>Default: PD2Alternate: TIMER2_ETI, SDIO_CMD, UART4_RX</td></tr><tr><td>PD3</td><td>117</td><td>I/O</td><td>5VT</td><td>Default: PD3Alternate: EXMC_CLKRemap:USART1_CTS</td></tr><tr><td>PD4</td><td>118</td><td>I/O</td><td>5VT</td><td>Default: PD4Alternate: EXMC_NOERemap:USART1_RTS</td></tr><tr><td>PD5</td><td>119</td><td>I/O</td><td>5VT</td><td>Default: PD5Alternate: EXMC_NWERemap:USART1_TX</td></tr><tr><td>VSS_10</td><td>120</td><td>P</td><td></td><td>Default: VSS_10</td></tr><tr><td>VDD_10</td><td>121</td><td>P</td><td></td><td>Default: VDD_10</td></tr><tr><td>PD6</td><td>122</td><td>I/O</td><td>5VT</td><td>Default: PD6Alternate: EXMC_NWAITRemap:USART1_RX</td></tr><tr><td>PD7</td><td>123</td><td>I/O</td><td>5VT</td><td>Default: PD7Alternate: EXMC_NE0, EXMC_NCE1Remap:USART1_CK</td></tr><tr><td>PG9</td><td>124</td><td>I/O</td><td>5VT</td><td>Default: PG9Alternate: EXMC_NE1, EXMC_NCE2</td></tr><tr><td>PG10</td><td>125</td><td>I/O</td><td>5VT</td><td>Default: PG10Alternate: EXMC_NCE3_0, EXMC_NE2</td></tr><tr><td>PG11</td><td>126</td><td>I/O</td><td>5VT</td><td>Default: PG11</td></tr><tr><td></td><td></td><td></td><td></td><td>Alternate: EXMC_NCE3_1</td></tr><tr><td>PG12</td><td>127</td><td>I/O</td><td>5VT</td><td>Default: PG12
Alternate: EXMC_NE3</td></tr><tr><td>PG13</td><td>128</td><td>I/O</td><td>5VT</td><td>Default: PG13
Alternate: EXMC_A24</td></tr><tr><td>PG14</td><td>129</td><td>I/O</td><td>5VT</td><td>Default: PG14
Alternate: EXMC_A25</td></tr><tr><td>VSS_11</td><td>130</td><td>P</td><td></td><td>Default: VSS_11</td></tr><tr><td>VDD_11</td><td>131</td><td>P</td><td></td><td>Default: VDD_11</td></tr><tr><td>PG15</td><td>132</td><td>I/O</td><td>5VT</td><td>Default: PG15</td></tr><tr><td>PB3</td><td>133</td><td>I/O</td><td>5VT</td><td>Default: JTDO
Alternate: SPI2_SCK, I2S2_CK
Remap: PB3, TRACESWO, TIMER1_CH1, SPI0_SCK</td></tr><tr><td>PB4</td><td>134</td><td>I/O</td><td>5VT</td><td>Default: NJTRST
Alternate: SPI2_MISO
Remap: TIMER2_CH0, PB4, SPI0_MISO</td></tr><tr><td>PB5</td><td>135</td><td>I/O</td><td></td><td>Default: PB5
Alternate: I2C0_SMBA, SPI2_MOSI, I2S2_SD
Remap: TIMER2_CH1, SPI0_MOSI</td></tr><tr><td>PB6</td><td>136</td><td>I/O</td><td>5VT</td><td>Default: PB6
Alternate: I2C0_SCL, TIMER3_CH0
Remap:USART0_TX, SPI0_IO2</td></tr><tr><td>PB7</td><td>137</td><td>I/O</td><td>5VT</td><td>Default: PB7
Alternate: I2C0_SDA, TIMER3_CH1, EXMC_NADV
Remap:USART0_RX, SPI0_IO3</td></tr><tr><td>BOOT0</td><td>138</td><td>I</td><td></td><td>Default: BOOT0</td></tr><tr><td>PB8</td><td>139</td><td>I/O</td><td>5VT</td><td>Default: PB8
Alternate: TIMER3_CH2, SDIO_D4, TIMER9_CH0(3)
Remap: I2C0_SCL, CAN0_RX</td></tr><tr><td>PB9</td><td>140</td><td>I/O</td><td>5VT</td><td>Default: PB9
Alternate: TIMER3_CH3, SDIO_D5, TIMER10_CH0(3)
Remap: I2C0_SDA, CAN0_TX</td></tr><tr><td>PE0</td><td>141</td><td>I/O</td><td>5VT</td><td>Default: PE0
Alternate: TIMER3_ETI, EXMC_NBL0</td></tr><tr><td>PE1</td><td>142</td><td>I/O</td><td>5VT</td><td>Default: PE1
Alternate: EXMC_NBL1</td></tr><tr><td>VSS_3</td><td>143</td><td>P</td><td></td><td>Default: VSS_3</td></tr><tr><td>VDD_3</td><td>144</td><td>P</td><td></td><td>Default: VDD_3</td></tr></table>

# Notes:

(1)Type: $| =$ input, $\mathsf { O } =$ output, $\mathsf { P } =$ power. 

(2)I/O Level: 5VT = 5 V tolerant. 

(3)Functions are available in GD32F303ZG/I/K devices. 

# 2.6.2. GD32F303Vx LQFP100 pin definitions


Table 2-5. GD32F303Vx LQFP100 pin definitions


<table><tr><td>Pin Name</td><td>Pins</td><td>Pin Type(1)</td><td>I/O Level(2)</td><td>Functions description</td></tr><tr><td>PE2</td><td>1</td><td>I/O</td><td>5VT</td><td>Default: PE2Alternate: TRACECK, EXMC_A23</td></tr><tr><td>PE3</td><td>2</td><td>I/O</td><td>5VT</td><td>Default: PE3Alternate: TRACED0, EXMC_A19</td></tr><tr><td>PE4</td><td>3</td><td>I/O</td><td>5VT</td><td>Default: PE4Alternate: TRACED1, EXMC_A20</td></tr><tr><td>PE5</td><td>4</td><td>I/O</td><td>5VT</td><td>Default: PE5Alternate: TRACED2, EXMC_A21Remap: TIMER8_CH0(3)</td></tr><tr><td>PE6</td><td>5</td><td>I/O</td><td>5VT</td><td>Default: PE6Alternate: TRACED3, EXMC_A22Remap: TIMER8_CH1(3)</td></tr><tr><td>VBAT</td><td>6</td><td>P</td><td></td><td>Default: VBAT</td></tr><tr><td>PC13-TAMPER-RTC</td><td>7</td><td>I/O</td><td></td><td>Default: PC13Alternate: TAMPER-RTC</td></tr><tr><td>PC14-OSC32IN</td><td>8</td><td>I/O</td><td></td><td>Default: PC14Alternate: OSC32IN</td></tr><tr><td>PC15-OSC32OUT</td><td>9</td><td>I/O</td><td></td><td>Default: PC15Alternate: OSC32OUT</td></tr><tr><td>VSS_5</td><td>10</td><td>P</td><td></td><td>Default: VSS_5</td></tr><tr><td>VDD_5</td><td>11</td><td>P</td><td></td><td>Default: VDD_5</td></tr><tr><td>OSCIN</td><td>12</td><td>I</td><td></td><td>Default: OSCINRemap: PD0</td></tr><tr><td>OSCOUT</td><td>13</td><td>O</td><td></td><td>Default: OSCOUTRemap: PD1</td></tr><tr><td>NRST</td><td>14</td><td>I/O</td><td></td><td>Default: NRST</td></tr><tr><td>PC0</td><td>15</td><td>I/O</td><td></td><td>Default: PC0Alternate: ADC012_IN10</td></tr><tr><td>PC1</td><td>16</td><td>I/O</td><td></td><td>Default: PC1Alternate: ADC012_IN11</td></tr><tr><td>PC2</td><td>17</td><td>I/O</td><td></td><td>Default: PC2Alternate: ADC012_IN12</td></tr><tr><td>PC3</td><td>18</td><td>I/O</td><td></td><td>Default: PC3Alternate: ADC012_IN13</td></tr><tr><td>VSSA</td><td>19</td><td>P</td><td></td><td>Default: VSSA</td></tr><tr><td>VREF-</td><td>20</td><td>P</td><td></td><td>Default: VREF-</td></tr><tr><td>VREF+</td><td>21</td><td>P</td><td></td><td>Default: VREF+</td></tr><tr><td>VDDA</td><td>22</td><td>P</td><td></td><td>Default: VDDA</td></tr><tr><td>PA0-WKUP</td><td>23</td><td>I/O</td><td></td><td>Default: PA0Alternate: WKUP,USART1_CTS,ADC012_IN0, TIMER1_CH0, TIMER1_ETI, TIMER4_CH0, TIMER7_ETI</td></tr><tr><td>PA1</td><td>24</td><td>I/O</td><td></td><td>Default: PA1Alternate:USART1_RTS, ADC012_IN1, TIMER1_CH1, TIMER4_CH1</td></tr><tr><td>PA2</td><td>25</td><td>I/O</td><td></td><td>Default: PA2Alternate:USART1_TX, ADC012_IN2, TIMER1_CH2, TIMER4_CH2, TIMER8_CH0(3), SPI0_IO2</td></tr><tr><td>PA3</td><td>26</td><td>I/O</td><td></td><td>Default: PA3Alternate:USART1_RX, ADC012_IN3, TIMER1_CH3, TIMER4_CH3, TIMER8_CH1(3), SPI0_IO3</td></tr><tr><td>VSS_4</td><td>27</td><td>P</td><td></td><td>Default: VSS_4</td></tr><tr><td>VDD_4</td><td>28</td><td>P</td><td></td><td>Default: VDD_4</td></tr><tr><td>PA4</td><td>29</td><td>I/O</td><td></td><td>Default: PA4Alternate:SPI0_NSS,USART1_CK, ADC01_IN4, DAC0_OUT0Remap:SPI2_NSS, I2S2_WS</td></tr><tr><td>PA5</td><td>30</td><td>I/O</td><td></td><td>Default: PA5Alternate:SPI0_SCK, ADC01_IN5, DAC0_OUT1</td></tr><tr><td>PA6</td><td>31</td><td>I/O</td><td></td><td>Default: PA6Alternate:SPI0_MISO, ADC01_IN6, TIMER2_CH0, TIMER7_BRKIN, TIMER12_CH0(3)Remap: TIMER0_BRKIN</td></tr><tr><td>PA7</td><td>32</td><td>I/O</td><td></td><td>Default: PA7Alternate:SPI0_MOSI, ADC01_IN7, TIMER2_CH1, TIMER7_CH0_ON, TIMER13_CH0(3)Remap: TIMER0_CH0_ON</td></tr><tr><td>PC4</td><td>33</td><td>I/O</td><td></td><td>Default: PC4Alternate:ADC01_IN14</td></tr><tr><td>PC5</td><td>34</td><td>I/O</td><td></td><td>Default: PC5Alternate:ADC01_IN15</td></tr><tr><td>PB0</td><td>35</td><td>I/O</td><td></td><td>Default: PB0Alternate:ADC01_IN8, TIMER2_CH2, TIMER7_CH1_ONRemap: TIMER0_CH1_ON</td></tr><tr><td>PB1</td><td>36</td><td>I/O</td><td></td><td>Default: PB1Alternate:ADC01_IN9, TIMER2_CH3, TIMER7_CH2_ONRemap: TIMER0_CH2_ON</td></tr><tr><td>PB2</td><td>37</td><td>I/O</td><td>5VT</td><td>Default: PB2, BOOT1</td></tr><tr><td>PE7</td><td>38</td><td>I/O</td><td>5VT</td><td>Default: PE7Alternate: EXMC_D4Remap: TIMER0_ETI</td></tr><tr><td>PE8</td><td>39</td><td>I/O</td><td>5VT</td><td>Default: PE8Alternate: EXMC_D5Remap: TIMER0_CH0_ON</td></tr><tr><td>PE9</td><td>40</td><td>I/O</td><td>5VT</td><td>Default: PE9Alternate: EXMC_D6Remap: TIMER0_CH0</td></tr><tr><td>PE10</td><td>41</td><td>I/O</td><td>5VT</td><td>Default: PE10Alternate: EXMC_D7Remap: TIMER0_CH1_ON</td></tr><tr><td>PE11</td><td>42</td><td>I/O</td><td>5VT</td><td>Default: PE11Alternate: EXMC_D8Remap: TIMER0_CH1</td></tr><tr><td>PE12</td><td>43</td><td>I/O</td><td>5VT</td><td>Default: PE12Alternate: EXMC_D9Remap: TIMER0_CH2_ON</td></tr><tr><td>PE13</td><td>44</td><td>I/O</td><td>5VT</td><td>Default: PE13Alternate: EXMC_D10Remap: TIMER0_CH2</td></tr><tr><td>PE14</td><td>45</td><td>I/O</td><td>5VT</td><td>Default: PE14Alternate: EXMC_D11Remap: TIMER0_CH3</td></tr><tr><td>PE15</td><td>46</td><td>I/O</td><td>5VT</td><td>Default: PE15Alternate: EXMC_D12Remap: TIMER0_BRKIN</td></tr><tr><td>PB10</td><td>47</td><td>I/O</td><td>5VT</td><td>Default: PB10Alternate: I2C1_SCL,USART2_TXRemap: TIMER1_CH2</td></tr><tr><td>PB11</td><td>48</td><td>I/O</td><td>5VT</td><td>Default: PB11Alternate: I2C1_SDA,USART2_RXRemap: TIMER1_CH3</td></tr><tr><td>Vss_1</td><td>49</td><td>P</td><td></td><td>Default: Vss_1</td></tr><tr><td>Vdd_1</td><td>50</td><td>P</td><td></td><td>Default: Vdd_1</td></tr><tr><td>PB12</td><td>51</td><td>I/O</td><td>5VT</td><td>Default: PB12Alternate: SPI1 NSS, I2C1_SMBA,USART2_CK, TIMER0_BRKIN, I2S1_WS</td></tr><tr><td>PB13</td><td>52</td><td>I/O</td><td>5VT</td><td>Default: PB13Alternate: SPI1_SCK,USART2_CTS, TIMER0_CH0_ON, I2S1_CK</td></tr><tr><td>PB14</td><td>53</td><td>I/O</td><td>5VT</td><td>Default: PB14</td></tr><tr><td></td><td></td><td></td><td></td><td>Alternate: SPI1_MISO,USART2_RTS, TIMER0_CH1_ON, TIMER11_CH0(3)</td></tr><tr><td>PB15</td><td>54</td><td>I/O</td><td>5VT</td><td>Default: PB15
Alternate: SPI1_MOSI, TIMER0_CH2_ON, I2S1_SD, TIMER11_CH1(3)</td></tr><tr><td>PD8</td><td>55</td><td>I/O</td><td>5VT</td><td>Default: PD8
Alternate: EXMC_D13
Remap:USART2_TX</td></tr><tr><td>PD9</td><td>56</td><td>I/O</td><td>5VT</td><td>Default: PD9
Alternate: EXMC_D14
Remap:USART2_RX</td></tr><tr><td>PD10</td><td>57</td><td>I/O</td><td>5VT</td><td>Default: PD10
Alternate: EXMC_D15
Remap:USART2_CK</td></tr><tr><td>PD11</td><td>58</td><td>I/O</td><td>5VT</td><td>Default: PD11
Alternate: EXMC_A16
Remap:USART2_CTS</td></tr><tr><td>PD12</td><td>59</td><td>I/O</td><td>5VT</td><td>Default: PD12
Alternate: EXMC_A17
Remap:TIMER3_CH0,USART2_RTS</td></tr><tr><td>PD13</td><td>60</td><td>I/O</td><td>5VT</td><td>Default: PD13
Alternate: EXMC_A18
Remap:TIMER3_CH1</td></tr><tr><td>PD14</td><td>61</td><td>I/O</td><td>5VT</td><td>Default: PD14
Alternate: EXMC_D0
Remap:TIMER3_CH2</td></tr><tr><td>PD15</td><td>62</td><td>I/O</td><td>5VT</td><td>Default: PD15
Alternate: EXMC_D1
Remap:TIMER3_CH3,CTC_SYNC</td></tr><tr><td>PC6</td><td>63</td><td>I/O</td><td>5VT</td><td>Default: PC6
Alternate: I2S1_MCK, TIMER7_CH0, SDIO_D6(4)
Remap: TIMER2_CH0</td></tr><tr><td>PC7</td><td>64</td><td>I/O</td><td>5VT</td><td>Default: PC7
Alternate: I2S2_MCK, TIMER7_CH1, SDIO_D7(4)
Remap: TIMER2_CH1</td></tr><tr><td>PC8</td><td>65</td><td>I/O</td><td>5VT</td><td>Default: PC8
Alternate: TIMER7_CH2, SDIO_D0(4)
Remap: TIMER2_CH2</td></tr><tr><td>PC9</td><td>66</td><td>I/O</td><td>5VT</td><td>Default: PC9
Alternate: TIMER7_CH3, SDIO_D1(4)
Remap: TIMER2_CH3</td></tr><tr><td>PA8</td><td>67</td><td>I/O</td><td>5VT</td><td>Default: PA8
Alternate:USART0_CK, TIMER0_CH0, CK_OUT0,</td></tr><tr><td></td><td></td><td></td><td></td><td>CTC_SYNC</td></tr><tr><td>PA9</td><td>68</td><td>I/O</td><td>5VT</td><td>Default: PA9Alternate:USART0_TX, TIMER0_CH1</td></tr><tr><td>PA10</td><td>69</td><td>I/O</td><td>5VT</td><td>Default: PA10Alternate:USART0_RX, TIMER0_CH2</td></tr><tr><td>PA11</td><td>70</td><td>I/O</td><td>5VT</td><td>Default: PA11Alternate:USART0_CTS, CAN0_RX, USBDM, TIMER0_CH3</td></tr><tr><td>PA12</td><td>71</td><td>I/O</td><td>5VT</td><td>Default: PA12Alternate:USART0_RTS, CAN0_TX, TIMER0_ETI, USBDP</td></tr><tr><td>PA13</td><td>72</td><td>I/O</td><td>5VT</td><td>Default: JTMS, SWDIORemap: PA13</td></tr><tr><td>NC</td><td>73</td><td>-</td><td></td><td>-</td></tr><tr><td>Vss_2</td><td>74</td><td>P</td><td></td><td>Default: Vss_2</td></tr><tr><td>Vdd_2</td><td>75</td><td>P</td><td></td><td>Default: Vdd_2</td></tr><tr><td>PA14</td><td>76</td><td>I/O</td><td>5VT</td><td>Default: JTCK, SWCLKRemap: PA14</td></tr><tr><td>PA15</td><td>77</td><td>I/O</td><td>5VT</td><td>Default: JTDIAlternate:SPI2_NSS, I2S2_WSRemap: TIMER1_CH0, TIMER1_ETI, PA15, SPI0_NSS</td></tr><tr><td>PC10</td><td>78</td><td>I/O</td><td>5VT</td><td>Default: PC10Alternate: UART3_TX, SDIO_D2(4)Remap:USART2_TX, SPI2_SCK, I2S2_CK</td></tr><tr><td>PC11</td><td>79</td><td>I/O</td><td>5VT</td><td>Default: PC11Alternate: UART3_RX, SDIO_D3(4)Remap:USART2_RX, SPI2_MISO</td></tr><tr><td>PC12</td><td>80</td><td>I/O</td><td>5VT</td><td>Default: PC12Alternate: UART4_TX, SDIO_CK(4)Remap:USART2_CK, SPI2_MOSI, I2S2_SD</td></tr><tr><td>PD0</td><td>81</td><td>I/O</td><td>5VT</td><td>Default: PD0Alternate: EXMC_D2Remap: CAN0_RX</td></tr><tr><td>PD1</td><td>82</td><td>I/O</td><td>5VT</td><td>Default: PD1Alternate: EXMC_D3Remap: CAN0_TX</td></tr><tr><td>PD2</td><td>83</td><td>I/O</td><td>5VT</td><td>Default: PD2Alternate: TIMER2_ETI, SDIO_CMD(4), UART4_RX</td></tr><tr><td>PD3</td><td>84</td><td>I/O</td><td>5VT</td><td>Default: PD3Alternate: EXMC_CLKRemap:USART1_CTS</td></tr><tr><td>PD4</td><td>85</td><td>I/O</td><td>5VT</td><td>Default: PD4Alternate: EXMC_NOE</td></tr><tr><td></td><td></td><td></td><td></td><td>Remap:USART1_RTS</td></tr><tr><td>PD5</td><td>86</td><td>I/O</td><td>5VT</td><td>Default: PD5Alternate: EXMC_NWERemap:USART1_TX</td></tr><tr><td>PD6</td><td>87</td><td>I/O</td><td>5VT</td><td>Default: PD6Alternate: EXMC_NWAITRemap:USART1_RX</td></tr><tr><td>PD7</td><td>88</td><td>I/O</td><td>5VT</td><td>Default: PD7Alternate: EXMC_NE0, EXMC_NCE1Remap:USART1_CK</td></tr><tr><td>PB3</td><td>89</td><td>I/O</td><td>5VT</td><td>Default: JTDOAlternate: SPI2_SCK, I2S2_CKRemap: PB3, TRACESWO, TIMER1_CH1, SPI0_SCK</td></tr><tr><td>PB4</td><td>90</td><td>I/O</td><td>5VT</td><td>Default: NJTRSTAlternate: SPI2_MISORemap: TIMER2_CH0, PB4, SPI0_MISO</td></tr><tr><td>PB5</td><td>91</td><td>I/O</td><td></td><td>Default: PB5Alternate: I2C0_SMBA, SPI2_MOSI, I2S2_SDRemap: TIMER2_CH1, SPI0_MOSI</td></tr><tr><td>PB6</td><td>92</td><td>I/O</td><td>5VT</td><td>Default: PB6Alternate: I2C0_SCL, TIMER3_CH0Remap:USART0_TX, SPI0_IO2</td></tr><tr><td>PB7</td><td>93</td><td>I/O</td><td>5VT</td><td>Default: PB7Alternate: I2C0_SDA, TIMER3_CH1, EXMC_NADVRemap:USART0_RX, SPI0_IO3</td></tr><tr><td>BOOT0</td><td>94</td><td>I</td><td></td><td>Default: BOOT0</td></tr><tr><td>PB8</td><td>95</td><td>I/O</td><td>5VT</td><td>Default: PB8Alternate: TIMER3_CH2, SDIO_D4(4), TIMER9_CH0(3)Remap: I2C0_SCL, CAN0_RX</td></tr><tr><td>PB9</td><td>96</td><td>I/O</td><td>5VT</td><td>Default: PB9Alternate: TIMER3_CH3, SDIO_D5(4), TIMER10_CH0(3)Remap: I2C0_SDA, CAN0_TX</td></tr><tr><td>PE0</td><td>97</td><td>I/O</td><td>5VT</td><td>Default: PE0Alternate: TIMER3_ETI, EXMC_NBL0</td></tr><tr><td>PE1</td><td>98</td><td>I/O</td><td>5VT</td><td>Default: PE1Alternate: EXMC_NBL1</td></tr><tr><td>VSS_3</td><td>99</td><td>P</td><td></td><td>Default: VSS_3</td></tr><tr><td>VDD_3</td><td>100</td><td>P</td><td></td><td>Default: VDD_3</td></tr></table>

# Notes:

(1)Type: $| =$ input, $\mathsf { O } =$ output, $\mathsf { P } =$ power. 

(2)I/O Level: $5 \mathsf { V T } = 5 \mathsf { V }$ tolerant. 

(3)Functions are available in GD32F303VG/I/K devices. 

(4)Functions cannot be available in GD32F303VB devices. 

# 2.6.3. GD32F303Rx LQFP64 pin definitions


Table 2-6. GD32F303Rx LQFP64 pin definitions


<table><tr><td>Pin Name</td><td>Pins</td><td>Pin Type(1)</td><td>I/O Level(2)</td><td>Functions description</td></tr><tr><td>VBAT</td><td>1</td><td>P</td><td></td><td>Default: VBAT</td></tr><tr><td>PC13-TAMPER-RTC</td><td>2</td><td>I/O</td><td></td><td>Default: PC13Alternate: TAMPER-RTC</td></tr><tr><td>PC14-OSC32IN</td><td>3</td><td>I/O</td><td></td><td>Default: PC14Alternate: OSC32IN</td></tr><tr><td>PC15-OSC32OUT</td><td>4</td><td>I/O</td><td></td><td>Default: PC15Alternate: OSC32OUT</td></tr><tr><td>OSCIN</td><td>5</td><td>I</td><td></td><td>Default: OSCINRemap: PD0(4)</td></tr><tr><td>OSCOUT</td><td>6</td><td>O</td><td></td><td>Default: OSCOUTRemap: PD1(4)</td></tr><tr><td>NRST</td><td>7</td><td>I/O</td><td></td><td>Default: NRST</td></tr><tr><td>PC0</td><td>8</td><td>I/O</td><td></td><td>Default: PC0Alternate: ADC012_IN10</td></tr><tr><td>PC1</td><td>9</td><td>I/O</td><td></td><td>Default: PC1Alternate: ADC012_IN11</td></tr><tr><td>PC2</td><td>10</td><td>I/O</td><td></td><td>Default: PC2Alternate: ADC012_IN12</td></tr><tr><td>PC3</td><td>11</td><td>I/O</td><td></td><td>Default: PC3Alternate: ADC012_IN13</td></tr><tr><td>VSSA</td><td>12</td><td>P</td><td></td><td>Default: VSSA</td></tr><tr><td>VDDA</td><td>13</td><td>P</td><td></td><td>Default: VDDA</td></tr><tr><td>PA0-WKUP</td><td>14</td><td>I/O</td><td></td><td>Default: PA0Alternate: WKUP,USART1_CTS,ADC012_IN0, TIMER1_CH0, TIMER1_ETI, TIMER4_CH0, TIMER7_ETI</td></tr><tr><td>PA1</td><td>15</td><td>I/O</td><td></td><td>Default: PA1Alternate:USART1_RTS, ADC012_IN1, TIMER1_CH1, TIMER4_CH1</td></tr><tr><td>PA2</td><td>16</td><td>I/O</td><td></td><td>Default: PA2Alternate:USART1_TX, ADC012_IN2, TIMER1_CH2, TIMER4_CH2, TIMER8_CH0(3), SPI0_IO2</td></tr><tr><td>PA3</td><td>17</td><td>I/O</td><td></td><td>Default: PA3Alternate:USART1_RX, ADC012_IN3, TIMER1_CH3, TIMER4_CH3, TIMER8_CH1(3), SPI0_IO3</td></tr><tr><td>VSS_4</td><td>18</td><td>P</td><td></td><td>Default: VSS_4</td></tr><tr><td>VDD_4</td><td>19</td><td>P</td><td></td><td>Default: VDD_4</td></tr><tr><td>PA4</td><td>20</td><td>I/O</td><td></td><td>Default: PA4Alternate: SPI0_NSS,USART1_CK,ADC01_IN4,DAC0_OUT0Remap:SPI2_NSS,I2S2_WS</td></tr><tr><td>PA5</td><td>21</td><td>I/O</td><td></td><td>Default: PA5Alternate: SPI0_SCK, ADC01_IN5, DAC0_OUT1</td></tr><tr><td>PA6</td><td>22</td><td>I/O</td><td></td><td>Default: PA6Alternate: SPI0_MISO, ADC01_IN6, TIMER2_CH0,TIMER7_BRKIN, TIMER12_CH0(3)Remap: TIMER0_BRKIN</td></tr><tr><td>PA7</td><td>23</td><td>I/O</td><td></td><td>Default: PA7Alternate: SPI0_MOSI, ADC01_IN7, TIMER2_CH1,TIMER7_CH0_ON, TIMER13_CH0(3)Remap: TIMER0_CH0_ON</td></tr><tr><td>PC4</td><td>24</td><td>I/O</td><td></td><td>Default: PC4Alternate: ADC01_IN14</td></tr><tr><td>PC5</td><td>25</td><td>I/O</td><td></td><td>Default: PC5Alternate: ADC01_IN15</td></tr><tr><td>PB0</td><td>26</td><td>I/O</td><td></td><td>Default: PB0Alternate: ADC01_IN8, TIMER2_CH2,TIMER7_CH1_ONRemap: TIMER0_CH1_ON</td></tr><tr><td>PB1</td><td>27</td><td>I/O</td><td></td><td>Default: PB1Alternate: ADC01_IN9, TIMER2_CH3,TIMER7_CH2_ONRemap: TIMER0_CH2_ON</td></tr><tr><td>PB2</td><td>28</td><td>I/O</td><td>5VT</td><td>Default: PB2, BOOT1</td></tr><tr><td>PB10</td><td>29</td><td>I/O</td><td>5VT</td><td>Default: PB10Alternate: I2C1_SCL,USART2_TXRemap: TIMER1_CH2</td></tr><tr><td>PB11</td><td>30</td><td>I/O</td><td>5VT</td><td>Default: PB11Alternate: I2C1_SDA,USART2_RXRemap: TIMER1_CH3</td></tr><tr><td>VSS_1</td><td>31</td><td>P</td><td></td><td>Default: VSS_1</td></tr><tr><td>VDD_1</td><td>32</td><td>P</td><td></td><td>Default: VDD_1</td></tr><tr><td>PB12</td><td>33</td><td>I/O</td><td>5VT</td><td>Default: PB12Alternate: SPI1_NSS, I2C1_SMBA,USART2_CK,TIMER0_BRKIN, I2S1_WS</td></tr><tr><td>PB13</td><td>34</td><td>I/O</td><td>5VT</td><td>Default: PB13Alternate: SPI1_SCK,USART2_CTS,TIMER0_CH0_ON, I2S1_CK</td></tr><tr><td>PB14</td><td>35</td><td>I/O</td><td>5VT</td><td>Default: PB14Alternate: SPI1_MISO,USART2_RTS,TIMER0_CH1_ON,TIMER11_CH0(3)</td></tr><tr><td>PB15</td><td>36</td><td>I/O</td><td>5VT</td><td>Default: PB15Alternate: SPI1_MOSI, TIMER0_CH2_ON,I2S1_SD,TIMER11_CH1(3)</td></tr><tr><td>PC6</td><td>37</td><td>I/O</td><td>5VT</td><td>Default: PC6Alternate: I2S1_MCK, TIMER7_CH0, SDIO_D6(5)Remap: TIMER2_CH0</td></tr><tr><td>PC7</td><td>38</td><td>I/O</td><td>5VT</td><td>Default: PC7Alternate: I2S2_MCK, TIMER7_CH1, SDIO_D7(5)Remap: TIMER2_CH1</td></tr><tr><td>PC8</td><td>39</td><td>I/O</td><td>5VT</td><td>Default: PC8Alternate: TIMER7_CH2, SDIO_D0(5)Remap: TIMER2_CH2</td></tr><tr><td>PC9</td><td>40</td><td>I/O</td><td>5VT</td><td>Default: PC9Alternate: TIMER7_CH3, SDIO_D1(5)Remap: TIMER2_CH3</td></tr><tr><td>PA8</td><td>41</td><td>I/O</td><td>5VT</td><td>Default: PA8Alternate:USART0_CK, TIMER0_CH0, CK_OUT0,CTC_SYNC</td></tr><tr><td>PA9</td><td>42</td><td>I/O</td><td>5VT</td><td>Default: PA9Alternate:USART0_TX, TIMER0_CH1</td></tr><tr><td>PA10</td><td>43</td><td>I/O</td><td>5VT</td><td>Default: PA10Alternate:USART0_RX, TIMER0_CH2</td></tr><tr><td>PA11</td><td>44</td><td>I/O</td><td>5VT</td><td>Default: PA11Alternate:USART0_CTS, CAN0_RX, USBDM,TIMER0_CH3</td></tr><tr><td>PA12</td><td>45</td><td>I/O</td><td>5VT</td><td>Default: PA12Alternate:USART0_RTS, CAN0_TX, TIMER0_ETI,USBDP</td></tr><tr><td>PA13</td><td>46</td><td>I/O</td><td>5VT</td><td>Default: JTMS, SWDIORemap: PA13</td></tr><tr><td>VSS_2</td><td>47</td><td>P</td><td></td><td>Default: VSS_2</td></tr><tr><td>VDD_2</td><td>48</td><td>P</td><td></td><td>Default: VDD_2</td></tr><tr><td>PA14</td><td>49</td><td>I/O</td><td>5VT</td><td>Default: JTCK, SWCLKRemap: PA14</td></tr><tr><td>PA15</td><td>50</td><td>I/O</td><td>5VT</td><td>Default: JTDIAlternate:SPI2_NSS,I2S2_WSRemap: TIMER1_CH0,TIMER1_ETI,PA15,SPI0_NSS</td></tr><tr><td>PC10</td><td>51</td><td>I/O</td><td>5VT</td><td>Default: PC10Alternate: UART3_TX, SDIO_D2(5)</td></tr><tr><td></td><td></td><td></td><td></td><td>Remap:USART2_TX, SPI2_SCK, I2S2_CK</td></tr><tr><td>PC11</td><td>52</td><td>I/O</td><td>5VT</td><td>Default: PC11Alternate: UART3_RX, SDIO_D3(5)Remap:USART2_RX, SPI2_MISO</td></tr><tr><td>PC12</td><td>53</td><td>I/O</td><td>5VT</td><td>Default: PC12Alternate: UART4_TX, SDIO_CK(5)Remap:USART2_CK, SPI2_MOSI, I2S2_SD</td></tr><tr><td>PD2</td><td>54</td><td>I/O</td><td>5VT</td><td>Default: PD2Alternate: TIMER2_ETI, SDIO_CMD(5), UART4_RX</td></tr><tr><td>PB3</td><td>55</td><td>I/O</td><td>5VT</td><td>Default: JTDOAlternate:SPI2_SCK, I2S2_CKRemap: PB3, TRACESWO, TIMER1_CH1, SPI0_SCK</td></tr><tr><td>PB4</td><td>56</td><td>I/O</td><td>5VT</td><td>Default: NJTRSTAlternate: SPI2_MISORemap: TIMER2_CH0, PB4, SPI0_MISO</td></tr><tr><td>PB5</td><td>57</td><td>I/O</td><td></td><td>Default: PB5Alternate: I2C0_SMBA, SPI2_MOSI, I2S2_SDRemap: TIMER2_CH1, SPI0_MOSI</td></tr><tr><td>PB6</td><td>58</td><td>I/O</td><td>5VT</td><td>Default: PB6Alternate: I2C0_SCL, TIMER3_CH0Remap:USART0_TX, SPI0_IO2</td></tr><tr><td>PB7</td><td>59</td><td>I/O</td><td>5VT</td><td>Default: PB7Alternate: I2C0_SDA, TIMER3_CH1Remap:USART0_RX, SPI0_IO3</td></tr><tr><td>BOOT0</td><td>60</td><td>I</td><td></td><td>Default: BOOT0</td></tr><tr><td>PB8</td><td>61</td><td>I/O</td><td>5VT</td><td>Default: PB8Alternate: TIMER3_CH2, SDIO_D4(5), TIMER9_CH0(3)Remap: I2C0_SCL, CAN0_RX</td></tr><tr><td>PB9</td><td>62</td><td>I/O</td><td>5VT</td><td>Default: PB9Alternate: TIMER3_CH3, SDIO_D5(5), TIMER10_CH0(3)Remap: I2C0_SDA, CAN0_TX</td></tr><tr><td>VSS_3</td><td>63</td><td>P</td><td></td><td>Default: VSS_3</td></tr><tr><td>VDD_3</td><td>64</td><td>P</td><td></td><td>Default: VDD_3</td></tr></table>

# Notes:

(1)Type: $| =$ input, $\mathsf { O } =$ output, $\mathsf { P } =$ power. 

(2)I/O Level: $5 \mathsf { V T } = 5 \mathsf { V }$ tolerant. 

(3)Functions are available in GD32F303RG/I/K devices. 

(4)PD0/PD1 cannot be used for EXTI in this package. 

(5)Functions cannot be available in GD32F303RB devices. 

# 2.6.4. GD32F303Cx LQFP48/QFN48 pin definitions


Table 2-7. GD32F303Cx LQFP48/QFN48 pin definitions


<table><tr><td>Pin Name</td><td>Pins</td><td>Pin Type(1)</td><td>I/O Level(2)</td><td>Functions description</td></tr><tr><td>VBAT</td><td>1</td><td>P</td><td></td><td>Default: VBAT</td></tr><tr><td>PC13-TAMPER-RTC</td><td>2</td><td>I/O</td><td></td><td>Default: PC13Alternate: TAMPER-RTC</td></tr><tr><td>PC14-OSC32IN</td><td>3</td><td>I/O</td><td></td><td>Default: PC14Alternate: OSC32IN</td></tr><tr><td>PC15-OSC32OUT</td><td>4</td><td>I/O</td><td></td><td>Default: PC15Alternate: OSC32OUT</td></tr><tr><td>OSCIN</td><td>5</td><td>I</td><td></td><td>Default: OSCINRemap: PD0(4)</td></tr><tr><td>OSCOUT</td><td>6</td><td>O</td><td></td><td>Default: OSCOUTRemap: PD1(4)</td></tr><tr><td>NRST</td><td>7</td><td>I/O</td><td></td><td>Default: NRST</td></tr><tr><td>VSSA</td><td>8</td><td>P</td><td></td><td>Default: VSSA</td></tr><tr><td>VDDA</td><td>9</td><td>P</td><td></td><td>Default: VDDA</td></tr><tr><td>PA0-WKUP</td><td>10</td><td>I/O</td><td></td><td>Default: PA0Alternate: WKUP,USART1_CTS,ADC012_IN0, TIMER1_CH0, TIMER1_ETI, TIMER4_CH0</td></tr><tr><td>PA1</td><td>11</td><td>I/O</td><td></td><td>Default: PA1Alternate:USART1_RTS, ADC012_IN1, TIMER1_CH1, TIMER4_CH1</td></tr><tr><td>PA2</td><td>12</td><td>I/O</td><td></td><td>Default: PA2Alternate:USART1_TX, ADC012_IN2, TIMER1_CH2, TIMER4_CH2, TIMER8_CH0(3), SPI0_IO2</td></tr><tr><td>PA3</td><td>13</td><td>I/O</td><td></td><td>Default: PA3Alternate:USART1_RX, ADC012_IN3, TIMER1_CH3, TIMER4_CH3, TIMER8_CH1(3), SPI0_IO3</td></tr><tr><td>PA4</td><td>14</td><td>I/O</td><td></td><td>Default: PA4Alternate:SPI0_NSS,USART1_CK, ADC01_IN4, DAC0_OUT0Remap:SPI2_NSS, I2S2_WS</td></tr><tr><td>PA5</td><td>15</td><td>I/O</td><td></td><td>Default: PA5Alternate:SPI0_SCK, ADC01_IN5, DAC0_OUT1</td></tr><tr><td>PA6</td><td>16</td><td>I/O</td><td></td><td>Default: PA6Alternate:SPI0_MISO, ADC01_IN6, TIMER2_CH0, TIMER12_CH0(3)Remap: TIMER0_BRKIN</td></tr><tr><td>PA7</td><td>17</td><td>I/O</td><td></td><td>Default: PA7Alternate: SPI0_MOSI, ADC01_IN7, TIMER2_CH1, TIMER13_CH0(3)Remap: TIMER0_CH0_ON</td></tr><tr><td>PB0</td><td>18</td><td>I/O</td><td></td><td>Default: PB0Alternate: ADC01_IN8, TIMER2_CH2Remap: TIMER0_CH1_ON</td></tr><tr><td>PB1</td><td>19</td><td>I/O</td><td></td><td>Default: PB1Alternate: ADC01_IN9, TIMER2_CH3Remap: TIMER0_CH2_ON</td></tr><tr><td>PB2</td><td>20</td><td>I/O</td><td>5VT</td><td>Default: PB2, BOOT1</td></tr><tr><td>PB10</td><td>21</td><td>I/O</td><td>5VT</td><td>Default: PB10Alternate: I2C1_SCL,USART2_TXRemap: TIMER1_CH2</td></tr><tr><td>PB11</td><td>22</td><td>I/O</td><td>5VT</td><td>Default: PB11Alternate: I2C1_SDA,USART2_RXRemap: TIMER1_CH3</td></tr><tr><td>VSS_1</td><td>23</td><td>P</td><td></td><td>Default: VSS_1</td></tr><tr><td>VDD_1</td><td>24</td><td>P</td><td></td><td>Default: VDD_1</td></tr><tr><td>PB12</td><td>25</td><td>I/O</td><td>5VT</td><td>Default: PB12Alternate: SPI1_NSS, I2C1_SMBA,USART2_CK, TIMER0_BRKIN, I2S1_WS</td></tr><tr><td>PB13</td><td>26</td><td>I/O</td><td>5VT</td><td>Default: PB13Alternate: SPI1_SCK,USART2_CTS, TIMER0_CH0_ON, I2S1_CK</td></tr><tr><td>PB14</td><td>27</td><td>I/O</td><td>5VT</td><td>Default: PB14Alternate: SPI1_MISO,USART2_RTS, TIMER0_CH1_ON, TIMER11_CH0(3)</td></tr><tr><td>PB15</td><td>28</td><td>I/O</td><td>5VT</td><td>Default: PB15Alternate: SPI1_MOSI, TIMER0_CH2_ON, I2S1_SD, TIMER11_CH1(3)</td></tr><tr><td>PA8</td><td>29</td><td>I/O</td><td>5VT</td><td>Default: PA8Alternate:USART0_CK, TIMER0_CH0, CK_OUT0, CTC_SYNC</td></tr><tr><td>PA9</td><td>30</td><td>I/O</td><td>5VT</td><td>Default: PA9Alternate:USART0_TX, TIMER0_CH1</td></tr><tr><td>PA10</td><td>31</td><td>I/O</td><td>5VT</td><td>Default: PA10Alternate:USART0_RX, TIMER0_CH2</td></tr><tr><td>PA11</td><td>32</td><td>I/O</td><td>5VT</td><td>Default: PA11Alternate:USART0_CTS, CAN0_RX, USBDM, TIMER0_CH3</td></tr><tr><td>PA12</td><td>33</td><td>I/O</td><td>5VT</td><td>Default: PA12Alternate:USART0_RTS, CAN0_TX, TIMER0_ETI,</td></tr><tr><td></td><td></td><td></td><td></td><td>USBDP</td></tr><tr><td>PA13</td><td>34</td><td>I/O</td><td>5VT</td><td>Default: JTMS, SWDIO
Remap: PA13</td></tr><tr><td>Vss_2</td><td>35</td><td>P</td><td></td><td>Default: Vss_2</td></tr><tr><td>Vdd_2</td><td>36</td><td>P</td><td></td><td>Default: Vdd_2</td></tr><tr><td>PA14</td><td>37</td><td>I/O</td><td>5VT</td><td>Default: JTCK, SWCLK
Remap: PA14</td></tr><tr><td>PA15</td><td>38</td><td>I/O</td><td>5VT</td><td>Default: JTDI
Alternate: SPI2 NSS, I2S2_WS
Remap: TIMER1_CH0, TIMER1_ETI, PA15, SPI0_NSS</td></tr><tr><td>PB3</td><td>39</td><td>I/O</td><td>5VT</td><td>Default: JTDO
Alternate:SPI2_SCK, I2S2_CK
Remap: PB3, TRACESWO, TIMER1_CH1, SPI0_SCK</td></tr><tr><td>PB4</td><td>40</td><td>I/O</td><td>5VT</td><td>Default: NJTRST
Alternate: SPI2_MISO
Remap: TIMER2_CH0, PB4, SPI0_MISO</td></tr><tr><td>PB5</td><td>41</td><td>I/O</td><td></td><td>Default: PB5
Alternate: I2C0_SMBA, SPI2_MOSI, I2S2_SD
Remap: TIMER2_CH1, SPI0_MOSI</td></tr><tr><td>PB6</td><td>42</td><td>I/O</td><td>5VT</td><td>Default: PB6
Alternate: I2C0_SCL, TIMER3_CH0
Remap:USART0_TX, SPI0_IO2</td></tr><tr><td>PB7</td><td>43</td><td>I/O</td><td>5VT</td><td>Default: PB7
Alternate: I2C0_SDA, TIMER3_CH1
Remap:USART0_RX, SPI0_IO3</td></tr><tr><td>BOOT0</td><td>44</td><td>I</td><td></td><td>Default: BOOT0</td></tr><tr><td>PB8</td><td>45</td><td>I/O</td><td>5VT</td><td>Default: PB8
Alternate: TIMER3_CH2, TIMER9_CH0(3)
Remap: I2C0_SCL, CAN0_RX</td></tr><tr><td>PB9</td><td>46</td><td>I/O</td><td>5VT</td><td>Default: PB9
Alternate: TIMER3_CH3, TIMER10_CH0(3)
Remap: I2C0_SDA, CAN0_TX</td></tr><tr><td>Vss_3</td><td>47</td><td>P</td><td></td><td>Default: Vss_3</td></tr><tr><td>Vdd_3</td><td>48</td><td>P</td><td></td><td>Default: Vdd_3</td></tr></table>

# Notes:

(1)Type: $| =$ input, $\mathsf { O } =$ output, $\mathsf { P } =$ power. 

(2)I/O Level: $5 \mathsf { V T } = 5 \mathrm { V }$ tolerant. 

(3)Functions are available in GD32F303CG devices. 

(4)PD0/PD1 cannot be used for EXTI in this package. 

# 3. Functional description

# 3.1. Arm® Cortex®-M4 core

The Arm® Cortex®-M4 processor is a high performance embedded processor with DSP instructions which allow efficient signal processing and complex algorithm execution. It brings an efficient, easy-to-use blend of control and signal processing capabilities to meet the digital signal control markets demand. The processor is highly configurable enabling a wide range of implementations from those requiring floating point operations, memory protection and powerful trace technology to cost sensitive devices requiring minimal area, while delivering outstanding computational performance and an advanced system response to interrupts. 

32-bit Arm® Cortex®-M4 processor core 

Up to 120 MHz operation frequency 

◼ Single-cycle multiplication and hardware divider 

Integrated DSP instructions 

Integrated Nested Vectored Interrupt Controller (NVIC) 

24-bit SysTick timer 

The Cortex®-M4 processor is based on the Armv7-M architecture and supports both Thumb and Thumb-2 instruction sets. Some system peripherals listed below are also provided by Cortex®-M4: 

Internal Bus Matrix connected with ICode bus, DCode bus, System bus, Private Peripheral Bus (PPB) and debug accesses (AHB-AP) 

Nested Vectored Interrupt Controller (NVIC) 

◼ Flash Patch and Breakpoint (FPB) 

◼ Data Watchpoint and Trace (DWT) 

◼ Instrument Trace Macrocell (ITM) 

Memory Protection Unit (MPU) 

Serial Wire JTAG Debug Port (SWJ-DP) 

◼ Trace Port Interface Unit (TPIU) 

◼ Floating Point Unit (FPU) 

# 3.2. On-chip memory

◼ Up to 3072 Kbytes of Flash memory, including code Flash and data Flash 

◼ Up to 96 KB of SRAM 

The Arm® Cortex®-M4 processor is structured in Harvard architecture which can use separate buses to fetch instructions and load/store data. 3072 Kbytes of inner flash at most, which includes code Flash that available for storing programs and data, and accessed (R/W) at CPU clock speed with zero wait states. An extra data Flash is also included for storing data mainly. Table 2-3. GD32F303xx memory map shows the memory of the GD32F303xx series of 

devices, including Flash, SRAM, peripheral, and other pre-defined regions. 

# 3.3. Clock, reset and supply management

◼ Internal 8 MHz factory-trimmed RC and external 4 to 32 MHz crystal oscillator 

◼ Internal 48 MHz RC oscillator 

◼ Internal 40 kHz RC calibrated oscillator and external 32.768 kHz crystal oscillator 

◼ 2.6 to 3.6 V application supply and I/Os 

Supply Supervisor: POR (Power On Reset), PDR (Power Down Reset), and low voltage detector (LVD) 

The Clock Control Unit (CCU) provides a range of oscillator and clock functions. These include internal RC oscillator and external crystal oscillator, high speed and low speed two types. Several prescalers allow the frequency configuration of the AHB and two APB domains. The maximum frequency of the two AHB domains are 120 MHz The maximum frequency of the two APB domains including APB1 is 60 MHz and APB2 is 120 MHz See Figure 2-7. GD32F303xx clock tree for details on the clock tree. 

The Reset Control Unit (RCU) controls three kinds of reset: system reset resets the processor core and peripheral IP components. Power-on reset (POR) and power-down reset (PDR) are always active, and ensures proper operation starting from/down to 2.6 V. The device remains in reset mode when VDD is below a specified threshold. The embedded low voltage detector (LVD) monitors the power supply, compares it to the voltage threshold and generates an interrupt as a warning message for leading the MCU into security. 

# Power supply schemes:

VDD range: 2.6 to 3.6 V, external power supply for I/Os and the internal regulator. Provided externally through VDD pins. 

VSSA, VDDA range: 2.6 to $3 . 6 \ V$ , external analog power supplies for ADC, reset blocks, RCs and PLL. VDDA and VSSA must be connected to VDD and VSS, respectively. 

VBAT range: 1.8 to $3 . 6 \mathrm { ~ V ~ }$ , power supply for RTC, external clock 32 kHz oscillator and backup registers (through power switch) when VDD is not present. 

# 3.4. Boot modes

At startup, boot pins are used to select one of three boot options: 

Boot from main flash memory (default) 

Boot from system memory 

Boot from on-chip SRAM 

The boot loader is located in the internal boot ROM memory (system memory). It is used to reprogram the Flash memory by using USART0 (PA9 and PA10), if devices are GD32F303C/R/V/ZG or GD32F303R/V/ZI or GD32F303V/ZK, USART1 (PA2 and PA3) is also available for boot functions. It also can be used to transfer and update the Flash memory 

code, the data and the vector table sections. In default condition, boot from bank0 of Flash memory is selected. It also supports to boot from bank1 of Flash memory by setting a bit in option bytes. 

# 3.5. Power saving modes

The MCU supports three kinds of power saving modes to achieve even lower power consumption. They are sleep mode, deep-sleep mode and standby mode. These operating modes reduce the power consumption and allow the application to achieve the best balance between the CPU operating time, speed and power consumption. 

# Sleep mode

In sleep mode, only the clock of CPU core is off. All peripherals continue to operate and any interrupt/event can wake up the system. 

# Deep-sleep mode

In deep-sleep mode, all clocks in the $1 . 2 ~ \mathsf { V }$ domain are off, and all of the high speed crystal oscillator (IRC8M, IRC48M, HXTAL) and PLL are disabled. Only the contents of SRAM and registers are retained. Any interrupt or wakeup event from EXTI lines can wake up the system from the deep-sleep mode including the 16 external lines, the RTC alarm, the LVD output, and USB wakeup. When exiting the deep-sleep mode, the IRC8M is selected as the system clock. 

# Standby mode

In standby mode, the whole 1.2V domain is power off, the LDO is shut down, and all of IRC8M, IRC48M, HXTAL and PLL are disabled. The contents of SRAM and registers (except backup registers) are lost. There are four wakeup sources for the standby mode, including the external reset from NRST pin, the RTC, the FWDG reset, and the rising edge on WKUP pin. 

# 3.6. Analog to digital converter (ADC)

◼ 12-bit SAR ADC's conversion rate is up to 2.6 MSPS 

◼ 12-bit, 10-bit, 8-bit or 6-bit configurable resolution 

◼ Hardware oversampling ratio adjustable from 2 to 256x improves resolution to 16-bit 

◼ Input voltage range: VSSA to VDDA (2.6 to 3.6 V) 

◼ Temperature sensor 

Up to three 12-bit 2.6 MSPS multi-channel ADCs are integrated in the device. It has a total of 18 multiplexed channels: 16 external channels, 1 channel for internal temperature sensor (VSENSE), and 1 channel for internal reference voltage (VREFINT). The input voltage range is between $_ { 2 . 6 \vee }$ and 3.6 V. An on-chip hardware oversampling scheme improves performance while off-loading the related computational burden from the CPU. An analog watchdog block can be used to detect the channels, which are required to remain within a specific threshold 

window. A configurable channel management block can be used to perform conversions in single, continuous, scan or discontinuous mode to support more advanced use. 

The ADC can be triggered from the events generated by the general level 0 timers (TIMERx) and the advanced timers (TIMER0 and TIMER7) with internal connection. The temperature sensor can be used to generate a voltage that varies linearly with temperature. It is internally connected to the ADC_IN16 input channel which is used to convert the sensor output voltage in a digital value. 

# 3.7. Digital to analog converter (DAC)

◼ One DAC with two channels can work independently or concurrently 

◼ 8-bit or 12-bit mode in conjunction with the DMA controller 

The two 12-bit buffered DAC channels are used to generate variable analog outputs. The DAC channels can be triggered by the timer or EXTI with DMA support. In dual DAC channel operation, conversions could be done independently or concurrently. The maximum output value of the DAC is VREFP. 

# 3.8. DMA

◼ 7 channel DMA0 controller and 5 channel DMA1 controller 

◼ Peripherals supported: Timers, ADC, SPIs, I2Cs, USARTs, DAC, I2S, SDIO 

The flexible general-purpose DMA controllers provide a hardware method of transferring data between peripherals and/or memory without intervention from the CPU, thereby freeing up bandwidth for other system functions. Three types of access method are supported: peripheral to memory, memory to peripheral, memory to memory 

Each channel is connected to fixed hardware DMA requests. The priorities of DMA channel requests are determined by software configuration and hardware channel number. Transfer size of source and destination are independent and configurable. 

# 3.9. General-purpose inputs/outputs (GPIOs)

Up to 112 fast GPIOs, all mappable on 16 external interrupt lines 

Analog input/output configurable 

Alternate function input/output configurable 

There are up to 112 general purpose I/O pins (GPIO) in GD32F303xx, named PA0 ~ PA15 and PB0 ~ PB15, PC0 ~ PC15, PD0 ~ PD15, PE0 ~ PE15, PF0-PF15, PG0-PG15 to implement logic input/output functions. Each of the GPIO ports has related control and configuration registers to satisfy the requirements of specific applications. The external interrupts on the GPIO pins of the device have related control and configuration registers in 

the Interrupt/event controller (EXTI). The GPIO ports are pin-shared with other alternative functions (AFs) to obtain maximum flexibility on the package pins. Each of the GPIO pins can be configured by software as output (push-pull or open-drain), as input (with or without pullup or pull-down) or as peripheral alternate function. Most of the GPIO pins are shared with digital or analog alternate functions. All GPIOs are high-current capable except for analog inputs. 

# 3.10. Timers and PWM generation

Two 16-bit advanced timer (TIMER0 & TIMER7), ten 16-bit general timers (TIMER1 ~ TIMER4, TIMER8 ~ TIMER13), and two 16-bit basic timer (TIMER5 & TIMER6) 

Up to 4 independent channels of PWM, output compare or input capture for each general timer and external trigger input 

16-bit, motor control PWM advanced timer with programmable dead-time generation for output match 

◼ Encoder interface controller with two inputs using quadrature decoder 

◼ 24-bit SysTick timer down counter 

◼ 2 watchdog timers (Free watchdog timer and window watchdog timer) 

The advanced timer (TIMER0 & TIMER7) can be used as a three-phase PWM multiplexed on 6 channels. It has complementary PWM outputs with programmable dead-time generation. It can also be used as a complete general timer. The 4 independent channels can be used for input capture, output compare, PWM generation (edge-aligned or center-aligned counting modes) and single pulse mode output. If configured as a general 16-bit timer, it has the same functions as the TIMERx timer. It can be synchronized with external signals or to interconnect with other general timers together which have the same architecture and features. 

The general timer, can be used for a variety of purposes including general time, input signal pulse width measurement or output waveform generation such as a single pulse generation or PWM output, up to 4 independent channels for input capture/output compare. TIMER1 ~ TIMER4 is based on a 16-bit auto-reload up/downcounter and a 16-bit prescaler. TIMER8 ~ TIMER13 is based on a 16-bit auto-reload upcounter and a 16-bit prescaler. The general timer also supports an encoder interface with two inputs using quadrature decoder. 

The basic timer, known as TIMER5 & TIMER6, are mainly used for DAC trigger generation. They can also be used as a simple 16-bit time base. 

The GD32F303xx have two watchdog peripherals, free watchdog timer and window watchdog timer. They offer a combination of high safety level, flexibility of use and timing accuracy. 

The free watchdog timer includes a 12-bit down-counting counter and an 8-bit prescaler, It is clocked from an independent 40 kHz internal RC and as it operates independently of the main clock, it can operate in deep-sleep and standby modes. It can be used either as a watchdog to reset the device when a problem occurs, or as a free-running timer for application timeout management. 

The window watchdog timer is based on a 7-bit down counter that can be set as free-running. It can be used as a watchdog to reset the device when a problem occurs. It is clocked from the main clock. It has an early wakeup interrupt capability and the counter can be frozen in debug mode. 

The SysTick timer is dedicated for OS, but could also be used as a standard down counter. The features are shown below: 

◼ A 24-bit down counter 

Auto reload capability 

Maskable system interrupt generation when the counter reaches 0 

Programmable clock source 

# 3.11. Real time clock (RTC)

32-bit up-counter with a programmable 20-bit prescaler 

Alarm function 

Interrupt and wakeup event 

The real time clock is an independent timer which provides a set of continuously running counters which can be used with suitable software to provide a clock calendar function, and provides an alarm interrupt and an expected interrupt. The RTC features a 32-bit programmable counter for long-term measurement using the compare register to generate an alarm. A 20-bit prescaler is used for the time base clock and is by default configured to generate a time base of 1 second from a clock at 32.768 kHz from external crystal oscillator. 

# 3.12. Inter-integrated circuit (I2C)

Up to two I2C bus interfaces can support both master and slave mode with a frequency up to 1 MHz (Fast mode plus) 

Provide arbitration function, optional PEC (packet error checking) generation and checking 

◼ Supports 7-bit and 10-bit addressing mode and general call addressing mode 

The I2C interface is an internal circuit allowing communication with an external I2C interface which is an industry standard two line serial interface used for connection to external hardware. These two serial lines are known as a serial data line (SDA) and a serial clock line (SCL). The I2C module provides several data transfer rates of up to $1 0 0 ~ { \mathsf { k H z } }$ in standard mode, up to $4 0 0 ~ \mathsf { k H z }$ in the fast mode and up to 1 MHz in the fast mode plus . The I2C module also has an arbitration detect function to prevent the situation where more than one master attempts to transmit data to the I2C bus at the same time. A CRC-8 calculator is also provided in I2C interface to perform packet error checking for I2C data. 

# 3.13. Serial peripheral interface (SPI)

一 Up to three SPI interfaces with a frequency of up to 30 MHz

Support both master and slave mode 

◼ Hardware CRC calculation and transmit automatic CRC error checking 

Quad-SPI configuration available in master mode (only in SPI0) 

The SPI interface uses 4 pins, among which are the serial data input and output lines (MISO & MOSI), the clock line (SCK) and the slave select line (NSS). Both SPIs can be served by the DMA controller. The SPI interface may be used for a variety of purposes, including simplex synchronous transfers on two lines with a possible bidirectional data line or reliable communication using CRC checking. Quad-SPI master mode is also supported in SPI0. 

# 3.14. Universal synchronous asynchronous receiver transmitter (USART)

◼ Up to three USARTs and two UARTs with operating frequency up to 7.5M Bits/s 

Supports both asynchronous and clocked synchronous serial communication modes 

一 IrDA SIR encoder and decoder support

LIN break generation and detection 

◼ USARTs support ISO 7816-3 compliant smart card interface 

The USART (USART0, USART1 and USART2) and UART (UART3 & UART4) are used to translate data between parallel and serial interfaces, provides a flexible full duplex data exchange using synchronous or asynchronous transfer. It is also commonly used for RS-232 standard communication. The USART/UART includes a programmable baud rate generator which is capable of dividing the system clock to produce a dedicated clock for the USART transmitter and receiver. The USART/UART also supports DMA function for high speed data communication except UART4. 

# 3.15. Inter-IC sound (I2S)

◼ Two I2S bus Interfaces with sampling frequency from 8 kHz to 192 kHz 

Support either master or slave mode 

The Inter-IC sound (I2S) bus provides a standard communication interface for digital audio applications by 3-wire serial lines. GD32F303xx contain two I2S-bus interfaces that can be operated with 16/32 bit resolution in master or slave mode, pin multiplexed with SPI1 and SPI2. The audio sampling frequency from 8 kHz to 192 kHz is supported. 

# 3.16. Universal serial bus full-speed device interface (USBD)

◼ One full-speed USB Interface with frequency up to 12 Mbit/s 

◼ Internal 48 MHz oscillator support crystal-less operation 

Internal main PLL for USB CLK compliantly 

The Universal Serial Bus (USB) is a 4-wire bus with 8 bidirectional endpoints. The device controller enables 12 Mbit/s data exchange with integrated transceivers. Transaction formatting is performed by the hardware, including CRC generation and checking. It supports device modes. Transaction formatting is performed by the hardware, including CRC generation and checking. The status of a completed USB transfer or error condition is indicated by status registers. An interrupt is also generated if enabled. The required precise 48 MHz clock which can be generated from the internal main PLL (the clock source must use an HXTAL crystal oscillator) or by the internal 48 MHz oscillator in automatic trimming mode that allows crystal-less operation. 

# 3.17. Controller area network (CAN)

◼ One CAN2.0B interface with communication frequency up to 1 Mbit/s 

◼ Internal main PLL for CAN CLK compliantly 

Controller area network (CAN) is a method for enabling serial communication in field bus. The CAN protocol has been used extensively in industrial automation and automotive applications. It can receive and transmit standard frames with 11-bit identifiers as well as extended frames with 29-bit identifiers. The CAN has three mailboxes for transmission and two FIFOs of three message deep for reception. It also provides 14 scalable/configurable identifier filter banks for selecting the incoming messages needed and discarding the others. 

# 3.18. Secure digital input and output card interface (SDIO)

◼ Support SD2.0/SDIO2.0/MMC4.2 host interface 

The Secure Digital Input and Output Card Interface (SDIO) provides access to external SD memory cards specifications version 2.0, SDIO card specification version 2.0 and multi-media card system specification version 4.2 with DMA supported. In addition, this interface is also compliant with CE-ATA digital protocol rev1.1. 

# 3.19. External memory controller (EXMC)

Supported external memory: SRAM, PSRAM, ROM and NOR-Flash, NAND Flash and PC card 

一 Provide ECC calculating hardware module for NAND Flash memory block

Up to 16-bit data bus 

◼ Support to interface with Motorola 6800 and Intel 8080 type LCD directly 

External memory controller (EXMC) is an abbreviation of external memory controller. It is divided in to several sub-banks for external device support, each sub-bank has its own chip selection signal but at one time, only one bank can be accessed. The EXMC support code execution from external memory except NAND Flash and PC card. The EXMC also can be configured to interface with the most common LCD module of Motorola 6800 and Intel 8080 series and reduce the system cost and complexity. 

# 3.20. Debug mode

Serial wire JTAG debug port (SWJ-DP) 

The $\mathsf { A r m } ^ { \otimes }$ SWJ-DP Interface is embedded and is a combined JTAG and serial wire debug port that enables either a serial wire debug or a JTAG probe to be connected to the target. 

# 3.21. Package and operation temperature

LQFP144 (GD32F303Zx), LQFP100 (GD32F303Vx), LQFP64 (GD32F303Rx) and LQFP48 (GD32F303Cx) 

◼ Operation temperature range: ${ } ^ { - 4 0 } { } ^ { \circ } \mathsf { C }$ to $+ 1 0 5 ^ { \circ } \mathrm { C }$ for grade 7 devices 

◼ Operation temperature range: ${ } ^ { - 4 0 } { } ^ { \circ } \mathsf { C }$ to $+ 8 5 ~ ^ { \circ } \mathsf C$ for grade 6 devices 

◼ Operation temperature range: ${ \mathfrak { - } } 2 0 ~ { } ^ { \circ } \complement$ to $+ 8 5 ~ ^ { \circ } \mathsf C$ for grade 5 devices 

# 4. Electrical characteristics

# 4.1. Absolute maximum ratings

The maximum ratings are the limits to which the device can be subjected without permanently damaging the device. Note that the device is not guaranteed to operate properly beyond the maximum ratings. Exposure to the absolute maximum rating conditions for extended periods may affect device reliability. 


Table 4-1. Absolute maximum ratings (1) (4)


<table><tr><td>Symbol</td><td>Parameter</td><td>Min</td><td>Max</td><td>Unit</td></tr><tr><td>VDD</td><td>External voltage range(2)</td><td>VSS - 0.3</td><td>VSS + 3.6</td><td>V</td></tr><tr><td>VDDA</td><td>External analog supply voltage</td><td>VSSA - 0.3</td><td>VSSA + 3.6</td><td>V</td></tr><tr><td>VBAT</td><td>External battery supply voltage</td><td>VSS - 0.3</td><td>VSS + 3.6</td><td>V</td></tr><tr><td rowspan="2">VIN</td><td>Input voltage on 5V tolerant pin(3)</td><td>VSS - 0.3</td><td>VDD + 3.6</td><td>V</td></tr><tr><td>Input voltage on other I/O</td><td>VSS - 0.3</td><td>3.6</td><td>V</td></tr><tr><td>|ΔVDDX|</td><td>Variations between different VDD power pins</td><td>—</td><td>50</td><td>mV</td></tr><tr><td>|VSSX - VSS|</td><td>Variations between different ground pins</td><td>—</td><td>50</td><td>mV</td></tr><tr><td>IIO</td><td>Maximum current for GPIO pins</td><td>—</td><td>±25</td><td>mA</td></tr><tr><td>ΣIIO</td><td>Maximum current for total GPIO pins</td><td>—</td><td>±80</td><td>mA</td></tr><tr><td rowspan="2">TA</td><td>Operating temperature range for grade 6 device</td><td>-40</td><td>+85</td><td rowspan="2">°C</td></tr><tr><td>Operating temperature range for grade 7 device</td><td>-40</td><td>+105</td></tr><tr><td rowspan="9">PD</td><td>Power dissipation at TA = 85°C of LQFP144(5)</td><td>—</td><td>820</td><td rowspan="9">mW</td></tr><tr><td>Power dissipation at TA = 85°C of LQFP100(5)</td><td>—</td><td>848</td></tr><tr><td>Power dissipation at TA = 85°C of LQFP64(5)</td><td>—</td><td>647</td></tr><tr><td>Power dissipation at TA = 85°C of LQFP48(5)</td><td>—</td><td>621</td></tr><tr><td>Power dissipation at TA = 85°C of QFN48(5)</td><td>—</td><td>1044</td></tr><tr><td>Power dissipation at TA = 105°C of LQFP100(5)</td><td>—</td><td>424</td></tr><tr><td>Power dissipation at TA = 105°C of LQFP64(5)</td><td>—</td><td>324</td></tr><tr><td>Power dissipation at TA = 105°C of LQFP48(5)</td><td>—</td><td>311</td></tr><tr><td>Power dissipation at TA = 105°C of QFN48(5)</td><td>—</td><td>522</td></tr><tr><td>TSTG</td><td>Storage temperature range</td><td>-65</td><td>+150</td><td>°C</td></tr><tr><td>TJ</td><td>Maximum junction temperature</td><td>—</td><td>125</td><td>°C</td></tr></table>


(1) Guaranteed by design, not tested in production. 



(2) All main power and ground pins should be connected to an external power source within the allowable range. 



(3) $\mathsf { V } _ { \mathbb { N } }$ maximum value cannot exceed $5 . 5 \lor$ 



(4) It is recommended that $\mathsf { V } _ { \mathsf { D D } }$ and $\mathsf { V } _ { \mathsf { D D A } }$ are powered by the same source. The maximum difference between $\mathsf { V } _ { \mathsf { D } \mathsf { D } }$ and $V _ { \mathsf { D D A } }$ does not exceed $3 0 0 ~ \mathsf { m V }$ during power-up and operation. 



(5) For grade 6 devices, the parameter of ${ \sf T } _ { \sf A } { = } 8 5 ^ { \circ } { \sf C }$ , For grade 7 devices, the parameter of $\mathsf { T } _ { \mathsf { A } } { = } 1 0 5 ^ { \circ } \mathsf { C }$ 


# 4.2. Operating conditions characteristics


Table 4-2. DC operating conditions


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min(1)</td><td>Typ</td><td>Max(1)</td><td>Unit</td></tr><tr><td>VDD</td><td>Supply voltage</td><td>—</td><td>2.6</td><td>3.3</td><td>3.6</td><td>V</td></tr><tr><td>VDDA</td><td>Analog supply voltage</td><td>Same as VDD</td><td>2.6</td><td>3.3</td><td>3.6</td><td>V</td></tr><tr><td>VBAT</td><td>Battery supply voltage</td><td>—</td><td>1.8(2)</td><td>—</td><td>3.6</td><td>V</td></tr></table>


(1) Based on characterization, not tested in production. 



(2) In the application which $\mathsf { V } _ { \mathsf { B A T } }$ supply the backup domains, if the $\mathsf { V } _ { \mathsf { B A T } }$ voltage drops below the minimum value, when $\mathsf { V } _ { \mathsf { D } \mathsf { D } }$ is powered on again, it is necessary to refresh the registers of backup domains and enable LXTAL again. 



Figure 4-1. Recommended power supply decoupling capacitors(1)(2)


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/dd6691ab99de5003f1ce44ab246e989c6dfb1f79c583d65d187488bcb2dfe227.jpg)



(1) The VREFP and VREFN pins are only available on no less than 100-pin packages, or else the VREFP and VREFN pins are not available and internally connected to VDDA and VSSA pins. More details refer to AN053 GD32F30xGD32F403 Hardware Development Guide.



(2) All decoupling capacitors need to be as close as possible to the pins on the PCB board.



Table 4-3. Clock frequency(1)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Max</td><td>Unit</td></tr><tr><td>fHCLK</td><td>AHB clock frequency</td><td>—</td><td>—</td><td>120</td><td>MHz</td></tr><tr><td>fAPB1</td><td>APB1 clock frequency</td><td>—</td><td>—</td><td>60</td><td>MHz</td></tr><tr><td>fAPB2</td><td>APB2 clock frequency</td><td>—</td><td>—</td><td>120</td><td>MHz</td></tr></table>


(1) Guaranteed by design, not tested in production. 



Table 4-4. Operating conditions at Power up/ Power down(1)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Max</td><td>Unit</td></tr><tr><td rowspan="2">tVDD</td><td>VDDrise time rate</td><td rowspan="2">—</td><td>0</td><td>∞</td><td rowspan="2">μs/V</td></tr><tr><td>VDDfall time rate</td><td>20</td><td>∞</td></tr></table>

(1) Guaranteed by design, not tested in production. 


Table 4-5. Start-up timings of Operating conditions(1)(2)(3)



(1) Based on characterization, not tested in production. 


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>tstart-up</td><td>Start-up time</td><td>Code area in FLASH = 256 KB</td><td>80</td><td>140</td><td>205</td><td>ms</td></tr></table>


(2) Unless otherwise specified, all values given for ${ \mathsf T } _ { \mathsf A }$ and test result is mean value. 


(1) Guaranteed by design, not tested in production. 


(3) When System Clock is less than 4 MHz, an external source is used, and the HXTAL bypass function is needed, no PLL. 


(2) After power-up, the start-up time is the time between the rising edge of NRST high and the main function. 


(4) When System Clock is greater than 8 MHz, a crystal 8MHz is used, and the HXTAL bypass function is closed, using PLL. 


(3) PLL is off. 


(5) When analog peripheral blocks such as ADCs, DACs, HXTAL, LXTAL, IRC8M, or IRC40K are ON, an additional power consumption should be considered. 



(6) All GPIOs are configured as analog mode except standby mode. 



Table 4-6. Power saving mode wakeup timings characteristics(1)


<table><tr><td>Symbol</td><td colspan="2">Parameter</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>tSleep(2)</td><td colspan="2">Wakeup from Sleep mode</td><td>—</td><td>1.7</td><td>—</td><td rowspan="3">μs</td></tr><tr><td rowspan="2">tDeep-sleep(2)</td><td colspan="2">Wakeup from Deep-sleep mode (LDO On)</td><td>—</td><td>3.1</td><td>—</td></tr><tr><td colspan="2">Wakeup from Deep-sleep mode (LDO in low power mode)</td><td>—</td><td>3.1</td><td>—</td></tr><tr><td>tStandby(3)</td><td>Wakeup from Standby mode</td><td>Code area in FLASH = 256 KB</td><td>80</td><td>140</td><td>205</td><td>ms</td></tr></table>

(1) The wakeup time is measured from the wakeup event to the point at which the application code reads the first instruction under the below conditions: $\mathsf { V } _ { \mathsf { D D } } = \mathsf { V } _ { \mathsf { D D A } } = 3 . 3 \mathsf { V }$ , IRC8M $=$ System clock $= 8$ MHz. 

(2) Based on characterization, not tested in production. 

(3) Guaranteed by design, not tested in production. 

# 4.3. Power consumption

The power measurements specified in the tables represent that code with data executing from on-chip Flash with the following specifications. 


Table 4-7. Power consumption characteristics(2)(3)(4)(5)(6)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>\( Typ^{(1)} \)</td><td>Max</td><td>Unit</td></tr><tr><td rowspan="5">\( I_{DD}+I_{DDA} \)</td><td rowspan="5">Supply current (Run mode)</td><td>\( V_{DD}=V_{DDA}=3.3 V, HXTAL=8 MHz, System clock=120 MHz, All peripherals enabled \)</td><td>—</td><td>25.0</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD}=V_{DDA}=3.3 V, HXTAL=8 MHz, System clock=120 MHz, All peripherals disabled \)</td><td>—</td><td>15.8</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD}=V_{DDA}=3.3 V, HXTAL=8 MHz, System clock=108 MHz, All peripherals enabled \)</td><td>—</td><td>22.7</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD}=V_{DDA}=3.3 V, HXTAL=8 MHz, System clock=108 MHz, All peripherals disabled \)</td><td>—</td><td>14.4</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD}=V_{DDA}=3.3 V, HXTAL=8 MHz, System clock=96 MHz, All peripherals enabled \)</td><td>—</td><td>20.3</td><td>—</td><td>mA</td></tr><tr><td rowspan="13"></td><td rowspan="12"></td><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System clock = 96MHz, All peripherals disabled \)</td><td>—</td><td>13.0</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System clock = 72MHz, All peripherals enabled \)</td><td>—</td><td>15.7</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System clock = 72MHz, All peripherals disabled \)</td><td>—</td><td>10.2</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System clock = 48MHz, All peripherals enabled \)</td><td>—</td><td>11.0</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System clock = 48MHz, All peripherals disabled \)</td><td>—</td><td>7.3</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System clock = 36MHz, All peripherals enabled \)</td><td>—</td><td>8.6</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System clock = 36MHz, All peripherals disabled \)</td><td>—</td><td>5.9</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System clock = 24MHz, All peripherals enabled \)</td><td>—</td><td>6.3</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System clock = 24MHz, All peripherals disabled \)</td><td>—</td><td>4.5</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System clock = 16MHz, All peripherals enabled \)</td><td>—</td><td>4.7</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System clock = 16MHz, All peripherals disabled \)</td><td>—</td><td>3.5</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System clock = 8MHz, All peripherals enabled \)</td><td>—</td><td>2.8</td><td>—</td><td>mA</td></tr><tr><td>Supply current (Sleep mode)</td><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 120MHz, CPU clock off, All peripherals enabled \)</td><td>—</td><td>2.3</td><td>—</td><td>mA</td></tr><tr><td rowspan="14"></td><td rowspan="14"></td><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 120MHz, CPU clock off, All peripherals disabled \)</td><td>—</td><td>6.8</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 108MHz, CPU clock off, All peripherals enabled \)</td><td>—</td><td>14.8</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 108MHz, CPU clock off, All peripherals disabled \)</td><td>—</td><td>6.3</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 96MHz, CPU clock off, All peripherals enabled \)</td><td>—</td><td>13.4</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 96MHz, CPU clock off, All peripherals disabled \)</td><td>—</td><td>5.7</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 72MHz, CPU clock off, All peripherals enabled \)</td><td>—</td><td>10.4</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 72MHz, CPU clock off, All peripherals disabled \)</td><td>—</td><td>4.7</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 48MHz, CPU clock off, All peripherals enabled \)</td><td>—</td><td>7.5</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 48MHz, CPU clock off, All peripherals disabled \)</td><td>—</td><td>3.7</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 36MHz, CPU clock off, All peripherals enabled \)</td><td>—</td><td>6.0</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 36MHz, CPU clock off, All peripherals disabled \)</td><td>—</td><td>3.1</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 24MHz, CPU clock off, All peripherals enabled \)</td><td>—</td><td>4.5</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 24MHz, CPU clock off, All peripherals disabled \)</td><td>—</td><td>2.6</td><td>—</td><td>mA</td></tr><tr><td>\( V_{DD} = V_{DDA} = 3.3V, HXTAL = 8MHz, System Clock = 16MHz, CPU clock off, All peripherals enabled \)</td><td>—</td><td>3.6</td><td>—</td><td>mA</td></tr><tr><td rowspan="10"></td><td rowspan="3"></td><td>\(V_{DD}=V_{DDA}=3.3 V\), HXTAL=8 MHz, System Clock=16 MHz, CPU clock off, All peripherals disabled</td><td>—</td><td>2.3</td><td>—</td><td>mA</td></tr><tr><td>\(V_{DD}=V_{DDA}=3.3 V\), HXTAL=8 MHz, System Clock=8 MHz, CPU clock off, All peripherals enabled</td><td>—</td><td>2.3</td><td>—</td><td>mA</td></tr><tr><td>\(V_{DD}=V_{DDA}=3.3 V\), HXTAL=8 MHz, System Clock=8 MHz, CPU clock off, All peripherals disabled</td><td>—</td><td>1.7</td><td>—</td><td>mA</td></tr><tr><td rowspan="4">Supply current (Deep-Sleep mode)</td><td>\(V_{DD}=V_{DDA}=3.3 V\), LDO in normal power and normal driver mode, IRC40K off, RTC off, All GPIOs analog mode</td><td>—</td><td>208.3</td><td>1100</td><td>μA</td></tr><tr><td>\(V_{DD}=V_{DDA}=3.3 V\), LDO in normal power and low driver mode, IRC40K off, RTC off, All GPIOs analog mode</td><td>—</td><td>184.7</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}=V_{DDA}=3.3 V\), LDO in low power and normal driver mode, IRC40K off, RTC off, All GPIOs analog mode</td><td>—</td><td>132.7</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}=V_{DDA}=3.3 V\), LDO in low power and low driver mode, IRC40K off, RTC off, All GPIOs analog mode</td><td>—</td><td>108.7</td><td>—</td><td>μA</td></tr><tr><td rowspan="3">Supply current (Standby mode)</td><td>\(V_{DD}=V_{DDA}=3.3 V\), LXTAL off, IRC40K on, RTC on</td><td>—</td><td>3.2</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}=V_{DDA}=3.3 V\), LXTAL off, IRC40K on, RTC off</td><td>—</td><td>3.1</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}=V_{DDA}=3.3 V\), LXTAL off, IRC40K off, RTC off</td><td>—</td><td>2.7</td><td>22</td><td>μA</td></tr><tr><td rowspan="5">\(I_{BAT}\)</td><td rowspan="5">Battery supply current (Backup mode)</td><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}=3.6 V\), LXTAL on with external crystal, RTC on, LXTAL High driving</td><td>—</td><td>1.7</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}=3.3 V\), LXTAL on with external crystal, RTC on, LXTAL High driving</td><td>—</td><td>1.6</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}=2.6 V\), LXTAL on with external crystal, RTC on, LXTAL High driving</td><td>—</td><td>1.5</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}=1.8 V\), LXTAL on with external crystal, RTC on, LXTAL High driving</td><td>—</td><td>1.4</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}=3.6 V\), LXTAL on with external crystal, RTC on, LXTAL Medium High driving</td><td>—</td><td>1.3</td><td>—</td><td>μA</td></tr><tr><td rowspan="11"></td><td rowspan="11"></td><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}\)=3.3 V,LXTAL on with external crystal, RTC on,LXTAL Medium High driving</td><td>—</td><td>1.2</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}\)=2.6 V,LXTAL on with external crystal, RTC on,LXTAL Medium High driving</td><td>—</td><td>1.1</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}\)=1.8 V,LXTAL on with external crystal, RTC on,LXTAL Medium High driving</td><td>—</td><td>1.1</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}\)=3.6 V,LXTAL on with external crystal, RTC on,LXTAL Medium Low driving</td><td>—</td><td>0.9</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}\)=3.3 V,LXTAL on with external crystal, RTC on,LXTAL Medium Low driving</td><td>—</td><td>0.9</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}\)=2.6 V,LXTAL on with external crystal, RTC on,LXTAL Medium Low driving</td><td>—</td><td>0.8</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}\)=1.8 V,LXTAL on with external crystal, RTC on,LXTAL Medium Low driving</td><td>—</td><td>0.7</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}\)=3.6 V,LXTAL on with external crystal, RTC on,LXTAL Low driving</td><td>—</td><td>0.8</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}\)=3.3 V,LXTAL on with external crystal, RTC on,LXTAL Low driving</td><td>—</td><td>0.7</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}\)=2.6 V,LXTAL on with external crystal, RTC on,LXTAL Low driving</td><td>—</td><td>0.6</td><td>—</td><td>μA</td></tr><tr><td>\(V_{DD}\) off, \(V_{DDA}\) off, \(V_{BAT}\)=1.8 V,LXTAL on with external crystal, RTC on,LXTAL Low driving</td><td>—</td><td>0.6</td><td>—</td><td>μA</td></tr></table>


Figure 4-2. Typical supply current consumption in Run mode


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/87e2a0591fd07fc9c99141ae9cfaf816c215d79660a6a0ad85672b2edc2df01c.jpg)



Figure 4-3. Typical supply current consumption in Sleep mode


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/e62e7cbf62653ee10bd183c5b8e656f96c375169bd8bb327bc756c685f9d7df9.jpg)


# 4.4. EMC characteristics

EMS (electromagnetic susceptibility) includes ESD (Electrostatic discharge, positive and negative) and FTB (Burst of Fast Transient voltage, positive and negative) testing result is given in the Table 4-8. EMS characteristics(1), based on the EMS levels and classes compliant with IEC 61000 series standard. 


Table 4-8. EMS characteristics(1)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Level/Class</td></tr><tr><td>VESD</td><td>Voltage applied to all device pins to induce a functional disturbance</td><td>VDD=3.3 V, TA=+25 °CLQFP144, fHCLK=120 MHz conforms to IEC 61000-4-2</td><td>3A</td></tr><tr><td>VFTB</td><td>Fast transient voltage burst applied to induce a functional disturbance through 100 pF on VDD and VSS pins</td><td>VDD=3.3 V, TA=+25 °CLQFP144, fHCLK=120 MHz conforms to IEC 61000-4-4</td><td>4A</td></tr></table>


(1) Based on characterization, not tested in production. 


EMI (Electromagnetic Interference) emission test result is given in the Table 4-9. EMI characteristics(1), The electromagnetic field emitted by the device are monitored while an application, executing EEMBC code, is running. The test is compliant with SAE J1752-3:2017 standard which specifies the test board and the pin loading. 


Table 4-9. EMI characteristics(1)


<table><tr><td rowspan="2">Symbol</td><td rowspan="2">Parameter</td><td rowspan="2">Conditions</td><td rowspan="2">Tested frequency band</td><td>Max vs. [fHXTAL/fHCLK]</td><td rowspan="2">Unit</td></tr><tr><td>8/120 MHz</td></tr><tr><td rowspan="3">SEMI</td><td rowspan="3">Peak level</td><td rowspan="3">VDD=3.6 V, TA=+23 °C, LQFP144, fHCLK=120 MHz, conforms to SAE J1752-3:2017</td><td>0.15 MHz to 30 MHz</td><td>5.77</td><td rowspan="3">dBμV</td></tr><tr><td>30 MHz to 130 MHz</td><td>8.76</td></tr><tr><td>130 MHz to 1 GHz</td><td>7.88</td></tr></table>


(1) Based on characterization, not tested in production. 


# 4.5. Power supply supervisor characteristics


Table 4-10. Power supply supervisor characteristics


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td rowspan="16">VLVD(1)</td><td rowspan="16">Low voltage Detector level selection</td><td>LVDT&lt;2:0&gt; = 000(rising edge)</td><td>—</td><td>2.14</td><td>—</td><td rowspan="16">V</td></tr><tr><td>LVDT&lt;2:0&gt; = 000(falling edge)</td><td>—</td><td>2.04</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 001(rising edge)</td><td>—</td><td>2.29</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 001(falling edge)</td><td>—</td><td>2.17</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 010(rising edge)</td><td>—</td><td>2.43</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 010(falling edge)</td><td>—</td><td>2.32</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 011(rising edge)</td><td>—</td><td>2.57</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 011(falling edge)</td><td>—</td><td>2.46</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 100(rising edge)</td><td>—</td><td>2.70</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 100(falling edge)</td><td>—</td><td>2.60</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 101(rising edge)</td><td>—</td><td>2.84</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 101(falling edge)</td><td>—</td><td>2.74</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 110(rising edge)</td><td>—</td><td>2.99</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 110(falling edge)</td><td>—</td><td>2.88</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 111(rising edge)</td><td>—</td><td>3.12</td><td>—</td></tr><tr><td>LVDT&lt;2:0&gt; = 111(falling edge)</td><td>—</td><td>3.02</td><td>—</td></tr><tr><td>VLVDhyst(2)</td><td>LVD hysteresis</td><td>—</td><td>—</td><td>100</td><td>—</td><td>mV</td></tr><tr><td>VPOR(1)</td><td>Power on reset threshold</td><td rowspan="4">—</td><td>—</td><td>2.4</td><td>—</td><td>V</td></tr><tr><td>VPDR(1)</td><td>Power down reset threshold</td><td>—</td><td>1.8</td><td>—</td><td>V</td></tr><tr><td>VPDRhyst(2)</td><td>PDR hysteresis</td><td>—</td><td>600</td><td>—</td><td>mV</td></tr><tr><td>tRSTTEMPO(2)</td><td>Reset temporization</td><td>—</td><td>2.43</td><td>—</td><td>ms</td></tr></table>


(1) Based on characterization, not tested in production. 



(2) Guaranteed by design, not tested in production. 


# 4.6. Electrical sensitivity

The device is strained in order to determine its performance in terms of electrical sensitivity. Electrostatic discharges (ESD) are applied directly to the pins of the sample. Static latch-up 

(LU) test is based on the two measurement methods. 


Table 4-11. ESD characteristics(1)



(1) Based on characterization, not tested in production. 


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>VESD(HBM)</td><td>Electrostatic discharge voltage (human body model)</td><td>TA=25 °C;JS-001-2017</td><td>—</td><td>—</td><td>4000</td><td>V</td></tr><tr><td>VESD(CDM)</td><td>Electrostatic discharge voltage (charge device model)</td><td>TA=25 °C;JS-002-2018</td><td>—</td><td>—</td><td>750</td><td>V</td></tr></table>


(2) Guaranteed by design, not tested in production. 



(1) Based on characterization, not tested in production. 



Table 4-12. Static latch-up characteristics(1)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td rowspan="2">LU</td><td>I-test</td><td rowspan="2">TA=25 °C; JESD78</td><td>—</td><td>—</td><td>±200</td><td>mA</td></tr><tr><td>Vsupply over voltage</td><td>—</td><td>—</td><td>5.4</td><td>V</td></tr></table>


(2) Based on characterization, not tested in production. 


# 4.7. External clock characteristics


Table 4-13. High speed external clock (HXTAL) generated from a crystal/ceramic characteristics


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>fHXTAL(1)</td><td>Crystal or ceramic frequency</td><td>2.6 V ≤ VDD ≤ 3.6 V</td><td>4</td><td>8</td><td>32</td><td>MHz</td></tr><tr><td>RF(2)</td><td>Feedback resistor</td><td>VDD = 3.3 V</td><td>—</td><td>400</td><td>—</td><td>kΩ</td></tr><tr><td>CHXTAL(2) (3)</td><td>Recommended matching capacitance on OSCIN and OSCOUT</td><td>—</td><td>—</td><td>20</td><td>30</td><td>pF</td></tr><tr><td>Ducy(HXTAL)(2)</td><td>Crystal or ceramic duty cycle</td><td>—</td><td>30</td><td>50</td><td>70</td><td>%</td></tr><tr><td>gm(2)</td><td>Oscillator transconductance</td><td>Startup</td><td>—</td><td>25</td><td>—</td><td>mA/V</td></tr><tr><td>IDDHXTAL(1)</td><td>Crystal or ceramic operating current</td><td>VDD = 3.3 V, TA = 25 °C</td><td>—</td><td>1.26</td><td>—</td><td>mA</td></tr><tr><td>tsuhxtal(1)</td><td>Crystal or ceramic startup time</td><td>VDD = 3.3 V, TA = 25 °C</td><td>—</td><td>1.8</td><td>—</td><td>ms</td></tr></table>


(1) Based on characterization, not tested in production. 



(2) Guaranteed by design, not tested in production. 



Table 4-14. High speed external clock characteristics (HXTAL in bypass mode)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>fHXTAL_ext(1)</td><td>External clock source or oscillator frequency</td><td>VDD=3.3 V</td><td>1</td><td>—</td><td>50</td><td>MHz</td></tr><tr><td>VHXTALH(2)</td><td>OSCIN input pin high level voltage</td><td>VDD=3.3 V</td><td>0.7 VDD</td><td>—</td><td>VDD</td><td>V</td></tr><tr><td>VHXTALL(2)</td><td>OSCIN input pin low level voltage</td><td></td><td>VSS</td><td>—</td><td>0.3 VDD</td><td>V</td></tr><tr><td>tH/L(HXTAL) (2)</td><td>OSCIN high or low time</td><td>—</td><td>5</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tR/F(HXTAL) (2)</td><td>OSCIN rise or fall time</td><td>—</td><td>—</td><td>—</td><td>10</td><td>ns</td></tr><tr><td>CIN(2)</td><td>OSCIN input capacitance</td><td>—</td><td>—</td><td>5</td><td>—</td><td>pF</td></tr><tr><td>Ducy(HXTAL) (2)</td><td>Duty cycle</td><td>—</td><td>40</td><td>—</td><td>60</td><td>%</td></tr></table>


(3) $C _ { \mathsf { H X T A L 1 } } = C _ { \mathsf { H X T A L 2 } } = 2 ^ { \star } ( \mathsf { C } _ { \mathsf { L O A D } } - \mathsf { C } _ { \mathsf { S } } )$ , For $\mathsf { C } _ { \mathsf { H X T A L 1 } }$ and ${ \mathsf { C } } _ { \mathsf { H X T A L 2 } }$ , it is recommended matching capacitance on OSCIN and OSCOUT. For $\mathsf { C } _ { \mathsf { L O A D } }$ , it is crystal/ceramic load capacitance, provided by the crystal or ceramic manufacturer. For ${ \sf C } _ { \sf S }$ , it is PCB and MCU pin stray capacitance. 



Table 4-15. Low speed external clock (LXTAL) generated from a crystal/ceramic characteristics


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>fLXTAL(1)</td><td>Crystal or ceramic frequency</td><td>VDD=3.3 V</td><td>—</td><td>32.768</td><td>—</td><td>kHz</td></tr><tr><td>CLXTAL(2) (3)</td><td>Recommended matching capacitance on OSC32IN and OSC32OUT</td><td>—</td><td>—</td><td>15</td><td>—</td><td>pF</td></tr><tr><td>Ducy(LXTAL)(2)</td><td>Crystal or ceramic duty cycle</td><td>—</td><td>30</td><td>—</td><td>70</td><td>%</td></tr><tr><td rowspan="4">gm(2)</td><td rowspan="4">Oscillator transconductance</td><td>Lower driving capability</td><td>—</td><td>4</td><td>—</td><td rowspan="4">μA/V</td></tr><tr><td>Medium low driving capability</td><td>—</td><td>6</td><td>—</td></tr><tr><td>Medium high driving capability</td><td>—</td><td>12</td><td>—</td></tr><tr><td>Higher driving capability</td><td>—</td><td>18</td><td>—</td></tr><tr><td rowspan="4">IDDLXTAL(1)</td><td rowspan="4">Crystal or ceramic operating current</td><td>Lower driving capability</td><td>—</td><td>0.65</td><td>—</td><td rowspan="4">μA</td></tr><tr><td>Medium low driving capability</td><td>—</td><td>0.75</td><td>—</td></tr><tr><td>Medium high driving capability</td><td>—</td><td>1.10</td><td>—</td></tr><tr><td>Higher driving capability</td><td>—</td><td>1.45</td><td>—</td></tr><tr><td>tsULXTAL(1) (4)</td><td>Crystal or ceramic startup time</td><td>—</td><td>—</td><td>1.8</td><td>—</td><td>s</td></tr></table>


(1) Based on characterization, not tested in production. 



(2) Guaranteed by design, not tested in production. 



(3) $C _ { \mathsf { L X T A L 1 } } = C _ { \mathsf { L X T A L 2 } } = 2 ^ { \star } ( C _ { \mathsf { L O A D } } - C _ { \mathsf { S } } )$ , For CLXTAL1 and CLXTAL2, it is recommended matching capacitance on OSC32IN and OSC32OUT. For $\mathsf { C } _ { \mathsf { L O A D } }$ , it is crystal/ceramic load capacitance, provided by the crystal or ceramic manufacturer. For ${ \sf C } _ { \sf S }$ , it is PCB and MCU pin stray capacitance. 



(4) tSULXTAL is the startup time measured from the moment it is enabled (by software) to the 32.768 kHz oscillator stabilization flags is SET. This value varies significantly with the crystal manufacturer. 



Table 4-16. Low speed external user clock characteristics (LXTAL in bypass mode)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>fLXTAL_ext(1)</td><td>External clock source or oscillator frequency</td><td>VDD=3.3 V</td><td>—</td><td>32.768</td><td>1000</td><td>kHz</td></tr><tr><td>VLXTALH(2)</td><td>OSC32IN input pin high level voltage</td><td>—</td><td>0.7 VDD</td><td>—</td><td>VDD</td><td rowspan="2">V</td></tr><tr><td>VLXTALL(2)</td><td>OSC32IN input pin low level voltage</td><td>—</td><td>VSS</td><td>—</td><td>0.3 VDD</td></tr><tr><td>tH/L(LXTAL) (2)</td><td>OSC32IN high or low time</td><td>—</td><td>450</td><td>—</td><td>—</td><td rowspan="2">ns</td></tr><tr><td>tR/F(LXTAL) (2)</td><td>OSC32IN rise or fall time</td><td>—</td><td>—</td><td>—</td><td>50</td></tr><tr><td>CIN(2)</td><td>OSC32IN input capacitance</td><td>—</td><td>—</td><td>5</td><td>—</td><td>pF</td></tr><tr><td>Ducy(LXTAL) (2)</td><td>Duty cycle</td><td>—</td><td>30</td><td>50</td><td>70</td><td>%</td></tr></table>


(1) Based on characterization, not tested in production. 



(2) Guaranteed by design, not tested in production. 


# 4.8. Internal clock characteristics


Table 4-17. High speed internal clock (IRC8M) characteristics


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>fIRC8M</td><td>High Speed Internal Oscillator (IRC8M) frequency</td><td>VDD=VDDA=3.3 V</td><td>—</td><td>8</td><td>—</td><td>MHz</td></tr><tr><td rowspan="4">ACCIRC8M(1)</td><td rowspan="3">IRC8M oscillator Frequency accuracy, Factory-trimmed</td><td>VDD=VDDA=3.3 V, TA=-40 °C ~ +85 °C for grade 6 devices</td><td>-2.0</td><td>—</td><td>+2.0</td><td rowspan="2">%</td></tr><tr><td>VDD=VDDA=3.3 V, TA=-40 °C ~ +105 °C for grade 7 devices</td><td>-2.1</td><td>—</td><td>+2.1</td></tr><tr><td>VDD=VDDA=3.3 V, TA=25 °C</td><td>-1.0</td><td>—</td><td>+1.0</td><td>%</td></tr><tr><td>IRC8M oscillator Frequency accuracy, User trimming step</td><td>—</td><td>—</td><td>0.5</td><td>—</td><td>%</td></tr><tr><td>DucyIRC8M(2)</td><td>IRC8M oscillator duty cycle</td><td>VDD=VDDA=3.3 V</td><td>45</td><td>50</td><td>55</td><td>%</td></tr><tr><td>IDDAIIRC8M(1)</td><td>IRC8M oscillator operating current</td><td>VDD=VDDA=3.3 V, fHCLK=fHXTAL_PLL=120 MHz</td><td>—</td><td>49</td><td>—</td><td>μA</td></tr><tr><td>tsUIIRC8M(1)</td><td>IRC8M oscillator startup time</td><td>VDD=VDDA=3.3 V, fHCLK=fHXTAL_PLL=120 MHz</td><td>—</td><td>1.9</td><td>—</td><td>μs</td></tr></table>


(1) Based on characterization, not tested in production. 



(2) Guaranteed by design, not tested in production. 



Table 4-18. Low speed internal clock (IRC40K) characteristics


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>fIRC40K(1)</td><td>Low Speed Internal oscillator (IRC40K) frequency</td><td>VDD = VDDA = 3.3 V</td><td>—</td><td>40</td><td>—</td><td>kHz</td></tr><tr><td>IDDAIIRC40K(2)</td><td>IRC40K oscillator operating current</td><td>VDD = VDDA = 3.3 V, fHCLK = fHXTAL_PLL = 120 MHz TA = 25 °C</td><td>—</td><td>0.4</td><td>—</td><td>μA</td></tr><tr><td>tsUIRC40K(2)</td><td>IRC40K oscillator startup time</td><td>VDD = VDDA = 3.3 V, fHCLK = fHXTAL_PLL = 120 MHz TA = 25 °C</td><td>—</td><td>23</td><td>—</td><td>μs</td></tr></table>


(1) Guaranteed by design, not tested in production. 



(2) Based on characterization, not tested in production. 



Table 4-19. High speed internal clock (IRC48M) characteristics


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>fIRC48M</td><td>High Speed Internal Oscillator (IRC48M) frequency</td><td>VDD=3.3 V</td><td>—</td><td>48</td><td>—</td><td>MHz</td></tr><tr><td rowspan="4">ACCIRC48M(1)</td><td rowspan="3">IRC48M oscillator Frequency accuracy, Factory-trimmed</td><td>VDD=VDDA=3.3 V, TA=-40°C~+85°C for grade 6 devices</td><td>-3.3</td><td>—</td><td>+3.3</td><td rowspan="2">%</td></tr><tr><td>VDD=VDDA=3.3 V, TA=-40°C~+105°C for grade 7 devices</td><td>-3.5</td><td>—</td><td>+3.5</td></tr><tr><td>VDD=VDDA=3.3 V, TA=25°C</td><td>-2.0</td><td>—</td><td>+2.0</td><td>%</td></tr><tr><td>IRC48M oscillator Frequency accuracy, User trimming step</td><td>—</td><td>—</td><td>0.13</td><td>—</td><td>%</td></tr><tr><td>DIRC48M(2)</td><td>IRC48M oscillator duty cycle</td><td>VDD=VDDA=3.3 V</td><td>45</td><td>50</td><td>55</td><td>%</td></tr><tr><td>IDDIAIRC48M(1)</td><td>IRC48M oscillator operating current</td><td>VDD=VDDA=3.3 V, fHCLK=fHXTAL_PLL=120 MHz</td><td>—</td><td>276</td><td>—</td><td>μA</td></tr><tr><td>tsUIIRC48M(1)</td><td>IRC48M oscillator startup time</td><td>VDD=VDDA=3.3 V, fHCLK=fHXTAL_PLL=120 MHz</td><td>—</td><td>1.5</td><td>—</td><td>μs</td></tr></table>


(1) Based on characterization, not tested in production. 



(2) Guaranteed by design, not tested in production. 


# 4.9. PLL characteristics


Table 4-20. PLL characteristics


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>fPLLIN(1)</td><td>PLL input clock frequency</td><td>—</td><td>1</td><td>—</td><td>25</td><td>MHz</td></tr><tr><td>fPLLOUT(2)</td><td>PLL output clock frequency</td><td>—</td><td>16</td><td>—</td><td>168</td><td>MHz</td></tr><tr><td>fVCO(2)</td><td>PLL VCO output clock frequency</td><td>—</td><td>32</td><td>—</td><td>344</td><td>MHz</td></tr><tr><td>tLOCK(2)</td><td>PLL lock time</td><td>—</td><td>—</td><td>—</td><td>300</td><td>μs</td></tr><tr><td>IDDA(1)</td><td>Current consumption on VDDA</td><td>VCO freq = 344 MHz</td><td>—</td><td>683</td><td>—</td><td>μA</td></tr><tr><td rowspan="2">JitterPLL(1)(3)</td><td>Cycle to cycle Jitter (rms)</td><td rowspan="2">System clock</td><td>—</td><td>35</td><td>—</td><td rowspan="2">ps</td></tr><tr><td>Cycle to cycle Jitter (peak to peak)</td><td>—</td><td>371</td><td>—</td></tr></table>


(1) Based on characterization, not tested in production. 



(2) Guaranteed by design, not tested in production. 



(3) Value given with main PLL running. 


# 4.10. Memory characteristics


Table 4-21. Flash memory characteristics(1)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min(1)</td><td>Typ(1)</td><td>Max(1)</td><td>Unit</td></tr><tr><td>PECYC</td><td>Number of guaranteed program /erase cycles before failure (Endurance)</td><td rowspan="3">—</td><td>100</td><td>—</td><td>—</td><td>kcycles</td></tr><tr><td rowspan="2">tREAD</td><td>Read time at code flash area</td><td>—</td><td>1</td><td>—</td><td rowspan="2">hclks</td></tr><tr><td>Read time at data flash area</td><td>56</td><td>—</td><td>4176</td></tr><tr><td>tRET</td><td>Data retention time</td><td>—</td><td>—</td><td>20</td><td>—</td><td>years</td></tr><tr><td>tPROG</td><td>Word programming time</td><td rowspan="6">TA range(2)</td><td>—</td><td>47.5</td><td>215</td><td>μs</td></tr><tr><td>tERASE</td><td>Page erase time</td><td>—</td><td>45</td><td>800</td><td>ms</td></tr><tr><td>tMERASE(256K)</td><td>Mass erase time</td><td>—</td><td>2</td><td>24</td><td>s</td></tr><tr><td>tMERASE(512K)</td><td>Mass erase time</td><td>—</td><td>4</td><td>48</td><td>s</td></tr><tr><td>tMERASE(1MB)</td><td>Mass erase time</td><td>—</td><td>6</td><td>72</td><td>s</td></tr><tr><td>tMERASE(3MB)</td><td>Mass erase time</td><td>—</td><td>16</td><td>192</td><td>s</td></tr></table>


(1) Guaranteed by design and/or characterization, not $100 \%$ tested in production. 



(2) For grade 6 devices, TA range= -40°C ~ +85°C. For grade 7 devices, TA range= -40°C ~ +105°C 


# 4.11. NRST pin characteristics


Table 4-22. NRST pin characteristics


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>VIL(NRST)(1)</td><td>NRST Input low level voltage</td><td rowspan="3">VDD= VDDA= 2.6 V</td><td>-0.3</td><td>—</td><td>0.3 VDD</td><td rowspan="2">V</td></tr><tr><td>VIH(NRST)(1)</td><td>NRST Input high level voltage</td><td>0.7 VDD</td><td>—</td><td>VDD+0.3</td></tr><tr><td>Vhyst(1)</td><td>Schmidt trigger Voltage hysteresis</td><td>—</td><td>440</td><td>—</td><td>mV</td></tr><tr><td>VIL(NRST)(1)</td><td>NRST Input low level voltage</td><td rowspan="3">VDD= VDDA= 3.3 V</td><td>-0.3</td><td>—</td><td>0.3 VDD</td><td rowspan="2">V</td></tr><tr><td>VIH(NRST)(1)</td><td>NRST Input high level voltage</td><td>0.7 VDD</td><td>—</td><td>VDD+0.3</td></tr><tr><td>Vhyst(1)</td><td>Schmidt trigger Voltage hysteresis</td><td>—</td><td>450</td><td>—</td><td>mV</td></tr><tr><td>VIL(NRST)(1)</td><td>NRST Input low level voltage</td><td rowspan="3">VDD= VDDA= 3.6 V</td><td>-0.3</td><td>—</td><td>0.3 VDD</td><td rowspan="2">V</td></tr><tr><td>VIH(NRST)(1)</td><td>NRST Input high level voltage</td><td>0.7 VDD</td><td>—</td><td>VDD+0.3</td></tr><tr><td>Vhyst(1)</td><td>Schmidt trigger Voltage hysteresis</td><td>—</td><td>490</td><td>—</td><td>mV</td></tr><tr><td>Rpu(2)</td><td>Pull-up equivalent resistor</td><td>—</td><td>—</td><td>40</td><td>—</td><td>kΩ</td></tr></table>


(1) Based on characterization, not tested in production. 



(2) Guaranteed by design, not tested in production. 



Figure 4-4. Recommended external NRST pin circuit(1)


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/563f046e5100b67fab7a9cca3656496c5745c3564a9900af6a18e8ff1d6d38d2.jpg)



(1) Unless the voltage on NRST pin go below VIL(NRST) level, the device would not generate a reliable reset.


# 4.12. GPIO characteristics


Table 4-23. I/O port DC characteristics(1)(3)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td rowspan="2">\(V_{IL}\)</td><td>Standard IO Low level input voltage</td><td>2.6 V ≤\(V_{DD}\)= \(V_{DDA}\) ≤ 3.6 V</td><td>—</td><td>—</td><td>0.3 \(V_{DD}\)</td><td>V</td></tr><tr><td>5V-tolerant IO Low level input voltage</td><td>2.6 V ≤\(V_{DD}\)= \(V_{DDA}\) ≤ 3.6 V</td><td>—</td><td>—</td><td>0.3 \(V_{DD}\)</td><td>V</td></tr><tr><td rowspan="2">\(V_{IH}\)</td><td>Standard IO High level input voltage</td><td>2.6 V ≤\(V_{DD}\)= \(V_{DDA}\) ≤ 3.6 V</td><td>0.7 \(V_{DD}\)</td><td>—</td><td>—</td><td>V</td></tr><tr><td>5V-tolerant IO High</td><td>2.6 V ≤\(V_{DD}\)= \(V_{DDA}\) ≤ 3.6 V</td><td>0.7 \(V_{DD}\)</td><td>—</td><td>—</td><td>V</td></tr></table>

<table><tr><td>Symbol</td><td colspan="2">Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td></td><td colspan="2">level input voltage</td><td></td><td></td><td></td><td></td><td></td></tr><tr><td rowspan="2">RPU(2)</td><td rowspan="2">Internal pull-up resistor</td><td>All pins</td><td>VIN=VSS</td><td>34.7</td><td>40</td><td>46.2</td><td rowspan="2">kΩ</td></tr><tr><td>PA10</td><td>—</td><td>8.9</td><td>10</td><td>12.3</td></tr><tr><td rowspan="2">RPD(2)</td><td rowspan="2">Internal pull-down resistor</td><td>All pins</td><td>VIN=VDD</td><td>30.5</td><td>40</td><td>51</td><td rowspan="2">kΩ</td></tr><tr><td>PA10</td><td>—</td><td>8.0</td><td>10</td><td>13.9</td></tr><tr><td colspan="8">IO_Speed:level 3</td></tr><tr><td rowspan="6">VOL</td><td colspan="2" rowspan="3">Low level output voltage for an IO Pin (IIO=+8 mA)</td><td>VDD=2.6 V</td><td>—</td><td>0.129</td><td>—</td><td rowspan="12">V</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>0.121</td><td>—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>0.118</td><td>—</td></tr><tr><td colspan="2" rowspan="3">Low level output voltage for an IO Pin (IIO=+20 mA)</td><td>VDD=2.6 V</td><td>—</td><td>0.339</td><td>—</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>0.306</td><td>—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>0.300</td><td>—</td></tr><tr><td rowspan="6">VOH</td><td colspan="2" rowspan="3">High level output voltage for an IO Pin (IIO=+8 mA)</td><td>VDD=2.6 V</td><td>—</td><td>2.435</td><td>—</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>3.157</td><td>—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>3.462</td><td>—</td></tr><tr><td colspan="2" rowspan="3">High level output voltage for an IO Pin (IIO=+20 mA)</td><td>VDD=2.6 V</td><td>—</td><td>2.171</td><td>—</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>2.930</td><td>—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>3.245</td><td>—</td></tr><tr><td colspan="8">IO_Speed:level 2</td></tr><tr><td rowspan="6">VOL</td><td colspan="2" rowspan="3">Low level output voltage for an IO Pin (IIO=+8 mA)</td><td>VDD=2.6 V</td><td>—</td><td>0.177</td><td>—</td><td rowspan="12">V</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>0.161</td><td>—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>0.160</td><td>—</td></tr><tr><td colspan="2" rowspan="3">Low level output voltage for an IO Pin (IIO=+20 mA)</td><td>VDD=2.6 V</td><td>—</td><td>0.469</td><td>—</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>0.414</td><td>—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>0.406</td><td>—</td></tr><tr><td rowspan="6">VOH</td><td colspan="2" rowspan="3">High level output voltage for an IO Pin (IIO=+8 mA)</td><td>VDD=2.6 V</td><td>—</td><td>2.375</td><td>—</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>3.106</td><td>—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>3.413</td><td>—</td></tr><tr><td colspan="2" rowspan="3">High level output voltage for an IO Pin (IIO=+20 mA)</td><td>VDD=2.6 V</td><td>—</td><td>1.996</td><td>—</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>2.796</td><td>—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>3.122</td><td>—</td></tr><tr><td colspan="8">IO_Speed:level 1</td></tr><tr><td rowspan="6">VOL</td><td colspan="2" rowspan="3">Low level output voltage for an IO Pin (IIO=+8 mA)</td><td>VDD=2.6 V</td><td>—</td><td>0.298</td><td>—</td><td rowspan="7">V</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>0.267</td><td>—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>0.262</td><td>—</td></tr><tr><td colspan="2" rowspan="3">Low level output voltage for an IO Pin (IIO=+16 mA)</td><td>VDD=2.6 V</td><td>—</td><td>0.662</td><td>—</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>0.559</td><td>—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>0.541</td><td>—</td></tr><tr><td>VOH</td><td colspan="2">High level output</td><td>VDD=2.6 V</td><td>—</td><td>2.210</td><td>—</td></tr><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td colspan="2">Unit</td></tr><tr><td rowspan="5"></td><td rowspan="2">voltage for an IO Pin(IIO = +8 mA)</td><td>VDD=3.3 V</td><td>—</td><td>2.973</td><td>—</td><td colspan="2" rowspan="5"></td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>3.288</td><td colspan="2">—</td></tr><tr><td rowspan="3">High level output voltage for an IO Pin(IIO = +16 mA)</td><td>VDD=2.6 V</td><td>—</td><td>1.703</td><td colspan="2">—</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>2.603</td><td colspan="2">—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>2.942</td><td colspan="2">—</td></tr><tr><td colspan="8">IO_Speed:level 0</td></tr><tr><td rowspan="6">VOL</td><td rowspan="3">Low level output voltage for an IO Pin(IIO = +1 mA)</td><td>VDD=2.6 V</td><td>—</td><td>0.172</td><td>—</td><td colspan="2" rowspan="12">V</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>0.151</td><td colspan="2">—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>0.147</td><td colspan="2">—</td></tr><tr><td rowspan="3">Low level output voltage for an IO Pin(IIO = +4 mA)</td><td>VDD=2.6 V</td><td>—</td><td>0.845</td><td colspan="2">—</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>0.664</td><td colspan="2">—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>0.631</td><td colspan="2">—</td></tr><tr><td rowspan="6">VOH</td><td rowspan="3">High level output voltage for an IO Pin(IIO = +1 mA)</td><td>VDD=2.6 V</td><td>—</td><td>2.371</td><td colspan="2">—</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>3.107</td><td colspan="2">—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>3.414</td><td colspan="2">—</td></tr><tr><td rowspan="3">High level output voltage for an IO Pin(IIO = +4 mA)</td><td>VDD=2.6 V</td><td>—</td><td>1.394</td><td colspan="2">—</td></tr><tr><td>VDD=3.3 V</td><td>—</td><td>2.457</td><td colspan="2">—</td></tr><tr><td>VDD=3.6 V</td><td>—</td><td>2.813</td><td colspan="2">—</td></tr></table>


(1) Based on characterization, not tested in production. 



(2) Guaranteed by design, not tested in production. 



(3) All pins except PC13 / PC14 / PC15. Since PC13 to PC15 are supplied through the Power Switch, which can only be obtained by a small current (typical source capability:3 mA shared between these IOs, but sink capability is same as other IO), the speed of GPIOs PC13 to PC15 should not exceed 2 MHz when they are in output mode(maximum load: 30 pF). 



Table 4-24. I/O port AC characteristics(1)(2)(4)(5)


<table><tr><td>GPIOx_MDy[1:0] bit value(3)</td><td>Parameter</td><td>Conditions</td><td>Max</td><td>Unit</td></tr><tr><td rowspan="3">GPIOx_CTL-&gt;MDy[1:0]=10
(IO_Speed = 2MHz)</td><td rowspan="3">TRise/TFall</td><td>2.6 ≤ VDD ≤ 3.6 V, CL = 10 pF</td><td>34</td><td rowspan="3">ns</td></tr><tr><td>2.6 ≤ VDD ≤ 3.6 V, CL = 30 pF</td><td>46</td></tr><tr><td>2.6 ≤ VDD ≤ 3.6 V, CL = 50 pF</td><td>56</td></tr><tr><td rowspan="3">GPIOx_CTL-&gt;MDy[1:0] = 01
(IO_Speed = 10MHz)</td><td rowspan="3">TRise/TFall</td><td>2.6 ≤ VDD ≤ 3.6 V, CL = 10 pF</td><td>3</td><td rowspan="3">ns</td></tr><tr><td>2.6 ≤ VDD ≤ 3.6 V, CL = 30 pF</td><td>5</td></tr><tr><td>2.6 ≤ VDD ≤ 3.6 V, CL = 50 pF</td><td>6</td></tr><tr><td rowspan="3">GPIOx_CTL-&gt;MDy[1:0]=11
(IO_Speed = 50MHz)</td><td rowspan="3">TRise/TFall</td><td>2.6 ≤ VDD ≤ 3.6 V, CL = 10 pF</td><td>1.9</td><td rowspan="3">ns</td></tr><tr><td>2.6 ≤ VDD ≤ 3.6 V, CL = 30 pF</td><td>2.9</td></tr><tr><td>2.6 ≤ VDD ≤ 3.6 V, CL = 50 pF</td><td>4</td></tr><tr><td rowspan="3">GPIOx_CTL-&gt;MDy[1:0]=11 and
GPIOx_SPDy=1
(IO_Speed = MAX)</td><td rowspan="3">TRise/TFall</td><td>2.6 ≤ VDD ≤ 3.6 V, CL = 10 pF</td><td>1.8</td><td rowspan="3">ns</td></tr><tr><td>2.6 ≤ VDD ≤ 3.6 V, CL = 30 pF</td><td>2.7</td></tr><tr><td>2.6 ≤ VDD ≤ 3.6 V, CL = 50 pF</td><td>3.7</td></tr></table>


(1) Based on characterization, not tested in production. 



(2) Unless otherwise specified, all test results given for $\mathsf { T } _ { \mathsf { A } } = 2 5 \mathrm { ~ \textdegree C }$ . 



(3) The I/O speed is configured using the GPIOx_CTL $- >$ MDy[1:0] bits. Refer to the GD32F30x user manual which is selected to set the GPIO port output speed. 



(4) Only for reference, Depending on user’s design. 


(5) Max frequency is defined when the sum of rise time plus the fall time is less than 2/3 cycle and maximum frequency cannot exceed 120 MHz. 

# 4.13. ADC characteristics


Table 4-25. ADC characteristics


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>VDDA(1)</td><td>Operating voltage</td><td>—</td><td>2.6</td><td>3.3</td><td>3.6</td><td>V</td></tr><tr><td>VIN(1)</td><td>ADC input voltage range</td><td>—</td><td>0</td><td>—</td><td>VREFP</td><td>V</td></tr><tr><td>VREFP(2) (3)</td><td>Positive Reference Voltage</td><td>—</td><td>2.6</td><td>—</td><td>VDDA</td><td>V</td></tr><tr><td>VREFN(2)</td><td>Negative Reference Voltage</td><td>—</td><td>—</td><td>VSSA</td><td>—</td><td>V</td></tr><tr><td>fADC(1)</td><td>ADC clock</td><td>—</td><td>0.1</td><td>—</td><td>40</td><td>MHz</td></tr><tr><td rowspan="4">fS(1)</td><td rowspan="4">Sampling rate</td><td>12-bit</td><td>0.007</td><td>—</td><td>2.86</td><td rowspan="4">MSP S</td></tr><tr><td>10-bit</td><td>0.008</td><td>—</td><td>3.33</td></tr><tr><td>8-bit</td><td>0.01</td><td>—</td><td>4</td></tr><tr><td>6-bit</td><td>0.012</td><td>—</td><td>5</td></tr><tr><td>VAIN(1)</td><td>Analog input voltage</td><td>16 external; 2 internal</td><td>0</td><td>—</td><td>VDDA</td><td>V</td></tr><tr><td>RAIN(2)</td><td>External input impedance</td><td>See Equation 1</td><td>—</td><td>—</td><td>24.17</td><td>kΩ</td></tr><tr><td>RADC(2)</td><td>Input sampling switch resistance</td><td>—</td><td>—</td><td>—</td><td>0.4</td><td>kΩ</td></tr><tr><td>CADC(2)</td><td>Input sampling capacitance</td><td>No pin/pad capacitance included</td><td>—</td><td>3.6</td><td>—</td><td>pF</td></tr><tr><td>tCAL(2)</td><td>Calibration time</td><td>fADC = 40 MHz</td><td>—</td><td>3.275</td><td>—</td><td>μs</td></tr><tr><td>ts(2)</td><td>Sampling time</td><td>fADC = 40 MHz</td><td>0.0375</td><td>—</td><td>5.99</td><td>μs</td></tr><tr><td rowspan="4">tCONV(2)</td><td rowspan="4">Total conversion time(including sampling time)</td><td>12-bit</td><td>—</td><td>14</td><td>—</td><td rowspan="4">1/fADC</td></tr><tr><td>10-bit</td><td>—</td><td>12</td><td>—</td></tr><tr><td>8-bit</td><td>—</td><td>10</td><td>—</td></tr><tr><td>6-bit</td><td>—</td><td>8</td><td>—</td></tr><tr><td>tsU(2)</td><td>Startup time</td><td>—</td><td>—</td><td>—</td><td>1</td><td>μs</td></tr></table>


(1) Based on characterization, not tested in production. 



(2) Guaranteed by design, not tested in production. 



(3) VREFP should always be equal to or less than $\mathsf { V } _ { \mathsf { D D A } } ,$ , especially during power up. 


Equation 1: RAIN max formula $\begin{array} { r } { \mathrm { R } _ { \mathrm { A I N } } < \frac { \mathrm { T } _ { s } } { \mathrm { f } _ { \mathrm { A D C } ^ { * } } \mathrm { C } _ { \mathrm { A D C } ^ { * } } \mathrm { l n } ( 2 ^ { \mathrm { N + 2 } } ) } - \mathrm { R } _ { \mathrm { A D C } } } \end{array}$ 

The formula above (Equation 1) is used to determine the maximum external impedance allowed for an error below 1/4 of LSB. Here $N = 1 2$ (from 12-bit resolution). 


Table 4-26. ADC RAIN max for fADC = 40 MHz


<table><tr><td>Ts(cycles)</td><td>ts(μs)(1)</td><td>RAIN max (kΩ)</td></tr><tr><td>1.5</td><td>0.0375</td><td>0.115</td></tr><tr><td>7.5</td><td>0.1875</td><td>2.177</td></tr><tr><td>13.5</td><td>0.3375</td><td>4.239</td></tr><tr><td>28.5</td><td>0.7125</td><td>9.393</td></tr><tr><td>41.5</td><td>1.0375</td><td>13.861</td></tr><tr><td>55.5</td><td>1.3875</td><td>18.672</td></tr><tr><td>71.5</td><td>1.7875</td><td>24.17</td></tr><tr><td>239.5</td><td>5.9875</td><td>N/A</td></tr></table>

(1) For channels of internal temperature sensor (VSENSE) and internal reference voltage (VREFINT), sampling time not less than 17.1us will be recommended. 

(2) Extra internal capacitors (such as pin capacitors, etc.) need to be considered when calculating the actual RAIN. Here we take typical value of 3.9pF for the extra internal capacitance. 


Table 4-27. ADC dynamic accuracy at fADC $=$ 14 MHz(1)


<table><tr><td>Symbol</td><td>Parameter</td><td>Test conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>ENOB</td><td>Effective number of bits</td><td>fADC = 14 MHz</td><td>—</td><td>11</td><td>—</td><td>bits</td></tr><tr><td>SNDR</td><td>Signal-to-noise and distortion ratio</td><td>VDDA = VREFP = 3.3 V</td><td>—</td><td>68</td><td>—</td><td rowspan="3">dB</td></tr><tr><td>SNR</td><td>Signal-to-noise ratio</td><td>Input Frequency = 20 kHz</td><td>—</td><td>68.3</td><td>—</td></tr><tr><td>THD</td><td>Total harmonic distortion</td><td>Temperature = 25°C</td><td>—</td><td>-80</td><td>—</td></tr></table>


(1) Based on characterization, not tested in production. 



Table 4-28. ADC dynamic accuracy at fADC = 40 MHz(1)


<table><tr><td>Symbol</td><td>Parameter</td><td>Test conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>ENOB</td><td>Effective number of bits</td><td>fADC = 40 MHz</td><td>—</td><td>10.8</td><td>—</td><td>bits</td></tr><tr><td>SNDR</td><td>Signal-to-noise and distortion ratio</td><td>VDDA = VREFP = 3.3 V</td><td>—</td><td>66.8</td><td>—</td><td rowspan="3">dB</td></tr><tr><td>SNR</td><td>Signal-to-noise ratio</td><td>Input Frequency = 20 kHz</td><td>—</td><td>67.2</td><td>—</td></tr><tr><td>THD</td><td>Total harmonic distortion</td><td>Temperature = 25 °C</td><td>—</td><td>-76.1</td><td>—</td></tr></table>


(1) Based on characterization, not tested in production. 



Table 4-29. ADC static accuracy at fADC = 14 MHz(1)


<table><tr><td>Symbol</td><td>Parameter</td><td>Test conditions</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>Offset</td><td>Offset error</td><td rowspan="3">fADC = 14 MHz
VDDA = VREFP = 3.3 V</td><td>±1</td><td>—</td><td rowspan="3">LSB</td></tr><tr><td>DNL</td><td>Differential linearity error</td><td>±0.9</td><td>—</td></tr><tr><td>INL</td><td>Integral linearity error</td><td>±1</td><td>—</td></tr></table>


(1) Based on characterization, not tested in production. 


# 4.14. Temperature sensor characteristics


Table 4-30. Temperature sensor characteristics(1)


<table><tr><td>Symbol</td><td>Parameter</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>TL</td><td>VSENSE linearity with temperature</td><td>—</td><td>±2.0</td><td>—</td><td>°C</td></tr><tr><td>Avg_Slope</td><td>Average slope</td><td>—</td><td>4.5</td><td>—</td><td>mV/°C</td></tr><tr><td>V25</td><td>Voltage at 25 °C</td><td>—</td><td>1.405</td><td>—</td><td>V</td></tr><tr><td>ts_temp(2)</td><td>ADC sampling time when reading the temperature</td><td>—</td><td>17.1</td><td>—</td><td>μs</td></tr></table>


(1) Based on characterization, not tested in production. 



(2) Shortest sampling time can be determined in the application by multiple iterations. 


# 4.15. DAC characteristics


Table 4-31. DAC characteristics



(1) Based on characterization, not tested in production. 


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>VDDA(1)</td><td>Operating voltage</td><td>—</td><td>2.6</td><td>3.3</td><td>3.6</td><td>V</td></tr><tr><td>VREFP(2)</td><td>Positive Reference Voltage</td><td>—</td><td>2.6</td><td>—</td><td>VDDA</td><td>V</td></tr><tr><td>VREFN(2)</td><td>Negative Reference Voltage</td><td>—</td><td>—</td><td>VSSA</td><td>—</td><td>V</td></tr><tr><td>RLOAD(2)</td><td>Load resistance</td><td>Resistive load with buffer ON</td><td>5</td><td>—</td><td>—</td><td>kΩ</td></tr><tr><td>Ro(2)</td><td>Impedance output with buffer OFF</td><td>—</td><td>—</td><td>—</td><td>15</td><td>kΩ</td></tr><tr><td>CLOAD(2)</td><td>Load capacitance</td><td>No pin/pad capacitance included</td><td>—</td><td>—</td><td>50</td><td>pF</td></tr><tr><td>DAC_OUT min(2)</td><td>Lower DAC_OUT voltage with buffer ON</td><td>—</td><td>0.2</td><td>—</td><td>—</td><td>V</td></tr><tr><td>DAC_OUT max(2)</td><td>Higher DAC_OUT voltage with buffer ON</td><td>—</td><td>—</td><td>—</td><td>VDDA-0.2</td><td>V</td></tr><tr><td>DAC_OUT min(2)</td><td>Lower DAC_OUT voltage with buffer OFF</td><td>—</td><td>—</td><td>0.5</td><td>—</td><td>mV</td></tr><tr><td>DAC_OUT max(2)</td><td>Higher DAC_OUT voltage with buffer OFF</td><td>—</td><td>—</td><td>—</td><td>VDDA-1LSB</td><td>V</td></tr><tr><td rowspan="2">IDDA(1)</td><td rowspan="2">DAC current consumption in quiescent mode</td><td>With no load, middle code(0x800) on the input, VREFP = 3.6 V</td><td>—</td><td>330</td><td>—</td><td>μA</td></tr><tr><td>With no load, worst code(0xF1C) on the input, VREFP = 3.6 V</td><td>—</td><td>400</td><td>—</td><td>μA</td></tr><tr><td rowspan="2">IDDVREFP(1)</td><td rowspan="2">DAC current consumption in quiescent mode</td><td>With no load, middle code(0x800) on the input, VREFP = 3.6 V</td><td>—</td><td>100</td><td>—</td><td>μA</td></tr><tr><td>With no load, worst code(0xF1C) on the input, VREFP = 3.6 V</td><td>—</td><td>300</td><td>—</td><td>μA</td></tr><tr><td>DNL(1)</td><td>Differential non-linearity error</td><td>DAC in 12-bit mode</td><td>—</td><td>—</td><td>±3</td><td>LSB</td></tr><tr><td>INL(1)</td><td>Integral non-linearity</td><td>DAC in 12-bit mode</td><td>—</td><td>—</td><td>±5</td><td>LSB</td></tr><tr><td>Offset(1)</td><td>Offset error</td><td>DAC in 12-bit mode</td><td>—</td><td>—</td><td>±12</td><td>LSB</td></tr><tr><td>GE(1)</td><td>Gain error</td><td>DAC in 12-bit mode</td><td>—</td><td>—</td><td>±0.5</td><td>%</td></tr><tr><td>Tsetting(1)</td><td>Settling time</td><td>CLOAD ≤ 50 pF, RLOAD ≥ 5 kΩ</td><td>—</td><td>0.3</td><td>1</td><td>μs</td></tr><tr><td>Twakeup(2)</td><td>Wakeup from off state</td><td>—</td><td>—</td><td>5</td><td>10</td><td>μs</td></tr><tr><td>Update</td><td>Max frequency for a correct</td><td>CLOAD ≤ 50 pF, RLOAD ≥ 5 kΩ</td><td>—</td><td>—</td><td>4</td><td>MS/s</td></tr><tr><td>rate(2)</td><td>DAC_OUT change from code i to i±1LSBs</td><td></td><td></td><td></td><td></td><td></td></tr><tr><td>PSRR(2)</td><td>Power supply rejection ratio (to VDDA)</td><td>—</td><td>55</td><td>80</td><td>—</td><td>dB</td></tr></table>


(2) Guaranteed by design, not tested in production. 


# 4.16. I2C characteristics


Table 4-32. I2C characteristics(1)(2)


<table><tr><td rowspan="2">Symbol</td><td rowspan="2">Parameter</td><td rowspan="2">Conditions</td><td colspan="2">Standard mode</td><td colspan="2">Fast mode</td><td colspan="2">Fast mode plus</td><td rowspan="2">Unit</td></tr><tr><td>Min</td><td>Max</td><td>Min</td><td>Max</td><td>Min</td><td>Max</td></tr><tr><td>tsCL(H)</td><td>SCL clock high time</td><td>—</td><td>4.0</td><td>—</td><td>0.6</td><td>—</td><td>0.2</td><td>—</td><td>μs</td></tr><tr><td>tsCL(L)</td><td>SCL clock low time</td><td>—</td><td>4.7</td><td>—</td><td>1.3</td><td>—</td><td>0.5</td><td>—</td><td>μs</td></tr><tr><td>tsU(SDA)</td><td>SDA setup time</td><td>—</td><td>250</td><td>—</td><td>100</td><td>—</td><td>50</td><td>—</td><td>ns</td></tr><tr><td>tH(SDA)</td><td>SDA data hold time</td><td>—</td><td>0(3)</td><td>3450</td><td>0</td><td>900</td><td>0</td><td>450</td><td>ns</td></tr><tr><td>tR(SDA/SCL)</td><td>SDA and SCL rise time</td><td>—</td><td>—</td><td>1000</td><td>—</td><td>300</td><td>—</td><td>120</td><td>ns</td></tr><tr><td>tF(SDA/SCL)</td><td>SDA and SCL fall time</td><td>—</td><td>—</td><td>300</td><td>—</td><td>300</td><td>—</td><td>120</td><td>ns</td></tr><tr><td>tH(STA)</td><td>Start condition hold time</td><td>—</td><td>4.0</td><td>—</td><td>0.6</td><td>—</td><td>0.26</td><td>—</td><td>μs</td></tr><tr><td>tsU(STA)</td><td>Repeated Start condition setup time</td><td>—</td><td>4.7</td><td>—</td><td>0.6</td><td>—</td><td>0.26</td><td>—</td><td>μs</td></tr><tr><td>tsU(STO)</td><td>Stop condition setup time</td><td>—</td><td>4.0</td><td>—</td><td>0.6</td><td>—</td><td>0.26</td><td>—</td><td>μs</td></tr><tr><td>tBUFF</td><td>Stop to Start condition time (bus free)</td><td>—</td><td>4.7</td><td>—</td><td>1.3</td><td>—</td><td>0.5</td><td>—</td><td>μs</td></tr></table>


(1) Guaranteed by design, not tested in production. 



(2) To ensure the standard mode I2C frequency, fPCLK1 must be at least 2 MHz. To ensure the fast mode I2C frequency, fPCLK1 must be at least 4 MHz. To ensure the fast mode plus I2C frequency, fPCLK1 must be at least a multiple of 10 MHz. 



(3) The device should provide a data hold time of 300 ns at least in order to bridge the undefined region of the falling edge of SCL. 



Figure 4-5. I2C bus timing diagram


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/c9299a067128c215c54f7ece5aba9a4014b80d791c089832de984aec336f0c51.jpg)


# 4.17. SPI characteristics


Table 4-33. Standard SPI characteristics(1)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>fSCK</td><td>SCK clock frequency</td><td>—</td><td>—</td><td>—</td><td>30</td><td>MHz</td></tr><tr><td>tSCK(H)</td><td>SCK clock high time</td><td>Master mode, fPCLKx = 120 MHz, presc = 8</td><td>31.83</td><td>33.33</td><td>34.83</td><td>ns</td></tr><tr><td>tSCK(L)</td><td>SCK clock low time</td><td>Master mode, fPCLKx = 120 MHz, presc = 8</td><td>31.83</td><td>33.33</td><td>34.83</td><td>ns</td></tr><tr><td colspan="7">SPI master mode</td></tr><tr><td>tv(MO)</td><td>Data output valid time</td><td>—</td><td>—</td><td>5</td><td>6</td><td>ns</td></tr><tr><td>tH(MO)</td><td>Data output hold time</td><td>—</td><td>3</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tsU(MI)</td><td>Data input setup time</td><td>—</td><td>1</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tH(MI)</td><td>Data input hold time</td><td>—</td><td>0</td><td>—</td><td>—</td><td>ns</td></tr><tr><td colspan="7">SPI slave mode</td></tr><tr><td>tsU(NSS)</td><td>NSS enable setup time</td><td>—</td><td>0</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tH(NSS)</td><td>NSS enable hold time</td><td>—</td><td>1</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tA(SO)</td><td>Data output access time</td><td>—</td><td>5</td><td>—</td><td>9</td><td>ns</td></tr><tr><td>tDIS(SO)</td><td>Data output disable time</td><td>—</td><td>6</td><td>—</td><td>10</td><td>ns</td></tr><tr><td>tv(SO)</td><td>Data output valid time</td><td>—</td><td>—</td><td>10</td><td>12</td><td>ns</td></tr><tr><td>tH(SO)</td><td>Data output hold time</td><td>—</td><td>8</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tsU(SI)</td><td>Data input setup time</td><td>—</td><td>0</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tH(SI)</td><td>Data input hold time</td><td>—</td><td>1</td><td>—</td><td>—</td><td>ns</td></tr></table>


(1) Based on characterization, not tested in production. 



Figure 4-6. SPI timing diagram - master mode


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/1cc69a42aac328a62d2eaa75dd3c1f0949c85fdc6ab277417c06c2081d3a6c20.jpg)



Figure 4-7. SPI timing diagram - slave mode


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/dcb561b3ae4423e17138d81cfd7c0f03a2392d2f697b2dbe2efd977473f96701.jpg)


# 4.18. I2S characteristics


Table 4-34. I2S characteristics(1)(2)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td rowspan="2">fCK</td><td rowspan="2">Clock frequency</td><td>Master mode (data: 16 bits, Audio frequency = 96 kHz)</td><td>3.075</td><td>3.077</td><td>3.079</td><td rowspan="2">MHz</td></tr><tr><td>Slave mode</td><td>0</td><td>—</td><td>10</td></tr><tr><td>tH</td><td>Clock high time</td><td rowspan="2">—</td><td>162</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tL</td><td>Clock low time</td><td>163</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tv(WS)</td><td>WS valid time</td><td>Master mode</td><td>0</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tH(WS)</td><td>WS hold time</td><td>Master mode</td><td>0</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tsu(WS)</td><td>WS setup time</td><td>Slave mode</td><td>0</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tH(WS)</td><td>WS hold time</td><td>Slave mode</td><td>2</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>Ducy(SCK)</td><td>I2S slave input clock duty cycle</td><td>Slave mode</td><td>—</td><td>50</td><td>—</td><td>%</td></tr><tr><td>tsu(SD_MR)</td><td>Data input setup time</td><td>Master mode</td><td>1</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tsu(SD_SR)</td><td>Data input setup time</td><td>Slave mode</td><td>0</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tH(SD_MR)</td><td rowspan="2">Data input hold time</td><td>Master receiver</td><td>0</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tH(SD_SR)</td><td>Slave receiver</td><td>1</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tv(SD_ST)</td><td>Data output valid time</td><td>Slave transmitter (after enable edge)</td><td>—</td><td>—</td><td>12</td><td>ns</td></tr><tr><td>tH(SD_ST)</td><td>Data output hold time</td><td>Slave transmitter (after enable edge)</td><td>7</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tv(SD_MR)</td><td>Data output valid time</td><td>Master transmitter (after enable edge)</td><td>—</td><td>—</td><td>6</td><td>ns</td></tr><tr><td>tH(SD_MR)</td><td>Data output hold time</td><td>Master transmitter (after enable edge)</td><td>2</td><td>—</td><td>—</td><td>ns</td></tr></table>


(1) Guaranteed by design, not tested in production. 



(2) Based on characterization, not tested in production. 



Figure 4-8. I2S timing diagram - master mode


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/b6754701435a4fb98e37bb29a3a633fc628d59f185872c999c38454020e3b54c.jpg)



Figure 4-9. I2S timing diagram - slave mode


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/0b5919b6836ada3c4a78794e77e7f48eb6d4f107065b42e13519942563eb86ed.jpg)


# 4.19. USART characteristics


Table 4-35. USART characteristics(1)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>fSCK</td><td>SCK clock frequency</td><td>fPCLKx = 120 MHz</td><td>—</td><td>—</td><td>60</td><td>MHz</td></tr><tr><td>tSCK(H)</td><td>SCK clock high time</td><td>fPCLKx = 120 MHz</td><td>7.5</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tSCK(L)</td><td>SCK clock low time</td><td>fPCLKx = 120 MHz</td><td>7.5</td><td>—</td><td>—</td><td>ns</td></tr></table>


(1) Guaranteed by design, not tested in production. 


# 4.20. SDIO characteristics


Table 4-36. SDIO characteristics(1)(2)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>fPP(3)</td><td>Clock frequency in data transfer mode</td><td>—</td><td>0</td><td>—</td><td>48</td><td>MHz</td></tr><tr><td>tW(CKL) (3)</td><td>Clock low time</td><td>fpp = 48 MHz</td><td>10.5</td><td>11</td><td>—</td><td>ns</td></tr><tr><td>tW(CKH) (3)</td><td>Clock high time</td><td>fpp = 48 MHz</td><td>9.5</td><td>10</td><td>—</td><td>ns</td></tr><tr><td colspan="7">CMD, D inputs (referenced to CK) in MMC and SD HS mode</td></tr><tr><td>tISU(4)</td><td>Input setup time HS</td><td>fpp = 48 MHz</td><td>4</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tIH(4)</td><td>Input hold time HS</td><td>fpp = 48 MHz</td><td>3</td><td>—</td><td>—</td><td>ns</td></tr><tr><td colspan="7">CMD, D outputs (referenced to CK) in MMC and SD HS mode</td></tr><tr><td>tOV(3)</td><td>Output valid time HS</td><td>fpp = 48 MHz</td><td>—</td><td>—</td><td>13.8</td><td>ns</td></tr><tr><td>tOH(3)</td><td>Output hold time HS</td><td>fpp = 48 MHz</td><td>12</td><td>—</td><td>—</td><td>ns</td></tr><tr><td colspan="7">CMD, D inputs (referenced to CK) in SD default mode</td></tr><tr><td>tISUD(4)</td><td>Input setup time SD</td><td>fpp = 24 MHz</td><td>3</td><td>—</td><td>—</td><td>ns</td></tr><tr><td>tIHD(4)</td><td>Input hold time SD</td><td>fpp = 24 MHz</td><td>3</td><td>—</td><td>—</td><td>ns</td></tr><tr><td colspan="7">CMD, D outputs (referenced to CK) in SD default mode</td></tr><tr><td>tOVD(3)</td><td>Output valid default time SD</td><td>fpp = 24 MHz</td><td>—</td><td>2.4</td><td>2.8</td><td>ns</td></tr><tr><td>tOHD(3)</td><td>Output hold default time SD</td><td>fpp = 24 MHz</td><td>0.8</td><td>—</td><td>—</td><td>ns</td></tr></table>


(1) CLK timing is measured at $50 \%$ of $\mathsf { V } _ { \mathsf { D D } }$ 



(2) Capacitive load $\mathsf C _ { \mathrm { L } } = 3 0$ pF. 



(3) Based on characterization, not tested in production. 



(4) Guaranteed by design, not tested in production. 


# 4.21. CAN characteristics

Refer to Table 4-23. I/O port DC characteristics(1)(3) for more details on the input/output alternate function characteristics (CANTX and CANRX). 

# 4.22. USBD characteristics


Table 4-37. USBD start up time


<table><tr><td>Symbol</td><td>Parameter</td><td>Max</td><td>Unit</td></tr><tr><td>tSTARTUP(1)</td><td>USBD startup time</td><td>1</td><td>μs</td></tr></table>


(1) Guaranteed by design, not tested in production. 



Table 4-38. USBD DC electrical characteristics


<table><tr><td colspan="2">Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td rowspan="4">Input levels(1)</td><td>VDD</td><td>USBD operating voltage</td><td>—</td><td>3</td><td>—</td><td>3.6</td><td>V</td></tr><tr><td>VDI</td><td>Differential input sensitivity</td><td>I(USBDP, USBDM)</td><td>0.2</td><td>—</td><td>—</td><td rowspan="3">V</td></tr><tr><td>VCM</td><td>Differential common mode range</td><td>Includes VDI range</td><td>0.8</td><td>—</td><td>2.5</td></tr><tr><td>VSE</td><td>Single ended receiver threshold</td><td>—</td><td>1.3</td><td>—</td><td>2.0</td></tr><tr><td rowspan="2">Output levels(2)</td><td>VOL</td><td>Static output level low</td><td>RL of 1.5 kΩ to 3.6 V</td><td>—</td><td>0.023</td><td>0.3</td><td rowspan="2">V</td></tr><tr><td>VOH</td><td>Static output level high</td><td>RL of 15 kΩ to VSS</td><td>2.8</td><td>3.3</td><td>3.6</td></tr></table>


(1) Guaranteed by design, not tested in production. 



(2) Based on characterization, not tested in production. 



Table 4-39. USBD full speed-electrical characteristics(1)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Typ</td><td>Max</td><td>Unit</td></tr><tr><td>tR</td><td>Rise time</td><td>CL = 50 pF</td><td>4</td><td>—</td><td>20</td><td>ns</td></tr><tr><td>tF</td><td>Fall time</td><td>CL = 50 pF</td><td>4</td><td>—</td><td>20</td><td>ns</td></tr><tr><td>tRFM</td><td>Rise / fall time matching</td><td>tR / tF</td><td>90</td><td>—</td><td>110</td><td>%</td></tr><tr><td>VCRS</td><td>Output signal crossover voltage</td><td>—</td><td>1.3</td><td>—</td><td>2.0</td><td>V</td></tr></table>


(1) Guaranteed by design, not tested in production. 



Figure 4-10. USBD timings: definition of data signal rise and fall time


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/0ed0c2577c49ddba6aff235e1f5ff554c5f3be4546c2e76ebe5224e2a4d89c5e.jpg)


# 4.23. EXMC characteristics


Table 4-40. Asynchronous non-multiplexed SRAM/PSRAM/NOR read timings(1)(2)(3)


<table><tr><td>Symbol</td><td>Parameter</td><td>Min</td><td>Max</td><td>Unit</td></tr><tr><td>tw(NE)</td><td>EXMC_NE low time</td><td>40.5</td><td>42.5</td><td>ns</td></tr><tr><td>tv(NOE_NE)</td><td>EXMC_NEx low to EXMC_NOE low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tw(NOE)</td><td>EXMC_NOE low time</td><td>40.5</td><td>42.5</td><td>ns</td></tr><tr><td>th(NO_NOE)</td><td>EXMC_NOE high to EXMC_NE high hold time</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tv(A_NE)</td><td>EXMC_NEx low to EXMC_A valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tv(BL_NE)</td><td>EXMC_NEx low to EXMC_BL valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tsu(Data_NE)</td><td>Data to EXMC_NEx high setup time</td><td>32.2</td><td>—</td><td>ns</td></tr><tr><td>tsu(Data_NOE)</td><td>Data to EXMC_NOEx high setup time</td><td>32.2</td><td>—</td><td>ns</td></tr><tr><td>th(Data_NOE)</td><td>Data hold time after EXMC_NOE high</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>th(Data_NE)</td><td>Data hold time after EXMC_NEx high</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tv(NADV_NE)</td><td>EXMC_NEx low to EXMC_NADV low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tw(NADV)</td><td>EXMC_NADV low time</td><td>7.3</td><td>9.3</td><td>ns</td></tr></table>


(1) $\mathtt { C } _ { \mathrm { L } } = 3 0$ pF. 



(2) Guaranteed by design, not tested in production. 



(3) Based on configure: $f _ { \mathrm { H C L K } } = 1 2 0 ~ \mathrm { M H z }$ , AddressSetupTime $= 0$ , AddressHoldTime $= 1$ , DataSetupTime $= 1$ 



Table 4-41. Asynchronous non-multiplexed SRAM/PSRAM/NOR write timings(1)(2)(3)


<table><tr><td>Symbol</td><td>Parameter</td><td>Min</td><td>Max</td><td>Unit</td></tr><tr><td>tw(NE)</td><td>EXMC_NE low time</td><td>23.9</td><td>25.9</td><td>ns</td></tr><tr><td>tv(NWE_NE)</td><td>EXMC_NEx low to EXMC_NWE low</td><td>7.3</td><td>—</td><td>ns</td></tr><tr><td>tw(NWE)</td><td>EXMC_NWE low time</td><td>7.3</td><td>9.3</td><td>ns</td></tr><tr><td>th(NE_NWE)</td><td>EXMC_NWE high to EXMC_NE high hold time</td><td>7.3</td><td>9.3</td><td>ns</td></tr><tr><td>tv(A_NE)</td><td>EXMC_NEx low to EXMC_A valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tv(NADV_NE)</td><td>EXMC_NEx low to EXMC_NADV low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tw(NADV)</td><td>EXMC_NADV low time</td><td>7.3</td><td>9.3</td><td>ns</td></tr><tr><td>th(AD_NADV)</td><td>EXMC_AD(address) valid hold time after EXMC_NADV high</td><td>15.6</td><td>—</td><td>ns</td></tr><tr><td>th(A_NWE)</td><td>Address hold time after EXMC_NWE high</td><td>7.3</td><td>—</td><td>ns</td></tr><tr><td>th(BL_NWE)</td><td>EXMC_BL hold time after EXMC_NWE high</td><td>7.3</td><td>—</td><td>ns</td></tr><tr><td>tv(BL_NE)</td><td>EXMC_NEx low to EXMC_BL valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tv(DATA_NADV)</td><td>EXMC_NADV high to DATA valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>th(DATA_NWE)</td><td>Data hold time after EXMC_NWE high</td><td>7.3</td><td>—</td><td>ns</td></tr></table>


(1) CL = 30 pF. 



(2) Guaranteed by design, not tested in production. 



(3) Based on configure: $f _ { \mathsf { H C L K } } = 1 2 0 ~ \mathsf { M H } z$ , AddressSetupTime $= 0$ , AddressHoldTime= 1, DataSetupTime $= 1$ 



Table 4-42. Asynchronous multiplexed PSRAM/NOR read timings(1)(2)(3)


<table><tr><td>Symbol</td><td>Parameter</td><td>Min</td><td>Max</td><td>Unit</td></tr><tr><td>tw(NE)</td><td>EXMC_NE low time</td><td>57.1</td><td>59.1</td><td>ns</td></tr><tr><td>tv(NOE_NE)</td><td>EXMC_NEx low to EXMC_NOE low</td><td>23.9</td><td>—</td><td>ns</td></tr><tr><td>tw(NOE)</td><td>EXMC_NOE low time</td><td>32.2</td><td>34.2</td><td>ns</td></tr><tr><td>th(NO_NOE)</td><td>EXMC_NOE high to EXMC_NE high hold time</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tv(A_NE)</td><td>EXMC_NEx low to EXMC_A valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tv(A_NOE)</td><td>Address hold time after EXMC_NOE high</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tv(BL_NE)</td><td>EXMC_NEx low to EXMC_BL valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>th(BL_NOE)</td><td>EXMC_BL hold time after EXMC_NOE high</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tsu(Data_NE)</td><td>Data to EXMC_NEx high setup time</td><td>33.2</td><td>—</td><td>ns</td></tr><tr><td>tsu(Data_NOE)</td><td>Data to EXMC_NOEx high setup time</td><td>33.2</td><td>—</td><td>ns</td></tr><tr><td>th(Data_NOE)</td><td>Data hold time after EXMC_NOE high</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>th(Data_NE)</td><td>Data hold time after EXMC_NEx high</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tv(NADV_NE)</td><td>EXMC_NEx low to EXMC_NADV low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tw(NADV)</td><td>EXMC_NADV low time</td><td>7.3</td><td>9.3</td><td>ns</td></tr><tr><td>Th(AD_NADV)</td><td>EXMC_AD(adress) valid hold time after EXMC_NADV high</td><td>7.3</td><td>9.3</td><td>ns</td></tr></table>


(1) $\mathsf C _ { \mathsf { L } } = 3 0 ~ \mathsf p \mathsf F$ . 



(2) Guaranteed by design, not tested in production. 



(3) Based on configure: $\mathsf { f } _ { \mathsf { H C L K } } = 1 2 0 \mathsf { M H z }$ , AddressSetupTime $= 0$ , AddressHoldTime $= 1$ , DataSetupTime $= 1$ . 



Table 4-43. Asynchronous multiplexed PSRAM/NOR write timings(1)(2)(3)


<table><tr><td>Symbol</td><td>Parameter</td><td>Min</td><td>Max</td><td>Unit</td></tr><tr><td>tw(NE)</td><td>EXMC_NE low time</td><td>40.5</td><td>42.5</td><td>ns</td></tr><tr><td>tv(NWE_NE)</td><td>EXMC_NEx low to EXMC_NWE low</td><td>7.3</td><td>—</td><td>ns</td></tr><tr><td>tw(NWE)</td><td>EXMC_NWE low time</td><td>23.9</td><td>25.9</td><td>ns</td></tr><tr><td>th(NE_NWE)</td><td>EXMC_NWE high to EXMC_NE high hold time</td><td>7.3</td><td>—</td><td>ns</td></tr><tr><td>tv(A_NE)</td><td>EXMC_NEx low to EXMC_A valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tv(NADV_NE)</td><td>EXMC_NEx low to EXMC_NADV low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tw(NADV)</td><td>EXMC_NADV low time</td><td>7.3</td><td>9.3</td><td>ns</td></tr><tr><td>th(AD_NADV)</td><td>EXMC_AD(address) valid hold time after EXMC_NADV high</td><td>7.3</td><td>—</td><td>ns</td></tr><tr><td>th(A_NWE)</td><td>Address hold time after EXMC_NWE high</td><td>7.3</td><td>—</td><td>ns</td></tr><tr><td>th(BL_NWE)</td><td>EXMC_BL hold time after EXMC_NWE high</td><td>7.3</td><td>—</td><td>ns</td></tr><tr><td>tv(BL_NE)</td><td>EXMC_NEx low to EXMC_BL valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>tv(DATA_NADV)</td><td>EXMC_NADV high to DATA valid</td><td>7.3</td><td>—</td><td>ns</td></tr><tr><td>th(DATA_NWE)</td><td>Data hold time after EXMC_NWE high</td><td>7.3</td><td>—</td><td>ns</td></tr></table>


(1) $\mathsf C _ { \mathrm { \mathsf { L } } } = 3 0 ~ \mathsf p \mathsf F$ 



(2) Guaranteed by design, not tested in production. 



(3) Based on configure: $f _ { \mathrm { H C L K } } = 1 2 0 ~ \mathrm { M H z }$ , AddressSetupTime $= 0$ , AddressHoldTime $= 1$ , DataSetupTime $^ { = 1 }$ . 



Table 4-44. Synchronous multiplexed PSRAM/NOR read timings(1)(2)(3)


<table><tr><td>Symbol</td><td>Parameter</td><td>Min</td><td>Max</td><td>Unit</td></tr><tr><td>tw(CLK)</td><td>EXMC_CLK period</td><td>33.2</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NExL)</td><td>EXMC_CLK low to EXMC_NEx low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKH-NExH)</td><td>EXMC_CLK high to EXMC_NEx high</td><td>15.6</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NADVL)</td><td>EXMC_CLK low to EXMC_NADV low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NADVH)</td><td>EXMC_CLK low to EXMC_NADV high</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-AV)</td><td>EXMC_CLK low to EXMC_Ax valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKH-AIV)</td><td>EXMC_CLK high to EXMC_Ax invalid</td><td>15.6</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NOEL)</td><td>EXMC_CLK low to EXMC_NOE low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKH-NOEH)</td><td>EXMC_CLK high to EXMC_NOE high</td><td>15.6</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-ADV)</td><td>EXMC_CLK low to EXMC_AD valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-ADIV)</td><td>EXMC_CLK low to EXMC_AD invalid</td><td>0</td><td>—</td><td>ns</td></tr></table>


(1) $\mathtt { C } _ { \mathrm { L } } = 3 0$ pF. 



(2) Guaranteed by design, not tested in production. 



(3) Based on configure: $f _ { \mathrm { H C L K } } = 1 2 0 ~ \mathsf { M H } z$ , BurstAccessMode $=$ Enable; Memory Type $=$ PSRAM; WriteBurst = Enable; CLKDivision = 3(EXMC_CLK is 4 divided by HCLK); Data Latency $= 1$ . 



Table 4-45. Synchronous multiplexed PSRAM write timings(1)(2)(3)


<table><tr><td>Symbol</td><td>Parameter</td><td>Min</td><td>Max</td><td>Unit</td></tr><tr><td>tw(CLK)</td><td>EXMC_CLK period</td><td>33.2</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NExL)</td><td>EXMC_CLK low to EXMC_NEx low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKH-NExH)</td><td>EXMC_CLK high to EXMC_NEx high</td><td>15.6</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NADVL)</td><td>EXMC_CLK low to EXMC_NADV low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NADVH)</td><td>EXMC_CLK low to EXMC_NADV high</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-AV)</td><td>EXMC_CLK low to EXMC_Ax valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKH-AIV)</td><td>EXMC_CLK high to EXMC_Ax invalid</td><td>15.6</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NWEL)</td><td>EXMC_CLK low to EXMC_NWE low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKH-NWEH)</td><td>EXMC_CLK high to EXMC_NWE high</td><td>15.6</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-ADIV)</td><td>EXMC_CLK low to EXMC_AD invalid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-DATA)</td><td>EXMC_A/D valid data after EXMC_CLK low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>th(CLKL-NBLH)</td><td>EXMC_CLK low to EXMC_NBL high</td><td>0</td><td>—</td><td>ns</td></tr></table>


(1) $\mathtt { C } _ { \mathrm { L } } = 3 0$ pF. 



(2) Guaranteed by design, not tested in production. 



(3) Based on configure: $f _ { \mathrm { H C L K } } = 1 2 0 ~ \mathsf { M H z }$ , BurstAccessMode $=$ Enable; MemoryType $=$ PSRAM; WriteBurst = Enable; CLKDivision $^ { \circ 3 }$ (EXMC_CLK is 4 divided by HCLK); DataLatency $= \uparrow$ . 



Table 4-46. Synchronous non-multiplexed PSRAM/NOR read timings(1)(2)(3)


<table><tr><td>Symbol</td><td>Parameter</td><td>Min</td><td>Max</td><td>Unit</td></tr><tr><td>tw(CLK)</td><td>EXMC_CLK period</td><td>33.2</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NExL)</td><td>EXMC_CLK low to EXMC_NEx low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKH-NExH)</td><td>EXMC_CLK high to EXMC_NEx high</td><td>15.6</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NADVL)</td><td>EXMC_CLK low to EXMC_NADV low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NADVH)</td><td>EXMC_CLK low to EXMC_NADV high</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-AV)</td><td>EXMC_CLK low to EXMC_Ax valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKH-AIV)</td><td>EXMC_CLK high to EXMC_Ax invalid</td><td>15.6</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NOEL)</td><td>EXMC_CLK low to EXMC_NOE low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKH-NOEH)</td><td>EXMC_CLK high to EXMC_NOE high</td><td>15.6</td><td>—</td><td>ns</td></tr></table>


(1) $\mathsf C _ { \mathrm { \mathsf { L } } } = 3 0 ~ \mathsf p \mathsf F$ 



(2) Guaranteed by design, not tested in production. 



(3) Based on configure: ${ \mathsf { H C L K } } = 1 2 0 ~ { \mathsf { M H z } }$ , BurstAccessMode $=$ Enable; MemoryType $=$ PSRAM; WriteBurst = Enable; CLKDivision $^ { \circ 3 }$ (EXMC_CLK is 4 divided by HCLK); DataLatency $= 1$ . 



Table 4-47. Synchronous non-multiplexed PSRAM write timings(1)(2)(3)


<table><tr><td>Symbol</td><td>Parameter</td><td>Min</td><td>Max</td><td>Unit</td></tr><tr><td>tw(CLK)</td><td>EXMC_CLK period</td><td>33.2</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NExL)</td><td>EXMC_CLK low to EXMC_NEx low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKH-NExH)</td><td>EXMC_CLK high to EXMC_NEx high</td><td>15.6</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NADVL)</td><td>EXMC_CLK low to EXMC_NADV low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NADVH)</td><td>EXMC_CLK low to EXMC_NADV high</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-AV)</td><td>EXMC_CLK low to EXMC_Ax valid</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKH-AIV)</td><td>EXMC_CLK high to EXMC_Ax invalid</td><td>15.6</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-NWEL)</td><td>EXMC_CLK low to EXMC_NWE low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>td(CLKH-NWEH)</td><td>EXMC_CLK high to EXMC_NWE high</td><td>15.6</td><td>—</td><td>ns</td></tr><tr><td>td(CLKL-DATA)</td><td>EXMC_A/D valid data after EXMC_CLK low</td><td>0</td><td>—</td><td>ns</td></tr><tr><td>th(CLKL-NBLH)</td><td>EXMC_CLK low to EXMC_NBL high</td><td>0</td><td>—</td><td>ns</td></tr></table>


(1) $\mathsf C _ { \mathsf { L } } = 3 0 ~ \mathsf p \mathsf F$ . 



(2) Guaranteed by design, not tested in production. 



(3) Based on configure: ${ \mathsf { H C L K } } = 1 2 0 ~ { \mathsf { M H z } }$ , BurstAccessMode $=$ Enable; MemoryType $=$ PSRAM; WriteBurst = Enable; CLKDivision $=$ 3(EXMC_CLK is 4 divided by HCLK); DataLatency $= 1$ . 


# 4.24. TIMER characteristics


Table 4-48. TIMER characteristics(1)


<table><tr><td>Symbol</td><td>Parameter</td><td>Conditions</td><td>Min</td><td>Max</td><td>Unit</td></tr><tr><td rowspan="2">tres</td><td rowspan="2">Timer resolution time</td><td>—</td><td>1</td><td>—</td><td>tTIMERxCLK</td></tr><tr><td>fTIMERxCLK = 120 MHz</td><td>8.4</td><td>—</td><td>ns</td></tr><tr><td rowspan="2">fEXT</td><td rowspan="2">Timer external clock frequency</td><td>—</td><td>0</td><td>fTIMERxCLK/2</td><td>MHz</td></tr><tr><td>fTIMERxCLK = 120 MHz</td><td>0</td><td>60</td><td>MHz</td></tr><tr><td>RES</td><td>Timer resolution</td><td>—</td><td>—</td><td>16</td><td>bit</td></tr><tr><td rowspan="2">tcounter</td><td rowspan="2">16-bit counter clock period when internal clock is selected</td><td>—</td><td>1</td><td>65536</td><td>tTIMERxCLK</td></tr><tr><td>fTIMERxCLK = 120 MHz</td><td>0.0084</td><td>546</td><td>μs</td></tr><tr><td rowspan="2">tMAX_COUNT</td><td rowspan="2">Maximum possible count</td><td>—</td><td>—</td><td>65536x65536</td><td>tTIMERxCLK</td></tr><tr><td>fTIMERxCLK = 120 MHz</td><td>—</td><td>35.7</td><td>s</td></tr></table>


(1) Guaranteed by design, not tested in production. 


# 4.25. WDGT characteristics


Table 4-49. FWDGT min/max timeout period at 40 kHz (IRC40K)(1)


<table><tr><td>Prescaler divider</td><td>PSC[2:0] bits</td><td>Min timeout RLD[11:0] = 0x000</td><td>Max timeout RLD[11:0] = 0xFFFF</td><td>Unit</td></tr><tr><td>1/4</td><td>000</td><td>0.025</td><td>409.525</td><td rowspan="7">ms</td></tr><tr><td>1/8</td><td>001</td><td>0.025</td><td>819.025</td></tr><tr><td>1/16</td><td>010</td><td>0.025</td><td>1638.025</td></tr><tr><td>1/32</td><td>011</td><td>0.025</td><td>3276.025</td></tr><tr><td>1/64</td><td>100</td><td>0.025</td><td>6552.025</td></tr><tr><td>1/128</td><td>101</td><td>0.025</td><td>13104.025</td></tr><tr><td>1/256</td><td>110 or 111</td><td>0.025</td><td>26208.025</td></tr></table>


(1) Guaranteed by design, not tested in production. 



Table 4-50. WWDGT min-max timeout value at 60 MHz (fPCLK1)(1)


<table><tr><td>Prescaler divider</td><td>PSC[1:0]</td><td>Min timeout value CNT[6:0] = 0x40</td><td>Unit</td><td>Max timeout value CNT[6:0] = 0x7F</td><td>Unit</td></tr><tr><td>1/1</td><td>00</td><td>68.2</td><td rowspan="4">μs</td><td>4.3</td><td rowspan="4">ms</td></tr><tr><td>1/2</td><td>01</td><td>136.4</td><td>8.6</td></tr><tr><td>1/4</td><td>10</td><td>272.8</td><td>17.2</td></tr><tr><td>1/8</td><td>11</td><td>545.6</td><td>34.4</td></tr></table>


(1) Guaranteed by design, not tested in production. 


# 4.26. Parameter conditions

Unless otherwise specified, all values given for $\mathsf { V } _ { \mathsf { D D } } = \mathsf { V } _ { \mathsf { D D A } } = 3 . 3 \vee$ , $\mathsf { T } _ { \mathsf { A } } = 2 5 \ ^ { \circ } \mathsf { C }$ . 

# 5. Package information

# 5.1. LQFP144 package outline dimensions


Figure 5-1. LQFP144 package outline


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/616c2c66eef5a2d7ecf5ac0e04ac54ea50106f373cd83deddc7df9a4c781621c.jpg)



Table 5-1. LQFP144 package dimensions


<table><tr><td>Symbol</td><td>Min</td><td>Typ</td><td>Max</td></tr><tr><td>A</td><td>—</td><td>—</td><td>1.60</td></tr><tr><td>A1</td><td>0.05</td><td>—</td><td>0.15</td></tr><tr><td>A2</td><td>1.35</td><td>1.40</td><td>1.45</td></tr><tr><td>A3</td><td>0.59</td><td>0.64</td><td>0.69</td></tr><tr><td>b</td><td>0.18</td><td>—</td><td>0.26</td></tr><tr><td>b1</td><td>0.17</td><td>0.20</td><td>0.23</td></tr><tr><td>c</td><td>0.13</td><td>—</td><td>0.17</td></tr><tr><td>c1</td><td>0.12</td><td>0.13</td><td>0.14</td></tr><tr><td>D</td><td>21.80</td><td>22.00</td><td>22.20</td></tr><tr><td>D1</td><td>19.90</td><td>20.00</td><td>20.10</td></tr><tr><td>E</td><td>21.80</td><td>22.00</td><td>22.20</td></tr><tr><td>E1</td><td>19.90</td><td>20.00</td><td>20.10</td></tr><tr><td>e</td><td>—</td><td>0.50</td><td>—</td></tr><tr><td>L</td><td>0.45</td><td>—</td><td>0.75</td></tr><tr><td>L1</td><td>—</td><td>1.00</td><td>—</td></tr><tr><td>θ</td><td>0°</td><td>—</td><td>7°</td></tr></table>


(Original dimensions are in millimeters) 



Figure 5-2. LQFP144 recommended footprint


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/16f28f142f5441ceb2f2396b38a6cfeb9eddd3cabb646cb4bd76e8516eb8e2ae.jpg)



(Original dimensions are in millimeters)


# 5.2. LQFP100 package outline dimensions


Figure 5-3. LQFP100 package outline


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/741e406ea9133000f9beed08b94eb612deb5dec5ad73fbedf9d7b4679c9c57d3.jpg)



Table 5-2. LQFP100 package dimensions


<table><tr><td>Symbol</td><td>Min</td><td>Typ</td><td>Max</td></tr><tr><td>A</td><td>—</td><td>—</td><td>1.60</td></tr><tr><td>A1</td><td>0.05</td><td>—</td><td>0.15</td></tr><tr><td>A2</td><td>1.35</td><td>1.40</td><td>1.45</td></tr><tr><td>A3</td><td>0.59</td><td>0.64</td><td>0.69</td></tr><tr><td>b</td><td>0.18</td><td>—</td><td>0.26</td></tr><tr><td>b1</td><td>0.17</td><td>0.20</td><td>0.23</td></tr><tr><td>c</td><td>0.13</td><td>—</td><td>0.17</td></tr><tr><td>c1</td><td>0.12</td><td>0.13</td><td>0.14</td></tr><tr><td>D</td><td>15.80</td><td>16.00</td><td>16.20</td></tr><tr><td>D1</td><td>13.90</td><td>14.00</td><td>14.10</td></tr><tr><td>E</td><td>15.80</td><td>16.00</td><td>16.20</td></tr><tr><td>E1</td><td>13.90</td><td>14.00</td><td>14.10</td></tr><tr><td>e</td><td>—</td><td>0.50</td><td>—</td></tr><tr><td>eB</td><td>15.05</td><td>—</td><td>15.35</td></tr><tr><td>L</td><td>0.45</td><td>—</td><td>0.75</td></tr><tr><td>L1</td><td>—</td><td>1.00</td><td>—</td></tr><tr><td>θ</td><td>0°</td><td>—</td><td>7°</td></tr></table>


(Original dimensions are in millimeters) 



Figure 5-4. LQFP100 recommended footprint


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/c6b3bc6cb4559f5d4b5808ca22f184c8e2bcf36f18b1fb3c0e9d0d55cb933090.jpg)



(Original dimensions are in millimeters)


# 5.3. LQFP64 package outline dimensions


Figure 5-5. LQFP64 package outline


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/83003e868dac7c2c973b07f284a1ae5dffa65fadb34df656a3d87a9711b78f35.jpg)



Table 5-3. LQFP64 package dimensions


<table><tr><td>Symbol</td><td>Min</td><td>Typ</td><td>Max</td></tr><tr><td>A</td><td>—</td><td>—</td><td>1.60</td></tr><tr><td>A1</td><td>0.05</td><td>—</td><td>0.15</td></tr><tr><td>A2</td><td>1.35</td><td>1.40</td><td>1.45</td></tr><tr><td>A3</td><td>0.59</td><td>0.64</td><td>0.69</td></tr><tr><td>b</td><td>0.18</td><td>—</td><td>0.26</td></tr><tr><td>b1</td><td>0.17</td><td>0.20</td><td>0.23</td></tr><tr><td>c</td><td>0.13</td><td>—</td><td>0.17</td></tr><tr><td>c1</td><td>0.12</td><td>0.13</td><td>0.14</td></tr><tr><td>D</td><td>11.80</td><td>12.00</td><td>12.20</td></tr><tr><td>D1</td><td>9.90</td><td>10.00</td><td>10.10</td></tr><tr><td>E</td><td>11.80</td><td>12.00</td><td>12.20</td></tr><tr><td>E1</td><td>9.90</td><td>10.00</td><td>10.10</td></tr><tr><td>e</td><td>—</td><td>0.50</td><td>—</td></tr><tr><td>eB</td><td>11.25</td><td>—</td><td>11.45</td></tr><tr><td>L</td><td>0.45</td><td>—</td><td>0.75</td></tr><tr><td>L1</td><td>—</td><td>1.00</td><td>—</td></tr><tr><td>θ</td><td>0°</td><td>—</td><td>7°</td></tr></table>


(Original dimensions are in millimeters) 



Figure 5-6. LQFP64 recommended footprint


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/dde039493d630d65b799ab2050e2ebf6e2164fa28a9d507057a000d9522798c3.jpg)



(Original dimensions are in millimeters)


# 5.4. LQFP48 package outline dimensions


Figure 5-7. LQFP48 package outline


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/f98d4db174235c977de4feef9bcdaab96a7d67d597c83d469b9f5188ea601a9d.jpg)



Table 5-4. LQFP48 package dimensions


<table><tr><td>Symbol</td><td>Min</td><td>Typ</td><td>Max</td></tr><tr><td>A</td><td>—</td><td>—</td><td>1.60</td></tr><tr><td>A1</td><td>0.05</td><td>—</td><td>0.15</td></tr><tr><td>A2</td><td>1.35</td><td>1.40</td><td>1.45</td></tr><tr><td>A3</td><td>0.59</td><td>0.64</td><td>0.69</td></tr><tr><td>b</td><td>0.18</td><td>—</td><td>0.26</td></tr><tr><td>b1</td><td>0.17</td><td>0.20</td><td>0.23</td></tr><tr><td>c</td><td>0.13</td><td>—</td><td>0.17</td></tr><tr><td>c1</td><td>0.12</td><td>0.13</td><td>0.14</td></tr><tr><td>D</td><td>8.80</td><td>9.00</td><td>9.20</td></tr><tr><td>D1</td><td>6.90</td><td>7.00</td><td>7.10</td></tr><tr><td>E</td><td>8.80</td><td>9.00</td><td>9.20</td></tr><tr><td>E1</td><td>6.90</td><td>7.00</td><td>7.10</td></tr><tr><td>e</td><td>—</td><td>0.50</td><td>—</td></tr><tr><td>eB</td><td>8.10</td><td>—</td><td>8.25</td></tr><tr><td>L</td><td>0.45</td><td>—</td><td>0.75</td></tr><tr><td>L1</td><td>—</td><td>1.00</td><td>—</td></tr><tr><td>θ</td><td>0°</td><td>—</td><td>7°</td></tr></table>


(Original dimensions are in millimeters) 



Figure 5-8. LQFP48 recommended footprint


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/12da71d46f7640bb73ee2cead4d9a88b4667f84a65fef4f32a781fc61ecb5db9.jpg)



(Original dimensions are in millimeters)


# 5.5. QFN48 package outline dimensions


Figure 5-9. QFN48 package outline


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/4f8c66a170ca27bffa189762c8e4db9fd059a9fd00f397321b8576edda44cb6b.jpg)



Table 5-5. QFN48 package dimensions


<table><tr><td>Symbol</td><td>Min</td><td>Typ</td><td>Max</td></tr><tr><td>A</td><td>0.50</td><td>0.55</td><td>0.60</td></tr><tr><td>A1</td><td>0</td><td>0.02</td><td>0.05</td></tr><tr><td>b</td><td>0.20</td><td>0.25</td><td>0.30</td></tr><tr><td>b1</td><td>—</td><td>0.18</td><td>—</td></tr><tr><td>c</td><td>—</td><td>0.152</td><td>—</td></tr><tr><td>D</td><td>6.90</td><td>7.00</td><td>7.10</td></tr><tr><td>D2</td><td>5.50</td><td>5.60</td><td>5.70</td></tr><tr><td>E</td><td>6.90</td><td>7.00</td><td>7.10</td></tr><tr><td>E2</td><td>5.50</td><td>5.60</td><td>5.70</td></tr><tr><td>e</td><td>—</td><td>0.50</td><td>—</td></tr><tr><td>K</td><td>—</td><td>0.30</td><td>—</td></tr><tr><td>L</td><td>0.35</td><td>0.40</td><td>0.45</td></tr><tr><td>L1</td><td>0</td><td>0.05</td><td>0.10</td></tr><tr><td>h</td><td>0.30</td><td>0.35</td><td>0.40</td></tr><tr><td>Nd</td><td>—</td><td>5.50</td><td>—</td></tr><tr><td>Ne</td><td>—</td><td>5.50</td><td>—</td></tr></table>

(Original dimensions are in millimeters) 


Figure 5-10. QFN48 recommended footprint


![image](https://cdn-mineru.openxlab.org.cn/result/2026-03-25/1bf5371f-2a0b-445d-9318-e8c99f6e37a1/63ccc24b1e588b234e5ab763761a4edf91651b4419e6d25fcb339a3042830cb2.jpg)



(Original dimensions are in millimeters)


# 5.6. Thermal characteristics

Thermal resistance is used to characterize the thermal performance of the package device, which is represented by the Greek letter “θ”. For semiconductor devices, thermal resistance represents the steady-state temperature rise of the chip junction due to the heat dissipated on the chip surface. 

θJA: Thermal resistance, junction-to-ambient. 

θJB: Thermal resistance, junction-to-board. 

θJC: Thermal resistance, junction-to-case. 

ᴪJB: Thermal characterization parameter, junction-to-board. 

$\Psi \scriptstyle { \mathsf { J } } \mathsf { T }$ : Thermal characterization parameter, junction-to-top center. 

$$
\theta_ {J A} = \left(T _ {J} - T _ {A}\right) / P _ {D} \tag {5-1}
$$

$$
\theta_ {J B} = \left(T _ {J} - T _ {B}\right) / P _ {D} \tag {5-2}
$$

$$
\theta_ {\mathrm {J C}} = \left(\mathrm {T} _ {\mathrm {J}} - \mathrm {T} _ {\mathrm {C}}\right) / \mathrm {P} _ {\mathrm {D}} \tag {5-3}
$$

Where, ${ \sf T } _ { \sf \sf \sf { J } } =$ Junction temperature. 

TA = Ambient temperature 

TB = Board temperature 

TC = Case temperature which is monitoring on package surface 

$\mathsf { P } _ { \mathsf { D } } =$ Total power dissipation 

θJA represents the resistance of the heat flows from the heating junction to ambient air. It is an indicator of package heat dissipation capability. Lower $\mathsf { \theta } _ { \mathsf { J A } }$ can be considerate as better overall thermal performance. $\mathsf { \theta } _ { \mathsf { J A } }$ is generally used to estimate junction temperature. 

$\theta _ { \mathsf { J B } }$ is used to measure the heat flow resistance between the chip surface and the PCB board. 

${ \tt \theta } _ { \downarrow \mathsf { C } }$ represents the thermal resistance between the chip surface and the package top case. ${ \tt \theta } _ { \downarrow \mathsf { C } }$ is mainly used to estimate the heat dissipation of the system (using heat sink or other heat dissipation methods outside the device package). 


Table 5-6. Package thermal characteristics(1)


<table><tr><td>Symbol</td><td>Condition</td><td>Package</td><td>Value</td><td>Unit</td></tr><tr><td rowspan="5">θJA</td><td rowspan="5">Natural convection, 2S2P PCB</td><td>LQFP144</td><td>48.76</td><td rowspan="5">°C/W</td></tr><tr><td>LQFP100</td><td>47.19</td></tr><tr><td>LQFP64</td><td>61.80</td></tr><tr><td>LQFP48</td><td>64.40</td></tr><tr><td>QFN48</td><td>38.32</td></tr><tr><td>θJB</td><td>Cold plate, 2S2P PCB</td><td>LQFP144</td><td>35.00</td><td>°C/W</td></tr><tr><td rowspan="4"></td><td rowspan="4"></td><td>LQFP100</td><td>27.43</td><td rowspan="4"></td></tr><tr><td>LQFP64</td><td>42.83</td></tr><tr><td>LQFP48</td><td>42.32</td></tr><tr><td>QFN48</td><td>17.23</td></tr><tr><td rowspan="5">θJC</td><td rowspan="5">Cold plate, 2S2P PCB</td><td>LQFP144</td><td>12.03</td><td rowspan="5">°C/W</td></tr><tr><td>LQFP100</td><td>8.57</td></tr><tr><td>LQFP64</td><td>21.98</td></tr><tr><td>LQFP48</td><td>22.47</td></tr><tr><td>QFN48</td><td>13.28</td></tr><tr><td rowspan="5">ΨJB</td><td rowspan="5">Natural convection, 2S2P PCB</td><td>LQFP144</td><td>35.32</td><td rowspan="5">°C/W</td></tr><tr><td>LQFP100</td><td>31.42</td></tr><tr><td>LQFP64</td><td>43.05</td></tr><tr><td>LQFP48</td><td>42.42</td></tr><tr><td>QFN48</td><td>17.48</td></tr><tr><td rowspan="5">ΨJT</td><td rowspan="5">Natural convection, 2S2P PCB</td><td>LQFP144</td><td>1.86</td><td rowspan="5">°C/W</td></tr><tr><td>LQFP100</td><td>1.00</td></tr><tr><td>LQFP64</td><td>1.58</td></tr><tr><td>LQFP48</td><td>1.74</td></tr><tr><td>QFN48</td><td>2.90</td></tr></table>


(1): Thermal characteristics are based on simulation, and meet JEDEC specification. 


# 6. Ordering information


Table 6-1. Part ordering code for GD32F303xx devices


<table><tr><td>Ordering code</td><td>Flash (KB)</td><td>Package</td><td>Package type</td><td>Temperature operating range</td></tr><tr><td>GD32F303ZKT6</td><td>3072</td><td>LQFP144</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303ZIT6</td><td>2048</td><td>LQFP144</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303ZGT6</td><td>1024</td><td>LQFP144</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303ZET6</td><td>512</td><td>LQFP144</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303ZCT6</td><td>256</td><td>LQFP144</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303VKT6</td><td>3072</td><td>LQFP100</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303VIT6</td><td>2048</td><td>LQFP100</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303VGT6</td><td>1024</td><td>LQFP100</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303VGT7</td><td>1024</td><td>LQFP100</td><td>Green</td><td>Industrial -40 °C to +105 °C</td></tr><tr><td>GD32F303VET6</td><td>512</td><td>LQFP100</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303VET7</td><td>512</td><td>LQFP100</td><td>Green</td><td>Industrial -40 °C to +105 °C</td></tr><tr><td>GD32F303VCT6</td><td>256</td><td>LQFP100</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303RKT6</td><td>3072</td><td>LQFP64</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303RIT6</td><td>2048</td><td>LQFP64</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303RGT6</td><td>1024</td><td>LQFP64</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303RET6</td><td>512</td><td>LQFP64</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303RET7</td><td>512</td><td>LQFP64</td><td>Green</td><td>Industrial -40 °C to +105 °C</td></tr><tr><td>GD32F303RCT6</td><td>256</td><td>LQFP64</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303RCT7</td><td>256</td><td>LQFP64</td><td>Green</td><td>Industrial -40 °C to +105 °C</td></tr><tr><td>GD32F303CGT6</td><td>1024</td><td>LQFP48</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303CET6</td><td>512</td><td>LQFP48</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303CCT6</td><td>256</td><td>LQFP48</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303CCT7</td><td>256</td><td>LQFP48</td><td>Green</td><td>Industrial -40 °C to +105 °C</td></tr><tr><td>GD32F303CCU6</td><td>256</td><td>QFN48</td><td>Green</td><td>Industrial -40 °C to +85 °C</td></tr><tr><td>GD32F303CCU7</td><td>256</td><td>QFN48</td><td>Green</td><td>Industrial</td></tr><tr><td></td><td></td><td></td><td></td><td>-40 °C to +105 °C</td></tr></table>

# 7. Revision history


Table 7-1. Revision history


<table><tr><td>Revision No.</td><td>Description</td><td>Date</td></tr><tr><td>1.0</td><td>Initial release</td><td>Mar.25, 2017</td></tr><tr><td>1.1</td><td>Characteristics values updated</td><td>Dec.11, 2017</td></tr><tr><td>1.2</td><td>Repair history accumulation error</td><td>Jan.24, 2018</td></tr><tr><td>1.3</td><td>Repair history accumulation error</td><td>Dec.16, 2018</td></tr><tr><td>1.4</td><td>Add temperature sensor characteristics</td><td>Jun.10, 2019</td></tr><tr><td>1.5</td><td>Add functional description of PD0 and PD1 to the packages below 100pin</td><td>Mar.6, 2020</td></tr><tr><td>1.6</td><td>Add parameter of power dissipation in Table 4-1 Add Table 5-6. Package thermal characteristics(1)</td><td>Jun.30, 2021</td></tr><tr><td>1.7</td><td>1. Modify sequence diagram of SPI and I2S2. Modify DAC DNL value from +/-3 to +-5lsb3. Modify Vesd(cdm) value from 800v to 750v4. Add information of GD32F303CBT6, GD32F303RBT6, GD32F303VBT6</td><td>Jan.12, 2022</td></tr><tr><td>1.8</td><td>1. modify parameter in Table 4-22. NRST pin characteristics2. add parameter in EMI3. modify sequence parameter of I2C4. correct pin number in LQFP64 POD5. modify parameter of flash memory</td><td>May.30, 2022</td></tr><tr><td>1.9</td><td>1. Add GD32F303xxT7 devices related descriptions</td><td>Aug.22, 2022</td></tr><tr><td>2.0</td><td>1. Modify ADC unit number of CB/RB/VB in Table 2 1.GD32F303xx devices features and peripheral list2. Added a note on I/O configuration for the power consumption table3. Modify I2C block diagram and name of parameter4. Add sampling time requirement of internal temperature sensor and vrefint below Table 4 26. ADC characteristics</td><td>Dec.13, 2022</td></tr><tr><td>2.1</td><td>1. Add ordering information of GD32F303RCT7, GD32F303VGT7</td><td>Apr. 24, 2023</td></tr><tr><td>2.2</td><td>1. correct information of “Functions description” in chapter of Pin definitions</td><td>Sep. 6, 2023</td></tr><tr><td>3.0</td><td>1. Update package information of QFN48</td><td>Jan.11, 2024</td></tr><tr><td></td><td>2.Update electrical characteristics</td><td></td></tr><tr><td>3.1</td><td>1. Add GD32F303RET7 devices related descriptions</td><td>Oct.25, 2024</td></tr><tr><td>3.2</td><td>1. Update electrical characteristics</td><td>Nov.21, 2025</td></tr></table>

# Important Notice

This document is the property of GigaDevice Semiconductor Inc. and its subsidiaries (the "Company"). This document, including any product of the Company described in this document (the “Product”), is owned by the Company under the intellectual property laws and treaties of the People’s Republic of China and other jurisdictions worldwide. The Company reserves all rights under such laws and treaties and does not grant any license under its patents, copyrights, trademarks, or other intellectual property rights. The names and brands of third party referred thereto (if any) are the property of their respective owner and referred to for identification purposes only. 

The Company makes no warranty of any kind, express or implied, with regard to this document or any Product, including, but not limited to, the implied warranties of merchantability and fitness for a particular purpose. The Company does not assume any liability arising out of the application or use of any Product described in this document. Any information provided in this document is provided only for reference purposes. It is the responsibility of the user of this document to properly design, program, and test the functionality and safety of any application made of this information and any resulting product. Except for customized products which has been expressly identified in the applicable agreement, the Products are designed, developed, and/or manufactured for ordinary business, industrial, personal, and/or household applications only. The Products are not designed, intended, or authorized for use as components in systems designed or intended for the operation of weapons, weapons systems, nuclear installations, atomic energy control instruments, combustion control instruments, airplane or spaceship instruments, transportation instruments, traffic signal instruments, life-support devices or systems, other medical devices or systems (including resuscitation equipment and surgical implants), pollution control or hazardous substances management, or other uses where the failure of the device or Product could cause personal injury, death, property or environmental damage ("Unintended Uses"). Customers shall take any and all actions to ensure using and selling the Products in accordance with the applicable laws and regulations. The Company is not liable, in whole or in part, and customers shall and hereby do release the Company as well as it’s suppliers and/or distributors from any claim, damage, or other liability arising from or related to all Unintended Uses of the Products. Customers shall indemnify and hold the Company as well as it’s suppliers and/or distributors harmless from and against all claims, costs, damages, and other liabilities, including claims for personal injury or death, arising from or related to any Unintended Uses of the Products. 

Information in this document is provided solely in connection with the Products. The Company reserves the right to make changes, corrections, modifications or improvements to this document and Products and services described herein at any time, without notice. 