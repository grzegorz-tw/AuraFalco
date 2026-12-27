# Technologia streamingu audio-wideo — porównanie 4 opcji

> **Asana:** `1219701225382406` (*Wybrać technologię streamingu*, termin: 2026-12-22)
> **Sprzęt docelowy:**
> - **Air Unit (kandydat):** Raspberry Pi Zero 2 W (4× Cortex-A53 @ 1 GHz, **512 MB RAM**, USB 2.0 OTG, sprzętowy enkoder **H.264 1080p30** na VideoCore IV — brak sprzętowego H.265/VP8/VP9!).
> - **Ground Control:** Raspberry Pi 5 (4× Cortex-A76 @ 2,4 GHz, 4–8 GB RAM, brak sprzętowego enkodera H.264, ale mocne CPU + dekoder HEVC; dekodowanie H.264 1080p30/60 w software bez problemu).
> - **Wymaganie audio:** Dwukierunkowy dźwięk (**full-duplex audio**: mikrofon Air → GS oraz mikrofon GS → głośnik/słuchawki Air, kodek Opus).
> - **Uwaga:** RPi Zero 2 W wymaga **oszczędności RAM** i minimalnego narzutu CPU, więc enkoder wideo **musi** korzystać ze sprzętowego bloku H.264 (`rpicam-vid` / V4L2 M2M `bcm2835-codec`).

---

## 1. Porównanie 4 konkretnych technologii

| Kryterium | **1. OpenHD / WFB-ng + kanał boczny Opus** | **2. WebRTC + Opus (full-duplex)** | **3. SRT + Opus** | **4. RTP/UDP (+FEC) + Opus** |
| :--- | :--- | :--- | :--- | :--- |
| **Opóźnienie szkło-szkło (typowe)** | **~60–110 ms** (najniższe; brak handshake/ARQ wideo) | **~80–180 ms** (dobrze zestrojony H.264 + Opus) | **~150–400 ms** (ARQ bufor `latency` ≥ 2–3× RTT) | **~70–140 ms** (z lekkim FEC / małym jitter bufferem) |
| **Odporność na utratę pakietów (RF)** | **Znakomita** — natywny **FEC (Reed-Solomon)** + broadcast bez ponownego łączenia/retransmisji | **Dobra** — NACK/PLI/FIR + Opus FEC/PLC; **wymaga połączenia IP** (stalls przy zaniku zasięgu) | **Bardzo dobra dla stabilnego IP**, ale **ARQ generuje skoki opóźnienia** przy słabym RF | **Bardzo dobra z FEC** (np. `ulpfec`/`rtx` lub WFB-ng/custom RS); brak samowolnego zawieszania strumienia |
| **Audio full-duplex** | Nie natywne wideo-downlinku → **osobny strumień Opus/UDP lub MAVLink/WFB-ng tunnel** (16–32 kbps na kierunek) | **Natywne, najlepsze** — AEC (eliminacja echa), jitter buffer, Opus DTX/FEC w jednym stosie | **Słabe dla full-duplex** — 2 niezależne strumienie SRT (Air→GS i GS→Air), brak wbudowanego AEC | **Bardzo dobre przy dedykowanym stosie** — 2 strumienie RTP/Opus + opcjonalny WebRTC APM/SpeexDSP dla AEC |
| **Synchronizacja A/V** | **Ręczna / prosta** (osobny kanał audio → NTP/PTP lub tolerancja ~50 ms; akceptowalne dla interkomu/nasłuchu) | **Natywna (RTCP SR)** — automatyczna synchronizacja A/V i korekcja dryftu zegara | **Natywna (MPEG-TS PTS/PCR)** | **Natywna (RTCP SR)** przy wspólnym zegarze sesji |
| **Szyfrowanie** | **WFB-ng: Libsodium (ChaCha20/X25519)**; OpenHD wspiera szyfrowane linki | **Obowiązkowe DTLS-SRTP** (AES/AEAD) | **Natywne AES-128/256** (passphrase) | **SRTP (libsrtp2)** lub warstwa **WireGuard / ChaCha20-Poly1305** |
| **Wykonalność na RPi Zero 2 W (CPU/RAM)** | **Wysoka** — H.264 sprzętowy + lekki `wfb_tx` (~20–35% CPU, ~60–110 MB RAM); uwaga na pełny OpenHD (cięższy niż sam `wfb-ng`) | **Średnia / na granicy!** Stos `pion`/`libwebrtc`/GStreamer `webrtcbin` + AEC może zająć **45–70% CPU i 120–250 MB RAM**; **brak miejsca na VP8/AV1 SW** — tylko H.264 pass-through! | **Wysoka** — `rpicam-vid` + GStreamer `srtsink` (~25–40% CPU, ~80–120 MB RAM) | **Najwyższa** — `rpicam-vid` + GStreamer `rtph264pay`/`rtpopuspay` (~15–30% CPU, **~50–90 MB RAM**) |
| **Wykonalność na RPi 5 (GC)** | **Wysoka** (OpenHD QOpenHD / GStreamer `udpsrc` / Qt6 `aura_gc`) | **Wysoka** (`libdatachannel`/`webrtcbin`/Chromium) | **Wysoka** (GStreamer `srtsrc` / FFmpeg) | **Najwyższa** (GStreamer / Qt6 Multimedia / FFmpeg) |
| **Kluczowe biblioteki (C/C++/Linux)** | `wfb-ng` (C++/libsodium), `rpicam-apps`, `libopus`, GStreamer | `GStreamer webrtcbin`, `libdatachannel` (C++), `Pion` (Go), `libwebrtc` (ciężka kompilacja!) | `libsrt`, `GStreamer gst-plugins-bad` (`srtsink`/`srtsrc`), `libopus` | `GStreamer` (`rtp`, `rtpopus`, `udpsink`), `libsrtp2`, `libopus`, `speexdsp` (opcjonalnie AEC) |
| **Praca bez infrastruktury IP (surowy RF)** | **TAK** (broadcast monitor mode; zero czasu re-asocjacji Wi-Fi!) | Nie (wymaga Wi-Fi AP/STA lub tunelu IP nad WFB-ng) | Nie (wymaga stabilnego IP/Wi-Fi lub tunelu) | **TAK** (nad tunelem IP **lub** bezpośrednio spakowane do `wfb-ng`!) |

---

## 2. Analiza szczegółowa pod kątem Aura Falco

1. **Opcja 1 — `WFB-ng` (rdzeń OpenHD) + kanał boczny `Opus` (RTP/UDP przez tunel WFB-ng):**
   - **Najlepsza odporność w locie.** Brak „zamarzania” obrazu i długiej re-asocjacji Wi-Fi przy chwilowym zaniku zasięgu lub locie za przeszkodą.
   - `wfb-ng` używa tego samego modelu kryptograficznego co `aura_proto` (libsodium / nowoczesne AEAD), ma FEC (np. `k=8, n=12`) oraz tryb **tunnel (`wfb_tun`)** lub osobny `tx/rx` dla dwukierunkowego kanału Opus (np. 24 kbps uplink + 24 kbps downlink = marginalny narzut pasma!).
   - Na **RPi Zero 2 W** lepiej użyć **lekkiego `wfb-ng` + `rpicam-vid` + własny proces `aura_av`** niż pełnego obrazu OpenHD, który pochłania więcej RAM-u i zasobów.
2. **Opcja 2 — `WebRTC + Opus`:**
   - Znakomite audio full-duplex z AEC i natywną synchronizacją, **ale**: wymaga pełnego łącza IP (np. Wi-Fi 2,4 GHz lub 5 GHz AP), ma trudniejszą obsługę ponownego łączenia po utracie zasięgu RF i wyższe zużycie RAM na **RPi Zero 2 W** (szczególnie z ciężkim `libwebrtc` — jeśli już, użyć `libdatachannel` lub GStreamer `webrtcbin`).
   - Dobra opcja **do testów naziemnych i w wariancie 2,4 GHz standard Wi-Fi IP**.
3. **Opcja 3 — `SRT + Opus`:**
   - Proste w konfiguracji, świetne w stabilnych sieciach (LAN/LTE), ale mechanizm ARQ w SRT nie jest optymalny dla krytycznego czasowo lotu nad niestabilnym łączem radiowym, a audio full-duplex wymaga ręcznego zestawienia drugiego strumienia.
4. **Opcja 4 — `RTP/UDP (+FEC) + Opus`:**
   - Najlżejsza i najbardziej modułowa architektura (wzorowo integruje się z `aura_av` w C oraz `aura_gc` w Qt6/GStreamer). **Najlepiej traktować ją jako warstwę mediów nad `WFB-ng` (połączenie Opcji 1 + Opcji 4)** — dostajesz wtedy jednocześnie niskie opóźnienie, FEC, szyfrowanie i pełny dupleks Opus!

---

## 3. Rekomendacja

### Rekomendacja główna (#1): **Hybryda `WFB-ng` (transport RF z FEC i szyfrowaniem) + `RTP/H.264 + Opus` (warstwa mediów, Opcja 1 + 4)**
- **Wideo (Air → GS):** `rpicam-vid` (sprzętowy H.264 720p30/1080p30, intra-refresh, 2–6 Mbps) → `RTP/UDP` → `wfb_tx` (FEC + szyfrowanie libsodium) → GS `wfb_rx` → GStreamer/`aura_gc` (Qt6).
- **Audio full-duplex (Air ↔ GS):** PipeWire/ALSA → **Opus** (20 ms ramki, 24–32 kbps, in-band FEC, DTX) w `RTP/UDP` przenoszony przez **tunel `wfb-ng`** (lub osobny kanał WFB-ng z wyższym priorytetem). Opcjonalnie `speexdsp` po stronie RPi 5 (GS) do tłumienia echa.
- **Dlaczego:** Najniższe opóźnienie, zero zrywania połączenia Wi-Fi, doskonała praca na ograniczonych zasobach **RPi Zero 2 W (512 MB RAM)** oraz pełne szyfrowanie i FEC.

### Rekomendacja dla testów / scenariusza 2,4 GHz standard Wi-Fi (#2): **`RTP/UDP + Opus` (lub `WebRTC` przez `libdatachannel`) nad Wi-Fi IP / WireGuard**
- Przydatne w **fazie 1 (testy na biurku / pierwsze testy naziemne 2,4 GHz)** — uruchamia się w 15 minut na domowym routerze lub hotspocie RPi 5, a ta sama warstwa `RTP/H.264 + Opus` przenosi się potem 1:1 na `wfb-ng` bez przepisywania aplikacji `aura_av`!

---

## 4. Ryzyka i punkty do walidacji sprzętowej

- **Enkoder H.264 na RPi Zero 2 W:** Sprawdzić stabilność 720p30 @ 4 Mbps z `intra-refresh` (niskie skoki bitrate'u) i temperaturę SoC pod ciągłym obciążeniem w obudowie.
- **Eliminacja echa (AEC) na Air Unit:** Mikrofon w kadłubie jest blisko silnika/śmigła i ewentualnego głośnika; dla trybu Air→GS zalecany jest filtr górnoprzepustowy (>150–250 Hz) + bramka szumów/WebRTC NS.
- **Opóźnienie audio (20 ms vs 40 ms):** Na `wfb-ng` w jednym kanale sprawdzić wpływ krótkich ramek audio na narzut FEC/nagłówków radiowych.
