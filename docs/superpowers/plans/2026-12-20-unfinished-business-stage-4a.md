# Unfinished Business, Etappe 4a (Figurendaten) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Mit UB liest das Spiel die Figurendaten von UB (`JA25PROF.DAT`), die neuen Figuren tragen ihre UB-Namen und -Rollen, und keine JA2-Sonderregel für eine Figurennummer greift versehentlich bei der UB-Figur mit derselben Nummer.

**Architecture:** Ein UB-Helfer `UB::DataFile(name)` ersetzt mit aktiver Mod ausgewählte Dateinamen (zuerst `binarydata/prof.dat` → `binarydata/ja25prof.dat`; Etappen 4b-4f ergänzen die Tabelle). Die Mod patcht die JSON-Dateien, die Figuren über ihren internen Namen ansprechen. Fest verdrahtete Figurennummern im Code bekommen eine UB-Weiche.

**Tech Stack:** C++20, JSON-Patch der Mod, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 4)

## Etappe 4 im Überblick

Fertig ist Etappe 4, wenn alles UB-Inventar verfügbar ist und die UB-Regeln fürs Anheuern gelten. Teile (je ein eigener Plan, in dieser Reihenfolge):

| Teil | Inhalt |
|---|---|
| **4a** | Figurendaten (dieser Plan) |
| 4b | Gegenstände, Waffen, Kaliber (18 neue, 11 umgedeutete Gegenstände, 3 Kaliber) |
| 4c | Anheuern: AIM/MERC einmalige Gebühr mit Ausrüstung, ohne Kaution und Vertragsende; MERC ab Tag 1 mit Gaston und Stogie; Entlassungssperre ab Spalte 14; Biggens einmalig |
| 4d | IMP (Stufe 4, Calico 950, Stimme 57) |
| 4e | Händler Raul (I11) und Betty (I10) |
| 4f | Specks Sprüche auf der MERC-Seite, E-Mails aus `EMAIL25.EDT` |

**Entscheidungen des Nutzers (20.12.2026):** kein Import von Söldnern aus JA2-Spielständen (Tex ist im Spiel, John Kulba fehlt); Zahlen 1:1 aus UB, **außer dem Startgeld, das wie im Fork bleibt**; E-Mails in Etappe 4 (Teil 4f); Entlassungssperre in Etappe 4 (Teil 4c).

Bleibt für Etappe 5: Biggens' Bomben (Aktionen 25/26), Gespräche zum Anwerben, Jerrys Absturzszene, Rauls Selbstmord, Bettys Ware nach Quests.

## Global Constraints

- Branch `feature/unfinished-business`. Kein Upstream-PR. `ios-port` wird **nicht** gemergt. Push nach Abschluss des Teils.
- Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`. Keine Originaldateien und keine Originaltexte aus JA2 oder UB im Repo, keine persönlichen Pfade.
- Ohne aktive UB-Mod bleibt JA2 unverändert, auch Laden alter Spielstände und die Zufallsfolge. Dateiformat der Spielstände unverändert.
- UB wird nur über `UB::IsActive()` oder `UB::IsEnabledIn()` abgefragt. Zustand in `g_gameStates` mit `ub.`; `UB::STATE_VERSION` wird 8, Mod-Version `0.8.0` (Spielstände der Etappen 1-3 werden abgelehnt).
- Zahlen kommen 1:1 aus den UB-Daten bzw. dem UB-Code, außer wo der Nutzer anders entschieden hat.
- Vor dem Commit die geänderten Dateien mit `-Werror=narrowing` übersetzen. Code-Stil: Tabs. Vor Cargo und CMake: `export PATH=$HOME/.cargo/bin:$PATH`.

## Entscheidungen

1. **Dateiwechsel im C++-Code** über `UB::DataFile`, nicht als VFS-Alias in Rust (damit JA2 nie umgeleitet wird). Vorbild: `getMapPath`, `History.cc` (3c).
2. **Mod-JSON:** Typen setzen (57 IMP, 58/59 MERC, 60-65 RPC, 73-77 NPC) und interne Namen umbenennen (GASTON, STOGIE, MANUEL, BIGGENS, JOHN_K, ROBOT_UB für 63, TEX, SLAY_UB für 65, BETTY, RAUL, MORRIS, JERRY, RUDY; genaue Schreibweise im Plan-Task 2 festlegen und dort für alle späteren Teile dokumentieren). Jede JSON-Datei, die alte Namen benutzt (`mercs-rpc-small-faces.json`, `dealers.json`, `strategic-map-npc-placements.json`, `script-records-control.json` und weitere, die die Suche findet), wird mitgepatcht, sodass das Spiel mit UB fehlerfrei lädt. Händler werden in 4a nur so weit angepasst, dass nichts auf falsche Figuren zeigt; ihr Angebot kommt in 4e.
3. **Fest verdrahtete Nummern** (`SLAY`, `ROBOT`, `QUEEN`, `DEVIN`, `DARREL`, `PERKO`, `MIGUEL`, `CARLOS`, `IRA`, `DIMITRI`, `HAMOUS`, `AUNTIE`, `ENRICO` und Slots 57-65, 73-77): jede Fundstelle wird geprüft; wo die JA2-Regel mit UB falsch wäre, bekommt sie `!UB::IsActive()`. Ergebnis als Tabelle im Bericht und in `progress.md`.
4. **Morris:** Die Notlösung aus 3c (Morris beim Spielstart nach L15-3 setzen) entfällt, weil sein UB-Profil ihn dort mit Notiz hat. `GiveMorrisHisNote` bleibt nur, wenn er die Notiz nicht schon trägt (keine zweite Notiz).

## Review Focus

1. JA2 ohne UB: Profile, Händler, Söldner und alle Sonderregeln wie vorher.
2. Neues UB-Spiel: alle Figuren 57-65 und 73-77 haben UB-Namen, Sektoren und Ausrüstung aus `JA25PROF.DAT`; keine Ausnahme beim Laden der JSON-Dateien.
3. Morris in L15-3 trägt genau eine Notiz; die Selbsttests der Etappe 3 (morris, controlpanel, missileswitch, ending) laufen weiter.
4. Spielstand der Etappe 3 wird abgelehnt; neuer Spielstand lädt mit UB-Profilen.
5. Keine Figur verlässt den Trupp oder verhält sich wie eine JA2-Figur wegen ihrer Nummer (z. B. Biggens wie Devin, Tex wie Slay, John Kulba wie der Roboter).

---

### Task 1: `UB::DataFile` und `JA25PROF.DAT`

**Files:**
- Create/Modify: `src/game/UnfinishedBusiness/UB_DataFiles.{h,cc}` (oder in einem vorhandenen UB-Modul), `src/externalized/DefaultContentManager.cc` (~894), `src/externalized/mercs/BinaryProfileData.cc` (~27), Unit-Test

**Interfaces:**
- Produces: `ST::string UB::DataFile(ST::string const& name, bool ub_active)` (Tabelle, Groß-/Kleinschreibung egal), Eintrag `binarydata/prof.dat` → `binarydata/ja25prof.dat`.

- [ ] **Step 1: Failing Unit-Test:** Tabelle bildet `prof.dat` mit UB auf `ja25prof.dat` ab, ohne UB nicht; unbekannte Namen bleiben.
- [ ] **Step 2: Failing Selbsttest `profiles`:** Mit UB hat Profil 58 den Namen aus `JA25PROF.DAT` (nicht leer, nicht der JA2-Name aus `PROF.DAT`; Vergleich beider Dateien zur Laufzeit, keine Namen im Repo), Morris (75) steht in L15-3; ohne UB unverändert.
- [ ] **Step 3: Umsetzen.**
- [ ] **Step 4: Commit** `Read the profiles of Unfinished Business`.

### Task 2: Typen, Namen und JSON-Verweise der Mod

**Files:**
- Create: `assets/mods/unfinished-business/data/mercs-profile-info.patch.json` und Patches für jede betroffene JSON-Datei
- Modify: Selbsttest `profiles`

- [ ] **Step 1: Failing Selbsttest:** Mit UB: Typen und interne Namen wie Entscheidung 2; jede JSON-Datei, die einen Profilnamen nennt, lädt ohne Ausnahme; kein Händlereintrag zeigt auf Biggens oder Morris. Ohne UB unverändert.
- [ ] **Step 2: Umsetzen** (Entscheidung 2); Namensliste in `docs/unfinished-business/kartendaten.md` oder einer neuen `figuren.md` festhalten.
- [ ] **Step 3: Commit** `Name the characters of Unfinished Business`.

### Task 3: Fest verdrahtete Figurennummern

**Files:**
- Modify: Fundstellen laut Recherche (u. a. `MapScreen.cc`, `Strategic_Merc_Handler.cc`, `Overhead.cc`, `Soldier_Ani.cc`, `NPC.cc`, `Soldier_Control.cc`, `SaveLoadGame.cc`, `Personnel.cc`, `DecideAction.cc`, `AIMain.cc`, `Rotting_Corpses.cc`, `SkillCheck.cc`)

- [ ] **Step 1: Inventar:** alle Verwendungen der betroffenen Konstanten auflisten, je Fundstelle „mit UB falsch / harmlos / schon abgeschaltet“ mit Grund.
- [ ] **Step 2: Failing Selbsttests** für die wichtigsten Fälle (Review Focus 5): Biggens verlässt den Trupp nicht wegen Devins Regel; Tex wird im Vertragsfenster nicht wie Slay behandelt; John Kulba/Profil 62 löst keine Roboterlogik aus (soweit ohne Import erreichbar).
- [ ] **Step 3: Umsetzen** (Entscheidung 3).
- [ ] **Step 4: Commit** `Keep JA2 rules off the characters of Unfinished Business`.

### Task 4: Morris, Spielstandversion, Dokumentation, Abnahme

**Files:**
- Modify: `UB_MainQuest.cc` (Notlösung entfernen, Notiz nur wenn nötig), `UB_GameStart.h`, `manifest.json`, Selbsttests (`newgame`, `saveload`, `ubsave-refused`, `quietweek`, Etappe-3-Tests), `docs/unfinished-business/progress.md`, `README.md`, `naechste-schritte.md`

- [ ] **Step 1: Failing Selbsttest:** Morris trägt genau eine Notiz (Review Focus 3); Spielstand mit `ub.version` 7 wird abgelehnt (Review Focus 4).
- [ ] **Step 2: Umsetzen** (Entscheidung 4), `STATE_VERSION` 8, Mod `0.8.0`.
- [ ] **Step 3: Dokumentation:** Überblick über Etappe 4 und Nutzerentscheidungen in `naechste-schritte.md`, Tabelle der Figuren und der abgeschalteten Sonderregeln in `progress.md`, neue Selbsttests im `README.md`.
- [ ] **Step 4: Gesamtabnahme:** voller Build ohne neue Warnungen, `cargo test --workspace`, Unit-Tests, alle Selbsttests mit und ohne UB, ein JA2-Spielstand lädt.
- [ ] **Step 5: Commit** `Document the characters of Unfinished Business`.
