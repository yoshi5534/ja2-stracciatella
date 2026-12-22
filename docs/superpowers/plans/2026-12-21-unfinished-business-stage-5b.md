# Unfinished Business, Etappe 5b (Absturz, Jerry, kaputter Laptop) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Der Spielbeginn läuft wie im ausgelieferten UB: Jerry spricht vor dem ersten Zeitraffer auf der Karte, nach dem Absturz-Video liegen die Söldner in H7 am Boden und stehen nacheinander auf, Jerry wacht auf, bricht die Antenne ab, der Laptop ist kaputt (Quest 24), und der Kauf von Bettys Sender repariert ihn. Später angeheuerte Söldner kommen ohne JA2-Hubschrauber.

**Architecture:** UB-Zweige in Anheuern/Ankunft (`Merc_Hiring`), Kartenansicht (Jerrys Zitate vor dem Zeitraffer), `UB_Dialogue` (Aktionen 301/302, verzögerte Pseudo-Zitate), Laptop (kaputter Link, zurückgehaltene Mails) und Handel (Sender beendet Quest 24). Zustand unter `ub.*`; Migrationsschritt für Spielstände nach der Landung.

**Tech Stack:** C++20, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 5); Überblick, Nutzerentscheidungen und Spielstandregeln im Plan von 5a und in `docs/unfinished-business/progress.md` (5a).

**Vorlage (ausgelieferte Fassung, die `//AA`-Stellen des veröffentlichten Quelltexts wieder an):** `Tactical/Merc Hiring.c` (76-100, 237-265, 390-410, 542-600, 802-905), `Tactical/Ja25_Tactical.c` (1488-1505), `Tactical/Overhead.c` (954-986, 8330), `Tactical/Interface Dialogue.c` (5074-5170, 5220, 5481, 5565-5592), `Tactical/Dialogue Control.c` (1179-1194, 1240-1285), `Strategic/MapScreen Quotes.c` (37-401), `Laptop/laptop.c` (716, 2643, 3664), `Strategic/Strategic Merc Handler.c` (453), `Tactical/ShopKeeper Interface.c` (1256-1280, 4030-4050, 8030-8045), `Strategic/Quests.c` (1338-1385, nur der Laptop-Teil); Patches PATCH058, PATCH097, 15adc32d.

## Global Constraints

- Wie 5a: Branch `feature/unfinished-business`, kein Upstream-PR, `ios-port` nicht mergen, Push nach Abschluss; Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`; keine Originaldateien und keine Originaltexte (Texte und Sprache nur aus den UB-Daten, eigene kurze Hinweise nur wo das Original Programmtext hat), keine persönlichen Pfade.
- Ohne aktive UB-Mod bleibt JA2 unverändert (Hubschrauber, Anheuern, Laptop, Mails, Handel, Zufallsfolge, Spielstände).
- UB nur über `UB::IsActive()`/`UB::IsEnabledIn()`. **Spielstände:** Version 12 mit Migrationsschritt; ein Spielstand von 5a nach der Landung bekommt den Zustand „Laptop kaputt, Quest 24 läuft“ (oder „Sender schon gekauft“, falls der Spieler ihn besitzt) nachgetragen; neue `ub.*`-Schlüssel mit Standardwerten.
- Zahlen 1:1 aus UB; offensichtliche Fehler des Originals beheben und dokumentieren. `-Werror=narrowing`. Tabs.

## Entscheidungen

1. **Ausgelieferte Fassung** (Nutzerentscheidung): Absturz mit Liegen und Aufstehen, Jerry, kaputter Laptop, Jerrys Kartengespräch vor dem ersten Zeitraffer.
2. **Sender repariert den Laptop schon in 5b** (Quest 24 endet, Laptop funktioniert, Sender wird nicht als Gegenstand übergeben), damit der Stand nach 5b spielbar bleibt. Die Folgen von Quest 24 (Quest-Mails, Geschenke, Specks zweite Begrüßung, nachgeholte Sektor-Mails) kommen in 5c.
3. **Spielende**, wenn alle Söldner tot sind und der Laptop kaputt ist (niemand kann mehr angeheuert werden), wie im Original (`Overhead.c:8330`).
4. **Spätere Söldner** kommen ohne JA2-Hubschrauber an ihren Zielsektor, wie das Original.
5. **Kälte-Zitat** („brr“) nur in H7 an der Oberfläche (5a-Korrektur), jetzt mit Test.

## Review Focus

1. Absturz: kein Söldner bleibt liegen, auch wenn während des Aufstehens gespeichert wird oder ein Gegner auftaucht; Bedienung danach frei.
2. Jerrys Kartengespräch blockiert den Zeitraffer nur, solange es nötig ist; mit 0, <6 und >6 Söldnern wie im Original.
3. Kaputter Laptop: keine Webseite außer dem kaputten Link, A.I.M.-Antworten und I.M.P.-Erinnerung zurückgehalten; nach dem Kauf des Senders alles wieder da.
4. Spielstand aus 5a nach der Landung lädt mit nachgetragenem Zustand.
5. JA2 ohne UB: Hubschrauberlandung, Laptop, Mails unverändert.

---

### Task 1: Landung, Liegen und Aufstehen

**Files:** `src/game/Tactical/Merc_Hiring.cc`, `src/game/Tactical/Overhead.cc`, `Soldier_Control.cc` (`fIgnoreGetupFromCollapseCheck`), `GameScreen.cc`, `UB_GameStart.{h,cc}`, `UB_Dialogue.cc`; Selbsttest `crashscene`

- [x] **Step 1: Failing Selbsttest `crashscene`:** Mit UB nach dem Absturz-Intro liegen die Söldner auf den 7 Feldern des Originals, verlieren 3-7 Leben und Atem, haben 0 AP, stehen nach den 7 Verzögerungen auf, sprechen die Ankunftszitate, die Bedienung ist bis dahin gesperrt und danach frei; Speichern und Laden während des Aufstehens lässt niemanden liegen; das Kälte-Zitat kommt nur in H7. Ohne UB unverändert.
- [x] **Step 2: Umsetzen** nach der Vorlage (Entscheidungen 1, 5).
- [x] **Step 3: Commit** `Let the squad of Unfinished Business crash and get up`.

### Task 2: Jerry in H7, Antenne, Quest 24

**Files:** `UB_Dialogue.cc` (Aktionen 301, 302; Pseudo-Zitat Sender), `Dialogue_Control.cc`, `Merc_Hiring.cc`, Quests; Selbsttest `crashscene`

- [x] **Step 1: Failing Selbsttest:** Jerry liegt auf 15109, wacht auf, Antennengeräusch, Aktion 301 (alle Söldner das Zitat des Originals, dann Jerrys Eintrag 11) und 302 (ein Söldner, nach 15 s ein Kälte-Zitat, wenn H7 nicht verlassen), Meldung „Sender kaputt“, Quest 24 läuft.
- [x] **Step 2: Umsetzen.**
- [x] **Step 3: Commit** `Let Jerry wake up and break the antenna`.

### Task 3: Jerrys Kartengespräch

**Files:** neues UB-Modul für Jerrys Kartenzitate (26 `MILO_QUOTE__*`), `MapScreen.cc`/Zeitraffer, `Dialogue_Control.cc`; Selbsttest `jerrymap`

- [x] **Step 1: Failing Selbsttest `jerrymap`:** vor dem ersten Zeitraffer Begrüßung; Prüfungen bei 0, <6, >6 Söldnern blockieren den Zeitraffer wie im Original; dann „nach Tracona“ und das Absturz-Video (3d); nach dem Laden kein zweites Mal.
- [x] **Step 2: Umsetzen.**
- [x] **Step 3: Commit** `Let Jerry talk on the map before the flight`.

### Task 4: Kaputter Laptop und Bettys Sender

**Files:** `src/game/Laptop/Laptop.cc` (kaputter Link), Mail-Zurückhaltung (A.I.M.-Antworten, I.M.P.-Erinnerung), `Strategic_Merc_Handler.cc`, `Overhead.cc` (Spielende), `ShopKeeper_Interface.cc` (Sender), Quests; Selbsttest `laptopquest`

- [x] **Step 1: Failing Selbsttest `laptopquest`:** Mit kaputtem Laptop nur der kaputte Link, Mails zurückgehalten; Kauf des Senders bei Betty: Meldungsfenster, kein Gegenstand im Inventar, Quest 24 erledigt, Laptop funktioniert, zurückgehaltene Mails kommen, das Zitat des Originals einmal (Review Focus 3). Ohne UB unverändert.
- [x] **Step 2: Umsetzen** (Entscheidungen 2, 3).
- [x] **Step 3: Commit** `Break the laptop and let Betty's transmitter fix it`.

### Task 5: Spätere Söldner, Spielstände, Dokumentation, Abnahme

**Files:** `Merc_Hiring.cc` (kein Hubschrauber), `UnfinishedBusiness.cc` (Version 12, Migrationsschritt), `UB_GameStart.h`, `manifest.json` (`0.12.0`), Selbsttests `hiring`, `migration`, Dokumentation

- [x] **Step 1: Failing Tests:** später angeheuerter Söldner erscheint ohne Hubschrauber in seinem Zielsektor; ein 5a-Spielstand nach der Landung lädt mit „Laptop kaputt, Quest 24 läuft“ (Review Focus 4).
- [x] **Step 2: Umsetzen** (Entscheidung 4).
- [x] **Step 3: Dokumentation** (`progress.md` 5b mit Patches, Entscheidungen, Abweichungen; `README.md` neue Selbsttests und Sichtprüfung Absturz, Jerry, Laptop; `naechste-schritte.md` 5b erledigt, weiter mit 5c) und **Gesamtabnahme** wie zuvor.
- [x] **Step 4: Commit** `Document the crash of Unfinished Business`.
