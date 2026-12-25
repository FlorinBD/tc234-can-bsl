# AURIX TC234 CAN Bootstrap Loader (BSL)

Second-stage Bootstrap Loader (BSL) bare-metal pentru microcontrolerul **Infineon AURIX TC234**, rulat din **CPU0 PSPR (`0xC0000000` / `0x70100000`)** prin **MultiCAN+ (CAN Node 0 pe P14.0 TX / P14.1 RX)**, cu compilare automată prin **GitHub Actions** (`tricore-elf-gcc`).

## Caracteristici
- **Adresa PSPR corectă pentru BootROM TC2xx (`0xC0000000`)**: BootROM-ul AURIX TC234 încarcă și execută codul CAN-BSL la adresa locală `CPU0_PSPR` (`0xC0000000`).
- **Păstrare hardware MultiCAN+ de la BootROM**: Refolosește direct configurația ceasului (`CAN_CLC`, `CAN_FDR`), baudrate-ul (`CAN_NBTR0`) și pinii (`P14.0`/`P14.1`) deja inițializate de BootROM, adăugând Message Objects `0x100` (CMD RX), `0x101` (RESP TX) și `0x102` (BURST RX).
- **Administrare locală Watchdog & ENDINIT**: Dezactivează CPU0 Watchdog și Safety Watchdog la pornire și gestionează secvențele Password/Modify Access pentru `ENDINIT` și `SAFETY ENDINIT`.
- **Acces Registre & RAM (DSPR `0x70000000`)**: Citire/scriere 32-bit la orice adresă (inclusiv registre protejate ENDINIT).
- **Deblocare UCB / Flash Protection**: Comanda hardware PMU0 `Disable Protection` (parolă 256-bit) pentru `UCB_PFLASH`, `UCB_DFLASH` și `UCB_DBG`.
- **Programare PFlash & DFlash0**: Ștergere sectoare logice (`0xA0000000` PFlash / `0xAF000000` DFlash) și scriere pagini (256B PFlash / 32B DFlash), cu protecție software anti-brick împotriva suprascrierii zonei UCB (`0xAF100000+`).
