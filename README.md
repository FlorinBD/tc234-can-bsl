# AURIX TC234 CAN Bootstrap Loader (BSL)

Second-stage Bootstrap Loader (BSL) bare-metal pentru microcontrolerul **Infineon AURIX TC234**, rulat din **CPU0 Local PSPR (`0xC0000000`)** prin **MultiCAN+ (CAN Node 1 pe P14.0 TX / P14.1 RX)**, cu compilare automată prin **GitHub Actions** (`tricore-elf-gcc`).

## Caracteristici
- **Adresa oficială CPU0 Local PSPR (`0xC0000000`)**: Conform documentației Infineon AURIX TC2xx/TC3xx CAN-BSL, BootROM-ul descarcă payload-ul în `CPU0_PSPR` (`0xC0000000`) și face jump direct la `0xC0000000`.
- **Reutilizare curată a Message Objects-urilor MultiCAN+**: Refolosește ceasul (`CAN_CLC`, `CAN_FDR`), baudrate-ul (`CAN_NBTR0`) și pinii (`P14.0`/`P14.1`) deja inițializate de BootROM și reconfigurează `MO0` (RX `0x100`), `MO1` (TX `0x101`) și `MO2` (Burst RX `0x102`).
- **Stivă sigură în DSPR (stivă sub `0x7001A000`, CSA `0x7001A000-0x7001BFFF`, zonă protejată de la `0x70018000`)**: Compatibilă cu toate variantele de memorie TC234 (120 KB și 184 KB DSPR).
- **Administrare locală Watchdog & ENDINIT**: Dezactivează CPU0 Watchdog și Safety Watchdog la pornire și gestionează secvențele Password/Modify Access pentru `ENDINIT` și `SAFETY ENDINIT`.
- **Deblocare UCB / Flash Protection**: Comanda hardware PMU0 `Disable Protection` (parolă 256-bit) pentru `UCB_PFLASH`, `UCB_DFLASH` și `UCB_DBG`.
- **Programare PFlash & DFlash0**: Ștergere sectoare logice (`0xA0000000` PFlash / `0xAF000000` DFlash) și scriere pagini (256B PFlash / 32B DFlash), cu protecție software anti-brick împotriva suprascrierii zonei UCB (`0xAF100000+`).


## Trap-uri
Un acces invalid răspunde pe `0x101` cu status `0x0000EE7x` (x = clasa trap-ului) și data = TIN, apoi BSL-ul continuă.


## Bit timing CAN
La pornire la rece, NBTR = `0x3Exx` (20 TQ) produce erori de ACK. BSL-ul il schimba in `0x7Fxx` (25 TQ), cu acelasi prescaler. Testat pe TC234 la 500k.
