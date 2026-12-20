# Unfinished Business, Etappe 3d (Videos) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** UB spielt seine beiden Videos (Hubschrauberabsturz und Raketen am Ende) als einmalig umgewandelte MPEG-1-Dateien ab; ein Skript wandelt sie aus den UB-Daten um; fehlen sie, läuft das Spiel ohne sie weiter.

**Architecture:** `pl_mpeg` (MIT, eine Header-Datei) kommt als Abhängigkeit ins Repo. Ein kleines Modul `MpegVideo` kapselt es; `Cinematics` wählt es für Dateien mit der Endung `.mpg`, sodass `Intro.cc` seine Aufrufe behält. Die Videos liegen nach der Umwandlung unter `intro/` in den UB-Daten und werden über das VFS gelesen.

**Tech Stack:** C++20, C (pl_mpeg), CMake, GoogleTest, Selbsttests, Bash/Python mit ffmpeg für das Skript

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Abschnitt 6 Videos, Etappe 3)

**Etappe 3:** 3a, 3b, 3c fertig, **3d** (dieser Plan). Danach ist Etappe 3 abgeschlossen.

**Vorlage:** Original-UB-Quelltext `Intro.c` (83-106, 362-389, 449-507), `MapScreen Quotes.c` (198-265), `Dialogue Control.c` (1188-1194), PATCH058, PATCH146.

## Global Constraints

- Branch `feature/unfinished-business`. Kein Upstream-PR. `ios-port` wird **nicht** gemergt. Push nach Abschluss der Etappe.
- Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`. **Keine Originaldateien, keine umgewandelten Videos und keine Originaltexte aus JA2 oder UB im Repo**, keine persönlichen Pfade.
- Ohne aktive UB-Mod bleibt JA2 unverändert, auch Smacker-Wiedergabe, Splash und Intro-Videos.
- Ein fehlendes oder defektes Video wird übersprungen und ins Log geschrieben; es blockiert nie den Spielstart oder das Ende.
- `pl_mpeg` baut ohne weitere Bibliothek für Linux und iOS; vor dem Commit geänderte C++-Dateien mit `-Werror=narrowing` übersetzen.
- UB wird nur über `UB::IsActive()` oder `UB::IsEnabledIn()` abgefragt. Zustand in `g_gameStates` mit `ub.`; `UB::STATE_VERSION` wird 7, Mod-Version `0.7.0`.
- Code-Stil der Nachbardateien: Tabs. Vor Cargo und CMake: `export PATH=$HOME/.cargo/bin:$PATH`.

## Entscheidungen

1. **Ablage:** Das Skript schreibt standardmäßig in den UB-Datenordner (wie der Entwurf es für Linux und iPad vorsieht), `--out DIR` wählt einen anderen Ordner (z. B. `$HOME/.ja2/data`). Pfade im VFS: `intro/intro.mpg`, `intro/missileending.mpg`. Ein Ziel innerhalb des Repos lehnt das Skript ab.
2. **Nur die zwei Videos**, die UB benutzt (INTRO.BIK, MISSILEENDING.BIK).
3. **Umwandlung:** `mpeg1video -q:v 3 -g 15 -bf 2 -r 30`, Ton `mp2 192k`, Container `-f mpeg`; Quelle über ffmpegs `subfile` direkt aus `INTRO.SLF` (Einträge per kleinem SLF-Leser gefunden).
4. **Testclip:** ein winziger, selbst erzeugter Clip (ffmpeg `testsrc` und `sine`, kein Spielmaterial) liegt als Testdatei im Repo, damit Unit-Tests ohne ffmpeg laufen; der Befehl zum Erzeugen steht daneben.
5. **Bild:** 640x300 senkrecht zentriert wie im Original (oben +90), Rest schwarz. Ton als 16 Bit über den bestehenden Weg der Smacker-Wiedergabe (`SoundPlayFromSmackBuff`).
6. **Kein Splash-Video in UB** beim Programmstart (das Original spielt keins); das Sirtech-Logo bleibt.
7. **Hubschrauberabsturz:** wie im Original beim ersten Zeitraffer auf der Karte, vor dem Betreten von H7: Kartenansicht → Intro-Bildschirm (`INTRO_HELI_CRASH`) → H7. Einmal je Spiel, nie nach dem Laden (Zustand `ub.quest.heli_intro_played`). Ohne Jerrys Satz bis Etappe 5.
8. **`SmkCloseFlic(nullptr)`** nach einem gescheiterten Öffnen wird abgefangen (Absturz statt Überspringen); das ist eine Fehlerkorrektur, die JA2 nicht anders verhalten lässt, außer dass es nicht mehr abstürzt.

## Review Focus

1. Video fehlt, ist leer oder kaputt: Start, Absturz-Intro und Ende laufen weiter, Log-Eintrag, kein Absturz.
2. Taste oder Klick während des Videos und gleich im ersten Bild: bricht sauber ab, Ton stoppt.
3. Laden eines Spielstands nach dem Absturz-Intro oder davor: das Intro spielt nie beim Laden und höchstens einmal je Spiel.
4. JA2 ohne UB: Splash, Anfangs- und Endvideos (Smacker) wie vorher.
5. iOS-Build: pl_mpeg und das neue Modul übersetzen mit clang (keine Verengungsfehler, keine fehlenden Includes).

---

### Task 1: pl_mpeg und Modul `MpegVideo`

**Files:**
- Create: `dependencies/lib-pl_mpeg/` (Header, `.c`, LICENSE, CMake nach dem Muster der vorhandenen Abhängigkeiten), `src/game/Utils/MpegVideo.{h,cc}`, `src/game/Utils/MpegVideo_unittest.cc`, Testclip unter `assets/unittests/` (oder wo Unit-Test-Daten liegen) mit Erzeugungsbefehl
- Modify: CMake-Dateien

**Interfaces:**
- Produces: Klasse `MpegVideo` mit `static std::unique_ptr<MpegVideo> Open(std::vector<uint8_t> data)` (nullptr bei Fehler), `UINT16 Width()`, `UINT16 Height()`, `double FrameRate()`, `bool NextFrame(UINT16* dst, UINT32 pitch)` (16 Bit 565, false am Ende), `std::vector<int16_t> const& Audio()` (Stereo 44,1 kHz, ganz vorab dekodiert), `UINT32 AudioRate()`.

- [x] **Step 1: Failing Unit-Tests:** Testclip öffnet, Maße, Bildrate, Bildzahl, Tonlänge im erwarteten Bereich, ein bekannter Bildpunkt nicht schwarz; leere, abgeschnittene und unsinnige Daten liefern nullptr ohne Absturz.
- [x] **Step 2: Umsetzen.** pl_mpeg in fester Version (Commit im LICENSE- oder README-Eintrag), `<stddef.h>`/`<stdio.h>` vor dem Header.
- [x] **Step 3: Commit** `Add an MPEG-1 decoder for the videos of Unfinished Business`.

### Task 2: Wiedergabe, Endvideo, kein Splash

**Files:**
- Modify: `src/game/Cinematics.{h,cc}` (oder wo `SMKFLIC` lebt), `src/game/Intro.cc`, `UB_MainQuest.cc` (`UB::EndingVideo()` → `intro/missileending.mpg`), Selbsttests des Endes, neuer Selbsttest für den Start

- [x] **Step 1: Failing Selbsttests:** Mit einem `.mpg` im Testordner (der Testclip unter dem Namen `intro/missileending.mpg` in einer Test-Datenebene) spielt das Ende das Video, eine Taste bricht ab, danach K16 und Abspann; ohne Datei weiter wie bisher (Review Focus 1, 2). UB-Start spielt kein Splash-Video; JA2-Start wie vorher (Review Focus 4).
- [x] **Step 2: Umsetzen** (Entscheidungen 5, 6, 8).
- [x] **Step 3: Commit** `Play the ending video of Unfinished Business`.

### Task 3: Umwandlungsskript

**Files:**
- Create: `tools/ub-convert-videos.sh` (Bash, ruft `python3 -I` für die SLF-Liste oder ist ganz Python), Test des Skripts (Shell- oder Python-Test, im Selbsttest-README beschrieben)
- Modify: `docs/unfinished-business/README.md`

- [x] **Step 1: Failing Skripttest:** Ein künstliches `INTRO.SLF` in einem temporären Ordner enthält zwei synthetische Clips unter den Namen `INTRO.BIK` und `MISSILEENDING.BIK`; das Skript erzeugt `intro/intro.mpg` und `intro/missileending.mpg` (MPEG-PS), ein zweiter Lauf ohne `--force` lehnt ab, ein Ziel im Repo wird abgelehnt, fehlendes ffmpeg oder fehlende Einträge geben eine klare Meldung.
- [x] **Step 2: Umsetzen** (Entscheidungen 1-3).
- [x] **Step 3: Commit** `Convert the videos of Unfinished Business`.

### Task 4: Absturz-Intro, Dokumentation, Abnahme

**Files:**
- Modify: `src/game/Strategic/Map_Screen_Interface.cc` (`HandleTimeCompressWithTeamJackedInAndGearedToGo`), `src/game/Strategic/MapScreen.cc` (Ausgang zum Intro, PATCH058), `src/game/Intro.cc` (`INTRO_HELI_CRASH`), `UB_MainQuest.{h,cc}`, `UB_GameStart.h`, `manifest.json`, Selbsttests `newgame`, `saveload-prelanding` und Landung, `docs/unfinished-business/progress.md`, `README.md`, `naechste-schritte.md`

- [x] **Step 1: Failing Selbsttest:** Mit Testclip als `intro/intro.mpg`: erster Zeitraffer → Intro-Bildschirm → H7 mit Trupp; zweiter Zeitraffer und Laden eines Spielstands → kein Intro (Review Focus 3); ohne Datei direkt nach H7.
- [x] **Step 2: Umsetzen** (Entscheidung 7). `STATE_VERSION` 7, Mod `0.7.0`; `newgame`, `saveload`, `ubsave-refused` anpassen.
- [x] **Step 3: Dokumentation:** `progress.md` (PATCH058, 146; Entscheidungen 1-8), `README.md` (Umwandlung als Einrichtungsschritt, Kopie aufs iPad, Sichtprüfung beider Videos), `naechste-schritte.md` (Etappe 3 fertig, weiter mit Etappe 4).
- [x] **Step 4: Gesamtabnahme:** voller Build ohne neue Warnungen, `cargo test --workspace`, Unit-Tests, alle Selbsttests mit und ohne UB, ein JA2-Spielstand lädt.
- [x] **Step 5: Commit** `Play the helicopter crash of Unfinished Business`.
