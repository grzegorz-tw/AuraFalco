# Lista zakupowa szerokopasmowego radia AV, anten i osprzętu

> **Asana:** `1220629749206822` (*Zamówić szerokopasmowe radio AV, anteny i osprzęt*, termin: 2026-12-29)
> **Powiązane dokumenty:** [`av_link_options.md`](./av_link_options.md), [`streaming_tech_options.md`](./streaming_tech_options.md)
> **Status:** Konkretna lista gotowa do zamówienia (zestaw #1 rekomendowany 5 GHz **oraz** wariant #2 2,4 GHz na wypadek utrzymania decyzji o 2,4 GHz).
> **Uwaga:** Ceny są orientacyjne na rynek PL/UE (grudzień 2026) i należy je potwierdzić w koszyku przed finalizacją zakupu.

---

## 1. Zestaw #1 (REKOMENDOWANY) — 5 GHz `RTL8812AU` (z CE, OpenHD / WFB-ng)

Wybrany model: **ALFA Network AWUS036ACH-C (v2, USB-C, chipset Realtek RTL8812AU)** — **identyczny chipset po obu stronach** (Air + Ground), **z 1 sztuką zapasową** (razem **3 szt.** lub min. 2 szt. + 1 szt. budżetowy zapas `RTL8812AU`).

> **KRYTYCZNE ostrzeżenie przed rewizjami i podróbkami:**
> - Przed zakupem potwierdź w opisie sprzedawcy dokładny chipset: **Realtek `RTL8812AU`** (NIE `RTL8812BU`, NIE `RTL8811AU`, NIE `MT7612U`!).
> - Model **AWUS036ACH-C (v2)** ma złącze **USB-C** (stabilniejsze mechanicznie niż stare Micro-B 3.0). Oryginalne karty ALFA mają hologram/kod weryfikacyjny i wyższe wzmocnienie FEM niż tanie klony.
> - Na pokładzie (Air Unit) adapter można wyjąć z plastikowej obudowy i nakleić niskoprofilowe radiatory aluminiowe na układ RTL8812AU oraz wzmacniacze PA — oszczędza to ~20–25 g i znacząco poprawia chłodzenie!

| Poz. | Element / Konkretny model | Przeznaczenie | Ilość | Szac. cena jedn. | Razem (PLN) | Źródło PL/UE |
| :---: | :--- | :--- | :---: | :---: | :---: | :--- |
| 1 | **ALFA Network AWUS036ACH-C (v2, RTL8812AU, USB-C, 2× RP-SMA)** | Air + Ground + **1 zapas** (razem 3; min. 2) | **3 szt.** *(min. 2)* | ~320 PLN | **960 PLN** *(min. 640)* | Sklepy sieciowe PL / Allegro (autoryzowany dystr.) / Getic |
| 2 | **Antena 5 GHz LHCP/RHCP omni 2–3 dBi, RP-SMA male** *(np. Foxeer Lollipop 4 / Rush Cherry 5.8 GHz lub TrueRC Singularity — uwaga: polaryzacja identyczna na Air i GS!)* | Air Unit (2 szt. — diversity) | **2 szt.** | ~45 PLN | **90 PLN** | Sklepy FPV PL (77hobby / Rotorama / ABC-RC) |
| 3 | **Antena kierunkowa panel/patch 5 GHz ~9–12 dBi, RP-SMA male** *(np. Maple Wireless / TrueRC X2-AIR / L-Patch — zgodna polaryzacja z poz. 2!)* | Ground Station (kanał 1 — kierunek lotu) | **1 szt.** | ~140 PLN | **140 PLN** | Rotorama / 77hobby / sklepy FPV PL |
| 4 | **Antena 5 GHz omni 5 dBi, RP-SMA male** *(fabrycznie w zestawie z ALFA, + 1 szt. zapas FPV)* | Ground Station (kanał 2 — blisko/dookolna) | **1 szt.** *(zapas)* | ~45 PLN | **45 PLN** | Sklepy FPV PL |
| 5 | **Kabel pigtail elastyczny RP-SMA female ↔ RP-SMA male, RG316/RG178, 10–15 cm** | Odciążenie gniazd na karcie w kadłubie | **3 szt.** *(+1 zapas)* | ~18 PLN | **54 PLN** | Allegro / TME / sklepy FPV PL |
| 6 | **Kabel USB-C (kątowy 90° męski) ↔ Micro-USB OTG (męski), 15–20 cm, z krótkim przewodem zasilania** | Połączenie RPi Zero 2 W ↔ ALFA (Air) | **2 szt.** *(+1 zapas)* | ~25 PLN | **50 PLN** | Botland / Kamami / Allegro |
| 7 | **Kabel USB-A 3.0 ↔ USB-C (kątowy), ekranowany, 0,5 m** | Połączenie RPi 5 ↔ ALFA (Ground) | **2 szt.** *(+1 zapas)* | ~25 PLN | **50 PLN** | Botland / X-kom / TME |
| 8 | **Zestaw radiatorów aluminiowych 14×14×6 mm + taśma termoprzewodząca 3M 8810 (lub klej termoprzew.)** | Chłodzenie RTL8812AU (bez obudowy) i RPi Zero 2 W | **2 zest.** | ~20 PLN | **40 PLN** | Botland / Kamami |
| 9 | **Przetwornica step-down (buck) 5 V / 3 A (wejście 2S–4S LiPo), np. Pololu D24V22F5 (2,5 A) lub D36V28F5 (3 A+ / BEC Matek/Hobbywing 5 V 3–4 A)** | **OBOWIĄZKOWE** dedykowane zasilanie Air Unit (RPi Zero 2 W + karta Wi-Fi, **NIE z BEC ESC!**) | **2 szt.** *(+1 zapas)* | ~55 PLN | **110 PLN** | Botland / 77hobby / TME |
| 10 | **Kondensator Low-ESR 470 µF / 16–25 V** | Filtracja szpilków prądowych TX na szynie 5 V AV | **4 szt.** | ~3 PLN | **12 PLN** | TME / Botland |
| 11 | **Kamerka CSI do RPi Zero 2 W** *(np. Raspberry Pi Camera Module 3 Standard lub Wide, z krótką taśmą 22-pin↔15-pin CSI Zero!)* | Kamera AV (sprawdź czy nie masz już w projekcie) | **1 szt.** *(opcj.)* | ~120–170 PLN | **145 PLN** | Botland / Kamami |
| | **SUMA (bez kamery, z 1× zapasowym radiem)** | | | | **~1551 PLN** *(~1231 PLN przy 2× ALFA)* | |

> **Ważna uwaga o antenach na pasmo 5,47–5,725 GHz vs 5,8 GHz:** Większość anten FPV (np. Lollipop) jest strojona na 5,6–5,9 GHz — na kanałach **5,50–5,70 GHz (RLAN DFS)** SWR pozostaje akceptowalny, ale **najlepiej unikać wąskopasmowych anten strojonych wyłącznie pod 5,85+ GHz**. Dla maksymalnej kompatybilności z 5,47–5,725 GHz używaj anten szerokopasmowych **5,1–5,9 GHz** (lub fabrycznych dual-band 2,4/5 GHz do pierwszych testów).
> **Zgodność UE:** `AWUS036ACH-C` posiada deklarację CE. Podczas lotów w Polsce bez indywidualnego pozwolenia utrzymuj moc TX tak, by **EIRP ≤ 25 mW w 5725–5875 MHz** lub pracuj w **5470–5725 MHz (≤ 1 W EIRP, wymagania DFS/TPC)**; dla mocy anteny kierunkowej uwzględnij jej zysk ($P_{\text{TX}} = \text{EIRP}_{\max} - G_{\text{ant}} + L_{\text{kabla}}$).

### Opcja ekonomiczna 5 GHz (uwaga — **brak CE!**): `LB-Link BL-M8812EU2`
Jeśli priorytetem jest **minimalna masa (~5 g goła płytka)** i niższa cena (~75–110 PLN/szt.), zamiast `AWUS036ACH-C` można zamówić **3 szt. `BL-M8812EU2` (2× U.FL, chipset RTL8812EU)** + **4× pigtail U.FL/IPEX1 → RP-SMA female (10–15 cm)** + **radiatory 25×25 mm + mały wentylator 5 V**. **Koniecznie** zasilać z dedykowanego bucka **5 V ≥ 3 A** (szczytowy prąd TX 1,8–2,1 A!) i ręcznie ograniczyć moc TX (`driver_txpower_override`). **Zastrzeżenie:** brak oficjalnej certyfikacji CE/FCC — użycie w UE wyłącznie na odpowiedzialność użytkownika.

---

## 2. Zestaw #2 (WARIANT 2,4 GHz — jeśli użytkownik wybierze wyłącznie 2,4 GHz)

Zamiast przestarzałego `AR9271` (porzuconego przez OpenHD 2.5+), zamawiamy **dual-band 2,4/5 GHz**, aby nie zamykać sobie drogi do 5 GHz!

| Poz. | Element / Konkretny model | Przeznaczenie | Ilość | Szac. cena jedn. | Razem (PLN) | Uwagi |
| :---: | :--- | :--- | :---: | :---: | :---: | :--- |
| 1 | **ALFA Network AWUS036ACH-C (v2, RTL8812AU)** *(lub budżetowo 3× adapter **RTL8812BU** z zewn. antenami RP-SMA, ~80–120 PLN/szt.)* | Air + Ground + **1 zapas** (praca na 2,4 GHz) | **3 szt.** *(min. 2)* | ~320 PLN *(lub ~100)* | **960 PLN** *(lub ~300)* | Dual-band! Nie mieszać chipsetów. |
| 2 | **Antena 2,4 GHz omni 2–3 dBi, RP-SMA male** *(krótka, lekka, np. dipole/flex 2,4 GHz)* | Air Unit (2 szt.) | **2 szt.** | ~25 PLN | **50 PLN** | Fabryczne anteny ALFA 5 dBi są za długie/ciężkie na skrzydło. |
| 3 | **Antena kierunkowa panel/patch 2,4 GHz 8–10 dBi, RP-SMA male** *(np. Alfa APA-M04 / panel 2,4 GHz)* | Ground Station (kierunek lotu) | **1 szt.** | ~80 PLN | **80 PLN** | Pozwala utrzymać link 0,5–1 km przy **100 mW EIRP** (UWAGA: zmniejsz moc karty o zysk anteny!). |
| 4 | **Pigtaile RP-SMA female ↔ RP-SMA male (10–15 cm) + kable OTG/USB-C + radiatory + dedykowany buck 5 V/3 A** | Identyczne jak w Zestawie #1 (poz. 5–10) | **1 kompl.** | — | **~302 PLN** | Obowiązkowy oddzielny buck 5 V/3 A. |
| | **SUMA (z 3× ALFA / z 3× RTL8812BU)** | | | | **~1392 PLN / ~732 PLN** | |

> **UWAGA dla pasma 2,4 GHz (UKE):** Maksymalna moc **100 mW EIRP (20 dBm)** — w przypadku anteny panelowej 8 dBi na GS należy ustawić moc nadawania karty na max **~12 dBm** (uwzględniając ~1 dB strat kabla = 13 dBm na wyjściu karty). Pamiętaj też, że jeśli jakiekolwiek inne urządzenie w okolicy (lub aparatura RC innej osoby) nadaje na 2,4 GHz, dojdzie do silnych zakłóceń.

---

## 3. Czego **NIE** kupować (częste pułapki)

- **TP-Link TL-WN722N v2 / v3** — inne chipsety (RTL8188EUS), nie nadają się do OpenHD/WFB-ng (działała tylko v1, i tak porzucona w OpenHD 2.5+!).
- **Mieszane pary chipsetów** (np. jedna karta `RTL8812AU` + jedna `RTL8812BU`).
- **Tanie „no-name” adaptery bez określonego chipsetu w opisie** — producenci zmieniają układy w kolejnych partiach bez zmiany nazwy modelu.
- **Zasilanie RPi Zero 2 W + karty Wi-Fi bezpośrednio z BEC 5 V / 2 A regulatora ESC (T-Motor AT30A)** — grozi resetem (brownout) pod obciążeniem TX i zakłóceniem zasilania serw/FC!
