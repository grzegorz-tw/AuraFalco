# Runbook systemu Linux na Raspberry Pi (RPi 5 GC + RPi Zero 2 W Air)

> **Asana:** `1219701225382380` (*Przygotować system Linux na RPi*, termin: 2026-12-22)
> **Skrypty w repozytorium:**
> - [`scripts/rpi/setup_rpi5_gc.sh`](../../scripts/rpi/setup_rpi5_gc.sh) — konfiguracja **Ground Control (Raspberry Pi 5)**
> - [`scripts/rpi/setup_rpi_zero2w_av.sh`](../../scripts/rpi/setup_rpi_zero2w_av.sh) — konfiguracja **Air Unit (Raspberry Pi Zero 2 W)**
> - [`scripts/rpi/verify_rpi.sh`](../../scripts/rpi/verify_rpi.sh) — automatyczna lista kontrolna (health check)
> - [`scripts/rpi/systemd/`](../../scripts/rpi/systemd/) — szablony usług `systemd`

---

## 1. Wybór systemu operacyjnego

| Urządzenie | Zalecany obraz OS | Architektura | Uzasadnienie |
| :--- | :--- | :---: | :--- |
| **Raspberry Pi 5 (Ground Control)** | **Raspberry Pi OS Lite (64-bit) — Bookworm (Debian 12)** *(lub **Trixie / Debian 13** po zweryfikowaniu sterowników `rtl8812au`/`wfb-ng`)* | `aarch64` | Najstabilniejszy kernel i DKMS dla `rtl8812au`/`rtl88x2eu` oraz pakietów `rpicam-apps`, `pipewire`, `gstreamer1.0`. Brak zbędnego pulpitu (Qt6 `aura_gc` uruchamiane na KMS/DRM lub X11/Wayland według potrzeby). |
| **Raspberry Pi Zero 2 W (Air Unit)** | **Raspberry Pi OS Lite (64-bit) — Bookworm (Debian 12)** *(sprawdź zgodność z presetem `av-pi-aarch64` w `BUILDING.md`!)* | `aarch64` | Zgodność ze wspólnym toolchainem `av-pi-aarch64` i niskie zużycie RAM (bez GUI). **Uwaga:** na 512 MB RAM wyłącz zbędne usługi (Bluetooth, triggerhappy, avahi jeśli zbędne, swap na SD lub ograniczony zram). |

> **Uwaga o Bookworm vs Trixie:** Oba systemy korzystają z **`rpicam-apps`** (zastąpiło `raspivid`/`raspistill`) i **`pipewire` + `wireplumber`**. Jeśli używasz zewnętrznych sterowników Wi-Fi (`aircrack-ng/rtl8812au` lub `svpcom/rtl88x2eu`), na świeżym jądrze Trixie (Debian 13) upewnij się, że DKMS kompiluje się bez błędów przed wyjazdem w pole — do czasu potwierdzenia **Bookworm 64-bit Lite jest bezpiecznym wyborem produkcyjnym**.

---

## 2. Kolejność wdrożenia (Deployment Workflow)

### Krok 1: Wgranie obrazu przez Raspberry Pi Imager
W ustawieniach **OS Customisation**:
- Hostname: `aura-gc` (RPi 5) / `aura-air` (RPi Zero 2 W).
- Użytkownik: `aura` (wyłącz logowanie hasłem SSH — **wklej swój klucz publiczny SSH**!).
- Strefa czasowa: `Europe/Warsaw`, kraj Wi-Fi: **`PL`** (krytyczne dla legalnych kanałów regulacyjnych `iw reg get`!).
- Dla testów wstępnych skonfiguruj domowe Wi-Fi (po uruchomieniu łącza `wfb-ng` karta AV zostaje wyjęta spod zarządzania `NetworkManager`!).

### Krok 2: Kopiowanie i uruchomienie skryptów (idempotentne!)
Skrypty można uruchamiać wielokrotnie bez niszczenia konfiguracji (`sudo`).

Na **Raspberry Pi 5 (Ground Control)**:
```bash
scp -r scripts/rpi aura@aura-gc.local:/home/aura/rpi-setup
ssh aura@aura-gc.local
cd /home/aura/rpi-setup
sudo ./setup_rpi5_gc.sh
sudo reboot
```

Na **Raspberry Pi Zero 2 W (Air Unit)**:
```bash
scp -r scripts/rpi aura@aura-air.local:/home/aura/rpi-setup
ssh aura@aura-air.local
cd /home/aura/rpi-setup
sudo ./setup_rpi_zero2w_av.sh
sudo reboot
```

### Krok 3: Weryfikacja po restarcie
```bash
# Na RPi 5:
./verify_rpi.sh gc
# Na RPi Zero 2 W:
./verify_rpi.sh air
```

---

## 3. Co konfigurują skrypty

1. **Aktualizacja i zależności bazowe:** `build-essential`, `cmake`, `ninja-build`, `git`, `python3`, `libopus-dev`, `gstreamer1.0-*`, `rpicam-apps`, `libsodium-dev`, `i2c-tools`, `usbutils`, `iw`, `rfkill`, `ufw`, `fail2ban`, `logrotate`.
2. **Hardening SSH i sieć:**
   - Plik drop-in `/etc/ssh/sshd_config.d/99-aura-hardening.conf`: `PermitRootLogin no`, `PasswordAuthentication no` *(tylko jeśli wykryto `~/.ssh/authorized_keys` — zabezpieczenie przed odcięciem dostępu!)*, `X11Forwarding no`, `MaxAuthTries 3`.
   - Zapora `ufw`: domyślnie blokuj ruch przychodzący, zezwól na SSH oraz porty robocze RTP/WFB/Opus w sieci lokalnej/tunelu.
   - `NetworkManager`: ignoruje (unmanaged) dedykowane karty `wfb-ng` (dopisz docelowy interfejs/MAC w `/etc/NetworkManager/conf.d/99-aura-unmanaged.conf`).
3. **Full-duplex audio (PipeWire + WirePlumber + ALSA):**
   - Instaluje `pipewire`, `pipewire-alsa`, `pipewire-pulse`, `wireplumber`, `alsa-utils`, `opus-tools`.
   - Tworzy profil niskiego opóźnienia `/etc/pipewire/pipewire.conf.d/10-aura-lowlatency.conf` (**48 kHz, quantum 256 / 5,3 ms** lub 480 / 10 ms dla Zero 2 W, aby uniknąć xrun).
   - Dodaje użytkownika `aura` do grup `audio`, `video`, `dialout`, `i2c`, `spi`, `gpio`, `render`, `input`.
4. **Uprawnienia urządzeń / reguły `udev` (`/etc/udev/rules.d/99-aura-devices.rules`):**
   - Stałe symlinki `/dev/aura-fc-uart` (opcjonalny USB-UART do debugu/XIAO), `/dev/aura-rc-modem` (USB-CDC dla XIAO RP2350 + E22-900M22S), dostęp dla grup `dialout`/`plugdev`/`i2c`/`spi`/`video`/`dma_heap`.
5. **Logowanie (`journald`) i żywotność karty SD:**
   - **Domyślnie (faza testów):** `/etc/systemd/journald.conf.d/99-aura-journal.conf` — trwałe logi ograniczone do **64 MB (Air) / 256 MB (GC)** + `logrotate`.
   - **Ochrona SD przed uszkodzeniem przy utracie zasilania w locie:**
     - `noatime,commit=60` w `/etc/fstab` (ręczny krok opisany w runbooku).
     - Wyłączenie fizycznego pliku swap (`dphys-swapfile`) na Air Unit i zastąpienie małym `zram` (jeśli potrzebny).
     - **Tryb produkcyjny (read-only rootfs):** po zakończeniu strojenia włącz **OverlayFS** przez `sudo raspi-config nonint enable_overlayfs` (zapisy trafiają do RAM-u, nagłe odłączenie LiPo po lądowaniu **nie uszkodzi systemu plików**!). Logi lotu można kierować na osobną partycję FAT32 lub przesyłać do GC.
6. **Szablony usług `systemd` (`scripts/rpi/systemd/`):**
   - `aura-av.service` — aplikacja `aura_av` na Air Unit (z restartem, limitem pamięci i priorytetem CPU).
   - `aura-wfb-air.service` — nadajnik/odbiornik `wfb-ng` na Air Unit (domyślnie **wyłączony** do czasu wpisania interfejsu i kluczy!).
   - `aura-wfb-gc.service` — odbiornik/nadajnik `wfb-ng` na RPi 5 Ground Control.
   - `aura-audio-air.service` / `aura-audio-gc.service` — szablon dwukierunkowego kanału Opus (full-duplex) przez `RTP/UDP`.
   - `aura-gc.service` — aplikacja naziemna `aura_gc` (Qt6 / podgląd strumienia).

---

## 4. Zarządzanie kluczami WFB-ng / szyfrowaniem

Przed pierwszym uruchomieniem usług `aura-wfb-*.service`:
1. Wygeneruj klucze kryptograficzne **wyłącznie na zaufanej stacji roboczej** (`wfb_keygen` generuje `drone.key` i `gs.key`).
2. Skopiuj `drone.key` do `/etc/aura/keys/drone.key` (chmod `600`) na **RPi Zero 2 W**, a `gs.key` do `/etc/aura/keys/gs.key` (chmod `600`) na **RPi 5**.
3. **Nigdy nie commituj kluczy prywatnych ani `.key` do repozytorium Git!**

---

## 5. Rozwiązywanie problemów i checklisty przedstartowe

- **Brak kamery w `rpicam-hello --list-cameras`:** sprawdź taśmę CSI (22-pin na Zero 2 W / RPi 5) oraz brak błędnego wpisu `camera_auto_detect=0` w `/boot/firmware/config.txt`.
- **Podwyższona temperatura na Air Unit:** weryfikuj `vcgencmd measure_temp` i `vcgencmd get_throttled` (`0x0` = brak spadków napięcia i dławienia termicznego!). Jeśli pojawia się bit `0x1`/`0x10000` (*under-voltage*), natychmiast sprawdź wydajność przetwornicy buck **5 V / 3 A** i przekrój przewodów!
- **Xruns / przerywanie audio:** zwiększ `default.clock.quantum` z `256` do `512` (10,6 ms) w `/etc/pipewire/pipewire.conf.d/10-aura-lowlatency.conf` i zrestartuj `systemctl --user restart pipewire`.
