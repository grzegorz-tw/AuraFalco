# Wybór transceivera RC / telemetrii 868 MHz (EU868)

> **Asana:** `1219701225382293` (*Wybrać transceiver RC/telemetrii*, termin: 2026-12-30)
> **Powiązane zadania:**
> - `1219701225382317` (interfejs **3,3 V logic** na PCB XIAO RP2350 — **brak tolerancji 5 V na GPIO RP2350!**)
> - `1219701456547273` (`aura_proto` — szyfrowanie ChaCha20-Poly1305 + ochrona przed replay)
> **Data analizy:** 2026-12-22

---

## 1. Wymagania regulacyjne EU868 / Polska (UKE, CEPT ERC 70-03 Annex 1)

| Podpasmo EU868 | Szerokość pasma | Max moc (ERP) | Duty cycle (bez LBT+AFA) | Czas nadawania / s | Implikacja dla RC/telemetrii |
| :--- | :---: | :---: | :---: | :---: | :--- |
| **868,0 – 868,6 MHz** | 600 kHz | **25 mW ERP** (+14 dBm) | **1 %** (36 s / h) | **10 ms/s** | Za ciasne do ciągłego RC > 2 Hz! Dobre jedynie do rzadkiej telemetrii/beaconu lub z LBT+AFA. |
| **869,4 – 869,65 MHz** | **250 kHz** | **500 mW ERP** (+27 dBm) | **10 %** (360 s / h) | **100 ms/s** | **Docelowe podpasmo dla RC!** Uwaga: **szerokość kanału ≤ 250 kHz** (LoRa `BW500` **nie mieści się** w tym podpaśmie!). |

> **Uwaga prawna:** Wszystkie moduły o mocy wyjściowej **30 dBm (1 W)** (np. `E22-900M30S`) **przekraczają** dopuszczalny limit EU868 **500 mW ERP (+27 dBm)** w podpaśmie 869,4–869,65 MHz (z anteną dipolową +2,15 dBi jest to już ~24 dBm ERP dla +22 dBm TX, czyli **ok. 250 mW ERP** — legalne bez tłumika!). Stosowanie 30 dBm bez programowego ograniczenia mocy TX narusza przepisy UKE.

### Budżet łącza LOS @ 869,525 MHz
$\text{FSPL}(0{,}5\text{ km}) = 85{,}2\text{ dB}$, $\text{FSPL}(1{,}0\text{ km}) = 91{,}2\text{ dB}$, $\text{FSPL}(2{,}0\text{ km}) = 97{,}3\text{ dB}$.
Przy mocy TX `+22 dBm` (~158 mW), antenach dipolowych 2 dBi (straty 1 dB) i czułości:
- **GFSK 100 kbps:** ok. **−104 dBm** → na 1 km RX = `22 + 2 + 2 - 1 - 91.2 = -66.2 dBm` → **~38 dB marginesu!**
- **LoRa SF5 BW250:** ok. **−115 dBm** → na 1 km RX = `-66.2 dBm` → **~49 dB marginesu!** (Zasięg LOS liczony w kilometrach przy pełnej zgodności z EU868!).

---

## 2. Porównanie 5 konkretnych modułów 868 MHz

| # | Moduł | Układ RF | Interfejs | Zasilanie ($V_{CC}$) | Poziom logiki | Prąd TX (max) | Prąd RX | Moc max | Obudowa / Antena | Dostępność PL/UE & cena (szac.) |
| :---: | :--- | :--- | :--- | :---: | :---: | :---: | :---: | :---: | :--- | :--- |
| **1** | **Ebyte E22-900M22S** | **SX1262** (nowszy, GFSK + LoRa SF5–12, lepsza czułość i efektywność) | **SPI** (+ `BUSY`, `DIO1`, `RST`) | 1,8 – **3,7 V** (3,3 V idealne) | **3,3 V** (bezpośrednio zgodny z XIAO RP2350!) | ~110–120 mA @ +22 dBm | **~4,5–5,0 mA** | **+22 dBm** (~158 mW — legalne w 869,4–869,65!) | SMD 14×20 mm (IPEX / stamp) | Import/brokerzy UE (Ali/Mouser alt./CDEbyte) ~25–39 PLN |
| **2** | **Ebyte E22-900T22D** | SX1262 + wbudowany MCU | **UART** (`TX`, `RX`, `AUX`, `M0`, `M1`) | 2,6 – 5,5 V | 3,3 V / 5 V tolerant | ~110 mA @ +22 dBm | ~5,5 mA | +22 dBm | DIP 21×36 mm (wbud. SMA-K) | Import/brokerzy UE ~30–45 PLN |
| **3** | **HopeRF RFM95W-868S2R** | SX1276 (starszy, LoRa SF6–12 + FSK) | **SPI** (`DIO0..5`, `RST`) | 2,4 – **3,7 V** (3,3 V) | **3,3 V** | ~120 mA @ +20 dBm | ~10,3 mA | +20 dBm (~100 mW) | SMD 16×16 mm (pad ANT 50 Ω) | **TME Polska (na magazynie!)** ~25–38 PLN netto |
| **4** | **Ebyte E32-868T20D** | SX1276 + wbudowany MCU | **UART** (`TX`, `RX`, `AUX`, `M0`, `M1`) | 2,3 – 5,5 V (5 V dla pełnej mocy) | 3,3 V / 5 V tolerant | ~85–100 mA @ +20 dBm | ~10–15 mA | +20 dBm | DIP 21×36 mm (SMA) | Import / Allegro ~30–45 PLN |
| **5** | **Ebyte E22-900M30S** | SX1262 + zewnętrzny PA/LNA | **SPI** (`BUSY`, `DIO1`, `RST`) | 2,5 – 5,5 V (**5,0 V** dla 1 W) | **3,3 V CMOS — NIE toleruje 5 V!** | **~650–700 mA @ +30 dBm!** | ~10–15 mA | **+30 dBm (1 W — przekracza limit EU 500 mW!)** | SMD (większy, wymaga ekranowania i 1 A zasilania) | Import/brokerzy UE ~45–70 PLN |

> **Uwaga do modułów UART (`E22-900T22D`, `E32-868T20D`):** Wbudowany mikrokontroler dodaje nieprzewidywalne opóźnienie buforowania (zwykle kilkanaście–kilkadziesiąt ms), utrudnia precyzyjny pomiar czasu na powietrzu (duty-cycle enforcement) i uniemożliwia szybkie przełączanie RX/TX na poziomie przerwań (`DIO1`). Dla **RC z szyfrowaniem ChaCha20-Poly1305 i ścisłym watchdogiem failsafe** interfejs **SPI** jest znacznie lepszy.
> **Uwaga do `E22-900M30S`:** Wymaga dedykowanego zasilania 5 V ≥ 1 A + dużego kondensatora 100–470 µF, generuje silniejsze zakłócenia EMI w pobliskim GPS/magnetometrze i **wymaga obniżenia mocy TX do ≤ +25–27 dBm** w EU868 — w rezultacie na 1 km LOS nie daje żadnej praktycznej przewagi nad `E22-900M22S`, komplikując PCB i bilans mocy.

---

## 3. Airtime (ToA) i realna częstotliwość RC z narzutem ChaCha20-Poly1305

Warstwa `aura_proto` (AEAD RFC 8439 ChaCha20-Poly1305) dokłada do ładunku użytkowego (np. RC 12–20 B lub telemetria 20–32 B) stały narzut ramki: nagłówek (~16–18 B: magic, wersja, typ, adresy, epoch, seq, len) + **16 B tag Poly1305** + opcjonalnie 2 B CRC-16. Daje to realny rozmiar pakietu na radiu ok. **48 B (RC)** do **60 B (telemetria)**.

Dokładne obliczenia czasu na powietrzu (*Time on Air*, CR 4/5, preamble 8, explicit header + CRC w LoRa; 10 B preamble/sync/CRC w GFSK):

| Modulacja / Tryb | Czy mieści się w 869,4–869,65 MHz (250 kHz)? | ToA @ **48 B** | Max Hz @ **10% DC** | Max Hz @ **1% DC** | ToA @ **60 B** | Max Hz @ **10% DC** |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **LoRa SF5 BW500** *(tylko SX1262)* | **NIE** (500 kHz > 250 kHz) | 8,10 ms | *(tylko z LBT/w 868,0–868,6)* | 1,23 Hz | 9,70 ms | — |
| **LoRa SF5 BW250** *(tylko SX1262)* | **TAK** | 16,19 ms | **6,2 Hz** | 0,62 Hz | 19,39 ms | 5,2 Hz |
| **LoRa SF6 BW250** | **TAK** | 28,54 ms | 3,5 Hz | 0,35 Hz | 33,66 ms | 3,0 Hz |
| **LoRa SF5 BW125** *(tylko SX1262)* | **TAK** | 32,38 ms | 3,1 Hz | 0,31 Hz | 38,78 ms | 2,6 Hz |
| **GFSK 50 kbps** | **TAK** | 9,28 ms | **10,8 Hz** | 1,08 Hz | 11,20 ms | 8,9 Hz |
| **GFSK 100 kbps** *(≤200 kHz occ. BW)* | **TAK** | **4,64 ms** | **21,6 Hz** | 2,16 Hz | **5,60 ms** | **17,9 Hz** |
| **GFSK 150 kbps** | na granicy (~200–250 kHz)* | 3,09 ms | 32,3 Hz | 3,23 Hz | 3,73 ms | 26,8 Hz |
| **GFSK 250 kbps** | **NIE** (>250 kHz) | 1,86 ms | — | — | 2,24 ms | — |

*\*Wymaga weryfikacji szerokości zajętego widma (-20 dBc / 99% OBW) na analizatorze widma przy małym współczynniku dewiacji (np. BT=0,5, Fdev=35–50 kHz).*

**Wniosek kluczowy:** W **869,4–869,65 MHz (500 mW ERP, 10% DC)** najlepszą równowagę między zasięgiem, legalnością i responsywnością lotu daje **SX1262 (`E22-900M22S`) w trybie GFSK 100 kbps** — pozwala na **~15–18 Hz szyfrowanego RC (np. 48 B) + 2–3 Hz telemetrii** (na dzielonym paśmie z wyprzedzeniem czasowym), albo użycie **2 oddzielnych podpasm** (np. uplink RC na 869,525 MHz @ 10% DC + telemetria w 868,0–868,6 MHz @ 1% DC lub LBT+AFA) dla czystego budżetu bez kolizji!

> Uwaga o `aura_transport`: Ponieważ `aura_proto` korzysta z abstrakcyjnego interfejsu `aura_transport`, sterownik SPI dla SX1262 (np. lekki driver C) podepnie się bezpośrednio pod `send/recv/poll_rx_bytes/now_ms` bez zmian w warstwie kryptografii.

---

## 4. Rekomendacja i konkretny wybór zakupowy

### Rekomendacja główna (#1): **Ebyte `E22-900M22S` (SX1262, SPI, 3,3 V, +22 dBm)**
- **Dlaczego:**
  1. Pełna zgodność napięciowa i logiczna **3,3 V** z XIAO RP2350 (brak konwerterów poziomów, patrz zadanie `1219701225382317`).
  2. Wsparcie **GFSK 100 kbps + LoRa SF5** (niski czas na powietrzu pod szyfrowane ramki `aura_proto`).
  3. **+22 dBm (~158 mW)** mieści się w legalnym limicie **500 mW ERP** w 869,4–869,65 MHz bez tłumika (i pozwala zejść do +14 dBm w 868,0–868,6 MHz).
  4. **Połowa prądu RX** (~4,5 mA vs ~10,3 mA w RFM95W) oraz łatwe sterowanie przerwaniami (`DIO1` + `BUSY`).
- **Backup lokalny „kup od ręki w Polsce” (#2):** **HopeRF `RFM95W-868S2R`** z **TME Polska** — jeśli czas dostawy Ebyte'a będzie za długi na testy biurkowe w grudniu 2026! (Kosztuje ~25–38 PLN netto i ma identyczne 3,3 V SPI, ale starszy SX1276 bez SF5 i wyższy prąd RX).

### Rekomendacja złącza na PCB (`1219701225382317` / `@pcb-power-bom`)
Aby **nie blokować** projektu PCB jednym modułem, wyprowadź na płytce modularne złącze 3,3 V z sygnałami:
`3V3`, `GND`, `SPI_SCK`, `SPI_MOSI`, `SPI_MISO`, `SPI_NSS`, `RST`, `DIO1/IRQ`, `BUSY/AUX` (współdzielone/opcjonalne `UART_TX/RX` dla testów E22-900T22D!). Dla `E22-900M22S` wykonaj małą płytkę breakout (adapter SMD → goldpin 2,54 mm + gniazdo U.FL/SMA).

### Minimalny koszyk zakupowy (RC 868 MHz)
1. **3× Ebyte `E22-900M22S`** (Air + Ground + **1 zapas**) — ok. **95–115 PLN** *(+ opcjonalnie **2× HopeRF `RFM95W-868S2R`** z TME ~70 PLN jako natychmiastowy zestaw startowy)*.
2. **2× antena 868 MHz dipol 2 dBi** (złącze SMA / RP-SMA dopasowane do pigtaila; **1× lekka antena drutowa/flex** na skrzydło!) — ok. **40–70 PLN**.
3. **3× pigtail IPEX1/U.FL → SMA female (RG178, 10–15 cm)** — ok. **45 PLN**.
4. *(Dla Ground Control RPi 5)* **1× mostek USB-SPI** (lub mały XIAO RP2350 jako dedykowany modem USB-CDC ↔ SPI `E22-900M22S`, ok. **25–35 PLN**) — dzięki temu **ten sam** kod `aura_proto` + driver SX1262 działa po obu stronach łącza!
