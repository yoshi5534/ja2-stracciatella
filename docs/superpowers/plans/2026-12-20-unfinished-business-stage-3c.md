# Unfinished Business, Etappe 3c (Raketenschalter und Ende) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Die Hauptquest lässt sich in L15-3 beenden: Morris trägt seine Notiz, wer sie aufhebt, öffnet das Schaltpult, der Schalter zerstört die Raketen, und das Spiel endet über K16 mit dem Abspann von UB.

**Architecture:** Zustand in `UB_MainQuest` (`ub.quest.*`). Gegenstand 336 kommt als JSON-Patch in die Mod, Texte als Verweise in die UB-Daten. Das Ende bekommt einen eigenen UB-Zweig neben dem Deidranna-Ende von JA2 und eine Stelle, an der Etappe 3d das Video einhängt.

**Tech Stack:** C++20, GoogleTest, Selbsttests, JSON-Patch der Mod

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 3)

**Etappe 3:** 3a Kraftwerk (fertig), 3b Tunnel und Komplex (fertig), **3c** (dieser Plan), 3d Videos.

**Vorlage:** Original-UB-Quelltext, vor allem `Tactical/Ja25_Tactical.c` (1004-1074, 1529-1709), `TileEngine/Explosion Control.c` (2838-2849), `TileEngine/structure.c` (1118-1227, PATCH022), `Strategic/End Game.c` (359-708), `Strategic/strategicmap.c` (5437-5456, 5533-5536), `Tactical/Items.c` (440). Patches PATCH022, 096, 123, 134, 140, 166.

## Global Constraints

- Branch `feature/unfinished-business`. Kein Upstream-PR. `ios-port` wird **nicht** gemergt. Push nach Abschluss der Etappe (vom Nutzer so gewünscht).
- Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`. Keine Originaldateien und keine Originaltexte aus JA2 oder UB im Repo, keine persönlichen Pfade in Commits und Dokumenten.
- Ohne aktive UB-Mod bleibt JA2 unverändert, auch das Deidranna-Ende, das Laden alter Spielstände und die Zufallsfolge. Das Dateiformat der Spielstände bleibt unverändert.
- UB wird nur über `UB::IsActive()` oder `UB::IsEnabledIn()` abgefragt.
- Zustand im Spielstand liegt in `g_gameStates` mit dem Präfix `ub.`. `UB::STATE_VERSION` wird 6, die Mod-Version `0.6.0`.
- Zahlen kommen 1:1 aus dem UB-Code, außer wo dieser Plan eine Entscheidung nennt.
- Vor dem Commit die geänderten Dateien mit `-Werror=narrowing` übersetzen (der iOS-Build nutzt clang).
- Code-Stil der Nachbardateien: Tabs, keine Umformatierungen. Vor Cargo und CMake: `export PATH=$HOME/.cargo/bin:$PATH`.

## Entscheidungen gegenüber dem Original

1. **Die Notiz** bekommt Morris, wenn sein Soldat in L15-3 entsteht und die Notiz noch nicht aufgehoben wurde (Profildaten aus `JA25PROF.DAT` kommen erst in Etappe 4).
2. **Gegenstand 336** kommt über `items.patch.json` in die Mod: Namen als Verweise auf `binarydata/itmdsc25.edt`, Bild `mdp1items.sti` #144 und `p1item144.sti`. Als Bodenbild dient P2ITEMS 7, wie es im Original durch den Überlauf tatsächlich war (P1ITEMS 145 gibt es nicht).
3. **Ohne Zitate** gilt immer der Weg C des Originals (keine „neuen“ Söldner vor Etappe 4): Aufheben der Notiz zeigt ein Textfenster und öffnet dann das Schaltpult. Der Text ist eigener Wortlaut in Englisch und Deutsch (kein UB-Text im Repo), ein Fenster statt zwei; Etappe 5 ersetzt ihn durch die UB-Texte und Zitate.
4. **Schaltpult:** PATCH022 (Struktur tauschen mit Grafikwechsel) wird übernommen; das Aufdecken wird wie im Original bei jedem Betreten von L15-3 und nach dem Laden erneut angewendet.
5. **Schalter:** wie im Original 2 Sekunden Spielzeit bis zum Ausblenden, auch im Rundenkampf (Oberfläche gesperrt, Söldner laufen zum Aufzug).
6. **Nach dem (fehlenden) Video:** K16 laden, Söldner aus K15/L15 (alle Ebenen) stehen dort, kurze Pause, dann der UB-Abspann (`CREDITS.EDT` aus den UB-Daten), dann Hauptmenü. Kein Laptop und keine Abschiedszitate bis Etappe 5; die Stelle dafür bleibt markiert.
7. **Während des Endes** sind Kartenansicht und Speichern gesperrt (`IN_ENDGAME_SEQUENCE`).
8. **Feld 12068** (einmaliger Druckschalter, Frequenz 56, scharf schalten der 16 Druckminen) wird mitgenommen.
9. **Questverlauf:** Mit UB liest die Historie die Texte aus `quests25.edt` (UB-Daten), damit Quest 23 dort nicht fehlt oder abstürzt.
10. **Profil 75** ist im Fork Deidranna: Die Folgen ihres Todes für Moral und Loyalität (`Overhead.cc` ~2482) bekommen `!UB::IsActive()`. `fPlayerFinishedTheGame` wird nicht gesetzt (nur für Zitatcodes im JA2-Abspann).

## Review Focus

1. Morris stirbt, Notiz fällt, wird aufgehoben, Speichern und Laden, L15-3 verlassen und wieder betreten: Schalter bleibt sichtbar und benutzbar.
2. Schalter im Rundenkampf mit Gegnern in Sicht: Das Ende läuft trotzdem durch, kein Hängen.
3. Söldner in anderen Sektoren als K15/L15 beim Ende: bleiben, wo sie sind; das Ende läuft.
4. JA2 ohne UB: Deidranna-Ende, Intro-Videos, Abspann und Questverlauf unverändert.
5. Die Notiz wird von einem Söldner aufgehoben, der sie gleich weitergibt oder fallen lässt: kein zweites Textfenster, Pult bleibt offen.

---

### Task 1: Gegenstand 336 und Morris trägt ihn

**Files:**
- Create: `assets/mods/unfinished-business/data/items.patch.json`
- Modify: `UB_MainQuest.{h,cc}`, Stelle der Soldatenerzeugung für Profile (z. B. `Soldier_Create.cc` oder der Sektor-Hook in `StrategicMap.cc`), `src/game/Tactical/Overhead.cc` (~2482), `UB_GameStart.h`, `assets/mods/unfinished-business/manifest.json`
- Create: `src/game/SelfTest_Ending.{h,cc}`

**Interfaces:**
- Produces: `constexpr UINT16 UB::MORRIS_NOTE_ITEM = 336`, `constexpr UINT8 UB::MORRIS_PROFILE = 75`, `constexpr GridNo UB::MORRIS_GRIDNO = 14752`; Zustand `note` in `MainQuestState` (`NotPickedUp`, `PickedUp`).

- [ ] **Step 1: Failing Unit-Test:** UB-Inhalt kennt 336 mit nicht leerem Namen; JA2-Inhalt nicht.
- [ ] **Step 2: Failing Selbsttest `morris`:** Neues Spiel, L15-3 betreten (Weg wie `complexwalk`): Morris (Profil 75) auf 14752 trägt 336. Morris töten → 336 als sichtbarer Gegenstand bei 14752; keine Deidranna-Folgen (kein Ende, keine Moraländerung). Speichern und Laden hält ihn. Ohne UB: kein 336.
- [ ] **Step 3: Umsetzen** (Entscheidungen 1, 2, 10). `STATE_VERSION` 6, Mod `0.6.0`; `newgame`, `saveload`, `ubsave-refused` anpassen.
- [ ] **Step 4: Commit** `Give Morris his note`.

### Task 2: Notiz aufheben, Schaltpult öffnen

**Files:**
- Modify: `UB_MainQuest.{h,cc}`, `src/game/Tactical/Items.cc` (Gegenstand landet im Inventar eines Söldners), `src/game/TileEngine/Structure.{h,cc}` (PATCH022), `src/game/Strategic/StrategicMap.cc` (L15-3 betreten), `src/game/SaveLoadGame.cc` (nach dem Laden), Textdateien für die neue Meldung, `SelfTest_Ending.cc`

**Interfaces:**
- Produces: `void UB::OnItemPlacedInInventory(SOLDIERTYPE const&, OBJECTTYPE const&)`, `void UB::RevealControlPanel()`; Konstanten `CONTROL_PANEL_GRIDNO = 15231`, Ortungshilfen 15070 und 14744.

- [ ] **Step 1: Failing Selbsttest `controlpanel`:** Vor der Notiz: Schalter auf 15231 unsichtbar und mit Falle, Pult geschlossen. 336 in das Inventar eines Söldners → Zustand `PickedUp`, Textfenster; nach dem Schließen: Schalter sichtbar, ohne Falle, Pult offen (Grafik getauscht). Speichern und Laden, L15-3 verlassen und wieder betreten → bleibt offen (Review Focus 1). Weitergeben oder Fallenlassen → kein zweites Fenster (Review Focus 5). Ohne UB: keine Wirkung.
- [ ] **Step 2: Umsetzen** nach `Ja25_Tactical.c:1004-1074, 1529-1561, 1599-1709`, `structure.c:1118-1227`, Entscheidungen 3 und 4.
- [ ] **Step 3: Commit** `Open the control panel with Morris' note`.

### Task 3: Raketenschalter und Feld 12068

**Files:**
- Modify: `src/game/TileEngine/Explosion_Control.cc` (Aktion 29, `SetOffBombsInGridNo`), `UB_MainQuest.{h,cc}`, `SelfTest_Ending.cc`

**Interfaces:**
- Produces: `void UB::OnMissileSwitch()`, Zustand `ending` (`None`, `Running`) in `MainQuestState`; Ziel-Felder 14268 und 15708; danach Aufruf von `UB::BeginEnding()` aus Task 4 (bis dahin ein leerer Halt).

- [ ] **Step 1: Failing Selbsttest `missileswitch`:** Schalter in L15-3 auslösen (Frequenz 52) → Quest 23 erledigt (Historie), Aufzugstüren offen, Oberfläche gesperrt, Söldner (Leben ≥ OKLIFE) laufen zum näheren von 14268/15708, nach 2 Sekunden Spielzeit Ende gestartet. Im Rundenkampf mit Gegnern in Sicht genauso (Review Focus 2). Aktion 29 in J13 tut nichts. Feld 12068 zweimal betreten schaltet die Minen nur einmal. Ohne UB: Aktion 29 tut nichts.
- [ ] **Step 2: Umsetzen** nach `Explosion Control.c:2838-2849`, `Ja25_Tactical.c:1622-1669` und dem 12068-Fall des Originals (Entscheidungen 5, 8).
- [ ] **Step 3: Commit** `Let the switch destroy the missiles`.

### Task 4: Ende bis zum Abspann

**Files:**
- Modify: `src/game/Strategic/End_Game.{h,cc}`, `src/game/Intro.cc`, `src/game/GameScreen.cc` / `MapScreen.cc` (Sperre), `src/game/Credits.cc` (falls nötig), `UB_MainQuest.cc`, `SelfTest_Ending.cc`

**Interfaces:**
- Consumes: `UB::OnMissileSwitch()` (Task 3).
- Produces: `void UB::BeginEnding()`; UB-Zweig für `INTRO_ENDING` mit leerer Videoliste und benannter Stelle `UB::EndingVideo()` für Etappe 3d (liefert heute nichts).

- [ ] **Step 1: Failing Selbsttest `ending`:** Vom Zustand nach Task 3 den Bildschirmen folgen bis `CREDIT_SCREEN`, dann Hauptmenü: alle Söldner aus K15/L15 (alle Ebenen) stehen in K16, andere nicht bewegt (Review Focus 3), Quest 23 erledigt, Speichern und Kartenansicht während des Endes gesperrt, kein JA2-Endvideo. Ohne UB: `INTRO_ENDING` spielt die JA2-Videos wie vorher (Review Focus 4).
- [ ] **Step 2: Umsetzen** nach `End Game.c:359-396, 522-708` und `Intro.c:105, 380-388, 449-455`, Entscheidungen 6 und 7.
- [ ] **Step 3: Commit** `End the campaign of Unfinished Business`.

### Task 5: Questverlauf, Dokumentation, Abnahme

**Files:**
- Modify: `src/game/Laptop/History.cc` (oder wo `quests.edt` gelesen wird), `docs/unfinished-business/kartendaten.md` (Korrekturen: Morris trägt im echten Spiel Profilausrüstung; 12068), `progress.md`, `README.md`, `naechste-schritte.md`

- [ ] **Step 1: Failing Selbsttest:** Mit UB zeigt die Historie den Start und das Ende von Quest 23 mit den Texten aus `quests25.edt`, ohne Ausnahme; ohne UB unverändert (Entscheidung 9).
- [ ] **Step 2: Dokumentation:** `progress.md` (3c-Anteile von PATCH022, 096, 123, 134, 140, 166; Entscheidungen 1-10; bekannte Grenzen), `README.md` (neue Selbsttests, Sichtprüfung Notiz, Schaltpult, Abspann), `naechste-schritte.md` (3c erledigt, weiter mit 3d).
- [ ] **Step 3: Gesamtabnahme:** voller Build ohne neue Warnungen, `cargo test --workspace`, Unit-Tests, alle Selbsttests mit und ohne UB, ein JA2-Spielstand lädt.
- [ ] **Step 4: Commit** `Document the ending of Unfinished Business`.
