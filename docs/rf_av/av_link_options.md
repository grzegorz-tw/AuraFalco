# Szerokopasmowe łącze audio-wideo — porównanie opcji i rozstrzygnięcie 2,4 vs 5,8 GHz

> **Asana:** `1220558803181548` (*Wybrać szerokopasmowe łącze audio-wideo*, OVERDUE 2026-12-15)
> **Status:** Do decyzji użytkownika (rekomendacja gotowa poniżej)
> **Data analizy:** 2026-12-22

---

## 1. Krytyczna sprzeczność w dokumentacji projektu

W zadaniu oraz opisie projektu występują dwa sprzeczne założenia dotyczące pasma AV:

1. **Opis projektu / notatki zadania:** zakładają podejście *compatibility-first* dla **OpenHD w paśmie 5,8 GHz** (np. chipsety RTL8812AU / RTL8812EU).
2. **Komentarz z 2026-12-17:** wskazuje wprost: *„Potwierdzony jest tylko zamiar użycia pasma 2,4 GHz dla AV”*.

Dodatkowo **współczesne wersje OpenHD (2.5+) oficjalnie porzuciły wsparcie dla starszych kart 2,4 GHz Atheros AR9271** (np. `AWUS036NHA`, `TL-WN722N v1`) ze względu na brak wsparcia dla nowoczesnych szerokości kanałów i częstotliwości FPV. Oznacza to, że **wybór „2,4 GHz + OpenHD” nie jest już trywialny** — wymaga albo standardowego Wi-Fi (IP/WebRTC/SRT/RTP), albo dual-band RTL8812AU/BU pracującego na 2,4 GHz (z dużym ryzykiem zakłóceń).

### Wymagania i ograniczenia regulacyjne w Polsce / UE (UKE, CEPT)

| Pasmo | Zakres częstotliwości | Max moc promieniowana (PL/UE bez pozwolenia) | Warunki dodatkowe |
| :--- | :--- | :--- | :--- |
| **2,4 GHz RLAN/SRD** | 2400 – 2483,5 MHz | **100 mW EIRP** (20 dBm) | Klasa 1, bez DFS; bardzo zatłoczone (Wi-Fi, BT, RC 2,4 GHz, kuchenki). |
| **5 GHz RLAN (UNII-2 Ext)** | **5470 – 5725 MHz** | **1 W EIRP** (30 dBm) | Klasa 1, **obowiązkowe DFS + TPC** (ochrona radarów meteo/wojskowych). |
| **5,8 GHz SRD** | **5725 – 5875 MHz** | **25 mW EIRP** (14 dBm) | Generyczny limit SRD w UE/PL (dla standardowych nadajników bez dedykowanego zezwolenia/mitigacji). |

> **Uwaga prawna:** W trybie surowej iniekcji pakietów (*monitor mode* / OpenHD / WFB-ng) sterownik nie wykonuje automatycznego DFS/TPC ani nie zawsze respektuje limity EIRP (szczególnie przy `driver_txpower_override` i antenach kierunkowych). Użytkownik odpowiada za ustawienie mocy nadawania zgodnej z prawem UKE w miejscu lotów (np. nie przekraczać 25 mW EIRP w 5725–5875 MHz; dla mocy >25 mW używać wyłącznie kanałów w 5470–5725 MHz z poszanowaniem stref radarowych / lub posiadać stosowne uprawnienia).

---

## 2. Budżet łącza LOS (0,5 km i 1,0 km) — obliczenia FSPL

Wzór: $\text{FSPL [dB]} = 20\log_{10}(d_{\text{km}}) + 20\log_{10}(f_{\text{MHz}}) + 32{,}45$.

| Częstotliwość | FSPL @ 0,5 km | FSPL @ 1,0 km | FSPL @ 2,0 km |
| :--- | :---: | :---: | :---: |
| **2437 MHz** (2,4 GHz ch. 6) | 94,2 dB | 100,2 dB | 106,2 dB |
| **5580 MHz** (5 GHz DFS ch. 116) | 101,4 dB | 107,4 dB | 113,4 dB |
| **5785 MHz** (5,8 GHz ch. 157) | 101,7 dB | 107,7 dB | 113,7 dB |

Założenia marginesu:
- Przykładowa czułość odbiornika przy ~6–10 Mbps w kanale 20 MHz (MCS1–MCS2, FEC/WFB-ng lub 802.11n): ok. **−86 do −90 dBm**; w szerszym paśmie / wyższym MCS (802.11ac): ok. **−80 do −84 dBm**.
- Straty kabli/złączy (U.FL–SMA + pigtail): ok. **1,5–2,5 dB** łącznie.
- Zysk anten: omni 2–3 dBi (Air) + omni 5 dBi lub panel 9–12 dBi (GS).
- **Wniosek:** Nawet przy **legalnym 100 mW EIRP (20 dBm) na 2,4 GHz** lub **1 W EIRP (30 dBm) na 5,5 GHz (RLAN)** poziom odbierany na 1 km wynosi odpowiednio:
  - 2,4 GHz (20 dBm EIRP, RX +5 dBi, straty 2 dB): `20 + 5 - 2 - 100.2 = -77.2 dBm` (**~9–13 dB marginesu**, ale wrażliwe na tło zakłóceń −85..−90 dBm w mieście!).
  - 5,5 GHz (30 dBm EIRP, RX +5 dBi, straty 2 dB): `30 + 5 - 2 - 107.4 = -74.4 dBm` (**~12–16 dB marginesu** przy dużo niższym tle zakłóceń!).
  - 5,8 GHz SRD (14 dBm EIRP = 25 mW, RX +12 dBi panel, straty 2 dB): `14 + 12 - 2 - 107.7 = -83.7 dBm` (**marginalne** dla zwykłego Wi-Fi na 1 km, działające wyłącznie przy wąskim kanale 5/10 MHz, niskim MCS i antenie kierunkowej!).

---

## 3. Porównanie 5 konkretnych opcji

| # | Opcja / Pasmo | Przykładowy sprzęt (Air / Ground) | Limit UKE EIRP | Zakłócenia | Margines LOS 1 km (legalny) | Zgodność z OpenHD | Masa (Air, radio+antena) | Ciepło / Zasilanie (Air) | Koszt pary (szac.) |
| :---: | :--- | :--- | :--- | :--- | :--- | :--- | :---: | :--- | :---: |
| **1** | **5 GHz RLAN (5,47–5,725) / 5,8 GHz — OpenHD/WFB-ng `RTL8812AU`** | Air: **ALFA AWUS036ACH** (wyjęty z obudowy lub OEM RTL8812AU) + 2× omni 5 GHz<br>GS: **ALFA AWUS036ACH-C v2** + panel/omni | **1 W EIRP** (5,47–5,725 DFS)<br>25 mW (5,725–5,875) | **Niskie** (brak typowego tła 2,4 GHz) | **Wysoki** (12–16 dB @ 1 W / DFS; **niski** @ 25 mW) | **Natywna (złoty standard)** | ~45–75 g (z obudową ~70 g + anteny) | Średnie–wysokie; 5 V ~0,8–1,2 A; **radiator + nawiew** | ~550–700 PLN (2× ALFA) |
| **2** | **5 GHz — OpenHD/WFB-ng `RTL8812EU` (`BL-M8812EU2`)** | Air: **LB-Link BL-M8812EU2** (32×32 mm, 2× U.FL) + radiator<br>GS: BL-M8812EU2 lub drugi identyczny | j.w. (**UWAGA: brak CE/FCC!** maks. sprz. +29 dBm) | **Niskie** | **Bardzo wysoki** (czuły FEM, ale wymaga obniżenia mocy dla PL/UE) | **Natywna (OpenHD v2.6.3+)** | **~15–25 g** (płytka ~5 g + radiator + anteny) | **Bardzo wysokie!** 5 V **1,8–2,1 A peak**; wymagany oddzielny buck 5 V/3 A + radiator | ~180–260 PLN (+ przesyłka/import) |
| **3** | **2,4 GHz — Standardowe Wi-Fi (`RTL8812AU` lub `RTL8812BU` w trybie IP/AP lub WFB-ng)** | Air: lekki adapter **RTL8812BU** (AC1200/AC1300) lub **AWUS036ACH** na 2,4 GHz<br>GS: **AWUS036ACH** / RPi 5 AP+antena | **100 mW EIRP** (20 dBm) | **Wysokie** (Wi-Fi, BT, RC 2,4 GHz w pobliżu) | **Średni** (9–13 dB w otwartym polu; spada w terenie zurbanizowanym) | **Częściowa / eksperymentalna** (OpenHD preferuje 5 GHz; lepiej WebRTC/SRT/RTP) | ~20–45 g | Średnie; 5 V ~0,5–0,9 A | ~200–450 PLN |
| **4** | **2,4 GHz — Legacy `AR9271` (`AWUS036NHA` / `TL-WN722N v1`)** | Air/GS: `AWUS036NHA` (UWAGA: **wyłącznie v1** dla WN722N — v2/v3 to inne chipy!) | **100 mW EIRP** (20 dBm) | **Wysokie** | Średni–niski (max 802.11n 1T1R, brak MIMO) | **ODRZUCONE** (porzucone od OpenHD 2.5+) | ~35–55 g | Niskie; 5 V ~0,4–0,6 A | ~200–320 PLN (rynek wtórny) |
| **5** | **5 GHz — gotowy ekosystem OpenHD/WFB-ng `RTL8812BU` (AC1200/1300 z U.FL/SMA)** | Air: markowy dongle **RTL8812BU** (np. Alfa AWUS036AC-podobny / mod U.FL)<br>GS: **AWUS036ACH** lub RTL8812BU | **1 W EIRP** (5,47–5,725 DFS)<br>25 mW (5,725–5,875) | **Niskie** | Średni–wysoki (niższa moc TX niż EU2/ACH w części modeli) | **Wspierana** (zalecane **nie mieszać** różnych chipsetów na jednym łączu!) | ~20–35 g | Niskie–średnie; 5 V ~0,6–0,9 A | ~160–300 PLN |

> **Ważna zasada OpenHD:** Nie mieszaj różnych chipsetów na jednym łączu (np. Air `RTL8812EU` + GS `RTL8812AU`) — różne zachowanie sterowników powoduje problemy z timingiem pakietów i diversity. Użyj **identycznego chipsetu** po obu stronach.

---

## 4. Rekomendacja

### Rekomendacja główna (#1): **Opcja 1 — 5 GHz (`RTL8812AU`, np. `ALFA AWUS036ACH-C v2` z CE)**
- **Dlaczego:** Jedyne rozwiązanie łączące: (1) legalne oznakowanie CE i dostępność w Polsce, (2) pełną, dojrzałą zgodność z OpenHD/WFB-ng, (3) możliwość pracy na kanałach **5,47–5,725 GHz** (dużo mniejsze zakłócenia niż 2,4 GHz), (4) pewny margines na **0,5–1 km LOS**.
- **Kompromis:** Masa (z obudową ~70 g; bez obudowy i z lekkimi pigtailami można zejść poniżej ~40 g — w budżecie 1,5 kg AUW jest to akceptowalne) oraz cena (~300–360 PLN/szt.).
- **Alternatywa masowo-budżetowa w 5 GHz (Opcja 2 — `BL-M8812EU2`):** Najlepszy stosunek masy (~5 g bez radiatora) i ceny (~15–25 USD/szt.), **ale** brak CE/FCC, wymaga **dedykowanego bucka 5 V/3 A** (do 2,1 A peak) oraz solidnego radiatora z nawiewem.

### Rekomendacja awaryjna dla 2,4 GHz (#1 2,4 GHz): **Opcja 3 — Dual-band `RTL8812AU` (lub `RTL8812BU`) uruchomiony na 2,4 GHz w trybie IP (WebRTC/SRT/RTP)**
- **Dlaczego:** Jeśli komentarz z 2026-12-17 jest wiążącym wymogiem projektowym (tylko 2,4 GHz), **nie kupuj `AR9271`/`TL-WN722N v1`**, lecz **sprzęt dual-band (`RTL8812AU`)**. Pozwala on wystartować na 2,4 GHz (testy w otwartym polu 0,5–1 km, 100 mW EIRP), a w razie zbyt dużych zakłóceń przełączyć się programowo na 5 GHz **bez ponownego zakupu radia**.

---

## 5. Decyzja wymagana od użytkownika (zamknięcie sprzeczności)

1. **Czy potwierdzasz rezygnację z ograniczenia „wyłącznie 2,4 GHz” na rzecz dual-band `RTL8812AU` (5 GHz jako pasmo docelowe, 2,4 GHz jako backup)?**
2. **Czy akceptujesz brak CE w `BL-M8812EU2` (oszczędność ~40 g i ~300 PLN), czy zostajemy przy `ALFA AWUS036ACH-C v2` z CE?**
3. Po potwierdzeniu pasma zaktualizuj komentarz w zadaniu `1220558803181548` i użyj gotowej listy zakupowej w [`av_shopping_list.md`](./av_shopping_list.md).
