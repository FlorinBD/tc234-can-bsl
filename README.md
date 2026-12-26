# AURIX TC234 CAN Bootstrap Loader (BSL)

Second-stage Bootstrap Loader (BSL) bare-metal pentru microcontrolerul **Infineon AURIX TC234**, rulat din PSPR (`0x70100000`) prin **MultiCAN+ (CAN Node 0 pe P14.0 TX / P14.1 RX)**, cu compilare automată prin **GitHub Actions** (`tricore-elf-gcc` din https://github.com/NoMore201/tricore-gcc-toolchain).

Made by Claude AI with close supervision from my side

## Caracteristici
- **Auto-baud & PLL**: Păstrează configurația PLL și bit-timing-ul (`CAN_NBTR0` / `CAN_FDR`) auto-detectate de BootROM-ul TC234.
- **Administrare locală Watchdog & ENDINIT**: Dezactivează CPU0 Watchdog și Safety Watchdog la pornire și gestionează secvențele Password/Modify Access pentru `ENDINIT` și `SAFETY ENDINIT`.
- **Acces Registre & RAM (DSPR)**: Citire/scriere 32-bit la orice adresă (inclusiv registre protejate ENDINIT).
- **Deblocare UCB / Flash Protection**: Suport nativ pentru comanda hardware PMU0 `Disable Protection` (parolă 256-bit) pentru `UCB_PFLASH`, `UCB_DFLASH` și `UCB_DBG`.
- **Programare PFlash**: Ștergere sectoare logice (`Erase Logical Sector Range`) și scriere pagini de 256 octeți (`Assembly Mode` -> `Write Page`) executate integral din PSPR.
- **Citire & Programare DFlash0 (EEPROM)**: Citire sigură fără ECC trap (`TRAPDIS`), ștergere sectoare de 8 KB și scriere pagini de 32 octeți (`0x5D` DFlash Page Mode), cu protecție software anti-brick împotriva suprascrierii accidentale a zonei UCB (`0xAF100000+`).
- **Burst Data Stream (`0x102`)**: Canal CAN dedicat pentru transfer rapid de date brute în DSPR (`0x70000000`) cu auto-incrementare de pointer.

## Structura Proiectului
```text
tc234-can-bsl/
├── .github/workflows/build.yml   # Compilare automată cu TriCore GCC
├── linker/tc234_ram.ld           # Linker script pentru PSPR (0x70100000) & DSPR (0x70000000)
├── src/main_bsl.c                # Firmware BSL bare-metal
├── tools/bsl_client.py           # Client Python (python-can) pentru PC
├── Makefile                      # Reguli de compilare (.elf, .bin, .hex)
└── README.md
```

## Protocol CAN (Standard IDs)
- **`0x100` (PC -> TC234)**: Comenzi BSL (`8 bytes`: `[CMD, ARG1, ARG2_L, ARG2_H, HIGH_0..HIGH_3]`)
- **`0x101` (TC234 -> PC)**: Răspunsuri & status (`8 bytes`: `[STATUS_0..3, DATA_0..3]`)
- **`0x102` (PC -> TC234)**: Burst Data Stream (`8 bytes` scriși direct la `target_addr`, urmat de `target_addr += 8`)

| CMD | Nume | Parametri | Descriere |
|---|---|---|---|
| `0x01` | `READ32` | `HIGH = Addr` | Citește 32-bit de la `Addr` (RAM, Registre, PFlash, DFlash) |
| `0x02` | `SET_ADDR` | `HIGH = Addr` | Setează `target_addr` (pentru `WRITE32` sau `Burst Stream`) |
| `0x03` | `WRITE32` | `ARG1` flags (`b0`: CPU ENDINIT, `b1`: Safety ENDINIT), `HIGH = Val` | Scrie `Val` la `target_addr` |
| `0x04` | `FLASH_ERASE` | `ARG1 = sector_count`, `HIGH = start_addr` (`0xA0000000` PFlash / `0xAF000000` DFlash) | Șterge sectoare logice Flash (blocat pentru `>= 0xAF100000` UCB) |
| `0x05` | `FLASH_PAGE_START` | `HIGH = page_addr` (aliniat 256B, ex. `0xA0000000`) | Intră în PFlash Page Mode (`0x50`) |
| `0x06` | `FLASH_PAGE_WRITE` | `ARG2 = offset` în DSPR (față de `0x70000000`) | Încarcă 256B din DSPR și scrie pagina PFlash |
| `0x07` | `SYSTEM_RESET` | `HIGH = 0x52535421` (`!TSR`) | Execută Application Reset |
| `0x08` | `GET_ADDR` | - | Returnează valoarea curentă a `target_addr` |
| `0x09` | `FLASH_DISABLE_PROT` | `ARG1 = ucb_id` (`0`: PFlash, `1`: DFlash, `2`: DBG), `ARG2 = offset` DSPR | Deblochează temporar protecția UCB folosind parola de 256-bit (32B) din DSPR |
| `0x0A` | `DFLASH_PAGE_START` | `HIGH = page_addr` (aliniat 32B, ex. `0xAF000000`) | Intră în DFlash Page Mode (`0x5D`) |
| `0x0B` | `DFLASH_PAGE_WRITE` | `ARG2 = offset` în DSPR (față de `0x70000000`) | Încarcă 32B din DSPR și scrie pagina DFlash |
| `0x0C` | `BULK_READ` | `ARG2 = delay` in ms intre cadre, `HIGH = Length` in words (32bits) | Bulk read at specified address (using CMD 0x02 for setting that) |

## Compilare Locală sau pe GitHub
1. Urcă conținutul acestui folder într-un repository GitHub pe branch-ul `main`.
2. GitHub Actions va descărca automat toolchain-ul `tricore-elf-gcc` și va publica artifact-ul **`tc234-can-bsl`** (`tc234_bsl.bin`, `tc234_bsl.hex`, `tc234_bsl.elf`).