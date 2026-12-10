# Third-party notices

Code newly written by Evlers is distributed under the project MIT license in
`LICENSE`. Third-party and derived components retain their respective notices
below.

The following SUNIV low-level implementations remain derived from xboot and
are distributed under the MIT license in `LICENSES/xboot-MIT.txt`:

- `src/hal/hal-clock.c`
- `src/hal/hal-dram.c`
- `src/hal/hal-jtag.c`
- `src/hal/hal-display.c`
- `src/hal/hal-mmu.c`
- `src/hal/hal-spi.c`
- `src/hal/hal-uart.c`
- `src/arch/spl_start.S`
- `src/arch/exception.c`
- `src/arch/memcpy.S`
- `src/arch/memset.S`
- `include/arch/arm32.h`
- `include/arch/barrier.h`
- `include/f1c100s/reg-ccu.h`
- `include/f1c100s/reg-dram.h`
- `include/sizes.h`

The rename to `hal_*`, configuration interfaces, timeout handling, and module
boundaries are local modifications. They do not change the ownership or
license of retained xboot-derived material.

The following service files are adapted from RT-Thread and are distributed
under the Apache-2.0 license in `LICENSES/Apache-2.0.txt`:

- `src/service/kservice.c`
- `src/service/kstdio.c`
- `include/service/kservice.h`
- `include/service/kstdio.h`
- `include/service/compiler.h`

The adaptation renames the `rt_*` interfaces to `k_*` (and the compiler
attribute macros to `u_*`), replaces the console backend with
`hal_uart_write()`, and trims unused functionality. The original RT-Thread
copyright notices are retained.

SFUD is distributed under its own MIT license in
`src/drivers/sfud/LICENSE`.
