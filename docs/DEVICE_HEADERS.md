# External header manifest

Observed 2026-10-25. Paths are relative to the installed toolchain root.

All 22 Atmel headers below declare revision 62595, check-in 2009-10-21.
Their redistribution conditions/disclaimer are identical; copyright years differ.
The matching installer is Atmel 2.4.2 (see TOOLCHAIN.md). These SHA-256 hashes identify
exactly the inspected files; they are not bundled or fetched during builds.

| Header | Copyright (Atmel Corporation) | SHA-256 |
| --- | --- | --- |
| `avr32/include/avr32/uc3b0256.h` | 2006-2009 | `9913009ad67b6313e28373e8d1e45f894b3143d6dc8c42e04233de6cac9c8f2c` |
| `avr32/include/avr32/core_sc0_130.h` | 2008-2009 | `f1528390233e5b04a9e7f7a58b339c801712f532c928387fe5dbc2b6c905360d` |
| `avr32/include/avr32/abi.h` | 2008 | `fa9fb9fdb40b6c4320e6e84c2b2566a18af6504e3d3b98a104e29a091c5f7555` |
| `avr32/include/avr32/ocd_s0_130.h` | 2008-2009 | `15b7c1402e399e407ad98fa3883a5a7294ef5da3bf856e1a3cb7f545023df8df` |
| `avr32/include/avr32/intc_101.h` | 2008-2009 | `df295011b5e2299a99dd49948171f783f813becdc3b8bf878fc4de59375b8b31` |
| `avr32/include/avr32/adc_200.h` | 2008 | `411ac0cc2531c9bc924b2a57bed7d3411724aac65d5e6aa77c23f62d81c12c07` |
| `avr32/include/avr32/eic_230.h` | 2008 | `edb22bb987d3466026e8739fb84369e04a0f1613bfdd40937c4da6031c20c97d` |
| `avr32/include/avr32/flashc_200.h` | 2008 | `416a3b8309d4f292a31da6d99938adbb6bf97be1aee3e84d58659e4971b741e7` |
| `avr32/include/avr32/freqm_230.h` | 2008 | `b35a00731592e0fe79739cc6bfb604cbef1bd1d2942413002d88525f211f160c` |
| `avr32/include/avr32/gpio_110.h` | 2008 | `2bb3c8ac71841d6e541e6f01250ece322e89d130bd219ae174b1598863ec2310` |
| `avr32/include/avr32/hmatrix_230.h` | 2008 | `d670ad909faf7828d6ecc549bad8f47953207eba92216fcd833bf4354aa6947b` |
| `avr32/include/avr32/pdca_102.h` | 2008-2009 | `d2d8fd949f861aec551efc9acdee91a9b7681b0d940094479e272193466675ec` |
| `avr32/include/avr32/pm_230.h` | 2008-2009 | `d9d6f50084f69c3c8905a7249150bb83af755ef9f024c6beac61d7b8a9ff37af` |
| `avr32/include/avr32/pwm_130.h` | 2008-2009 | `8160cab9ad812ee0700a5c695ea49c174c1dc0bc1799006f7800d8358a0fbed2` |
| `avr32/include/avr32/rtc_230.h` | 2008 | `3b225aaeed48b738c2407414e920c004b025b0efb6205fb6b05885f22eec2e65` |
| `avr32/include/avr32/spi_199.h` | 2008-2009 | `abf3efd26e51879af2cf262a47b7ceaf95648ac40463aa2afc982920f1f8d825` |
| `avr32/include/avr32/ssc_310.h` | 2008-2009 | `c3cfc01582e328db7069a2fd05d14891a46e63404ffaaddbe9ba54f818c33447` |
| `avr32/include/avr32/tc_222.h` | 2008-2009 | `12ab94a8da8d745ba553af77b5614bb5dea73ca958740ee4e8ec69db0a15f9c0` |
| `avr32/include/avr32/twi_211.h` | 2008 | `502255c20f32bcf760596dc34daa04974fea2d697e6d76001732ea6e455ec491` |
| `avr32/include/avr32/usart_400.h` | 2008 | `96acccf62739fa578092a505fdfc866f70340517d41e5bd00e0e98c6a61bddc5` |
| `avr32/include/avr32/usbb_310.h` | 2008 | `be206d756b01d87f50bab91dbd111fe84be03c9384c202ba9b7687880a1510eb` |
| `avr32/include/avr32/wdt_230.h` | 2008 | `d824bedbbda82c49eb221a1c1bfa556c5fd6e0c2cee77fd18aacad35cc8e34fb` |

Standard headers also included (no standard library is linked):

| Header | SHA-256 |
| --- | --- |
| `avr32/include/stdint.h` | `31631cc0c81d6c8460ede78476af4f4173e7ce34153cff5eb5bd3d07ba46d7f6` |
| `lib/gcc/avr32/4.3.2/include/stdbool.h` | `bc2f65d7097ee6fe351996811ffa242f2032081f1310e8ab023a975c90e5d7e8` |
| `lib/gcc/avr32/4.3.2/include/stddef.h` (Print `size_t`, Stage 4) | `1f7e63a1e17b5788a5ab754d91ca35ef1bba197e2a5715b333a4cc5113f411bf` |
