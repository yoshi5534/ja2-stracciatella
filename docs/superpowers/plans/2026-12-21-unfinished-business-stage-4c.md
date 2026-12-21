# Unfinished Business, Etappe 4c (Anheuern) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Mit UB gelten die Anheuer- und Vertragsregeln von UB: AIM und MERC kosten einmalig mit Ausrüstung, ohne Kaution und Vertragsende; alle 13 MERC-Söldner (mit Gaston und Stogie) sind ab Tag 1 da; Entlassen vor der Ankunft erstattet die Gebühr; ab Spalte 14 lässt sich niemand mehr entlassen; Biggens kostet einmalig.

**Architecture:** Regeln als kleine UB-Weichen in den Laptop- und Vertragsfunktionen (`AIMMembers`, `Mercs`, `Merc_Contract`, `Strategic_Merc_Handler`, `Assignments`, `MapScreen`), Daten als Mod-JSON (`mercs-MERC-listings`, `game.json`), Textdateien über `UB::DataFile` (`aimpol.edt` → `aimpol25.edt`).

**Tech Stack:** C++20, JSON-Patch der Mod, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 4); Überblick und Nutzerentscheidungen im Plan von 4a.

**Vorlage:** Original `Laptop/AimMembers.c` (919-2074), `Laptop/mercs.c` (321-352, 787-836, 2555), `Laptop/aim.c` (115-917), `Strategic/Merc Contract.c` (1586), `Strategic/Strategic Merc Handler.c` (279, 630-670), `Strategic/Assignments.c` (6836, 11509), `Tactical/Merc Hiring.c` (171-198, ~341), `Tactical/Soldier Profile.c` (707-737, 1029), mapscreen.c (2161-2220, 11175); Patches PATCH065, 075, 076, 079 und die Vergleichs-Commits 67332318, c708a1d4, a436e0da, 27b6b89a.

## Global Constraints

- Wie 4a/4b: Branch `feature/unfinished-business`, kein Upstream-PR, `ios-port` nicht mergen, Push nach Abschluss des Teils; Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`; keine Originaldateien und keine Originaltexte im Repo, keine persönlichen Pfade.
- Ohne aktive UB-Mod bleibt JA2 unverändert (Anheuern, Verträge, Laptop, Spielstände, Zufallsfolge).
- UB nur über `UB::IsActive()`/`UB::IsEnabledIn()`. Zustand in `g_gameStates` mit `ub.`; neue Felder nur, wenn nötig; dann `UB::STATE_VERSION` 9, Mod `0.9.0`.
- Zahlen 1:1 aus UB, **außer dem Startgeld, das wie im Fork bleibt** (Nutzerentscheidung).
- Vor dem Commit `-Werror=narrowing`. Tabs.

## Entscheidungen

1. **Keine Söldner-Zitate** bis Etappe 5 (wie seit 3a): Wo das Original ein Zitat abspielt (Entlassungssperre, „kann ich mir nicht leisten“ bei Speck), zeigt das Spiel einen kurzen eigenen Hinweis (Englisch und Deutsch, kein Originaltext) bzw. nichts, wo JA2 schon eine Meldung hat.
2. **E-Mails** (Erstattung AIM/MERC, IMP) kommen in Teil 4f; in 4c wird nur das Geld erstattet, die Stelle für die Mail ist markiert.
3. **Specks Sprüche** (umnummeriert) und die Gaben nach der Laptop-Quest (Messer, Feldflasche, Uhr) gehören zu 4f bzw. Etappe 5.
4. **Vertragsanzeige auf der Karte:** Tage seit dem Anheuern und die einmalige Gebühr statt Vertragsende, wie im Original.

## Review Focus

1. JA2 ohne UB: AIM-Verträge (1 Tag/1 Woche/2 Wochen, Kaution), MERC-Freischaltung und Bezahlung, Vertragsende und Verlängerung wie vorher.
2. UB: ein AIM-Söldner läuft nie aus, auch nach vielen Tagen und nach Speichern/Laden.
3. Entlassen eines AIM- oder MERC-Söldners vor der Ankunft erstattet genau die Gebühr (MERC −10) und hinterlässt keine Ausrüstung.
4. Entlassungssperre ab Spalte 14 gilt in jedem Weg zum Entlassen (Kontextmenü, Personal, Karte), auch im Untergrund.
5. MERC-Seite mit allen 13 Söldnern ab Tag 1, Gaston und Stogie mit Biografie und Bild.

---

### Task 1: AIM

**Files:**
- Modify: `src/game/Laptop/AIMMembers.cc`, `src/game/Strategic/Merc_Contract.cc`, `src/game/Strategic/Strategic_Merc_Handler.cc`, `src/game/Strategic/MapScreen.cc` (Vertragsanzeige), `src/game/Laptop/AIM.cc` (Werbung), `src/game/Tactical/Soldier_Profile.cc` (`StartSomeMercsOnAssignment`), `UB::DataFile` (`aimpol.edt`)
- Create: Selbsttest `hiring` (`src/game/SelfTest_Hiring.{h,cc}`)

- [x] **Step 1: Failing Selbsttest `hiring` (AIM):** Mit UB: einmalige Gebühr = Profilgebühr, Ausrüstung dabei, keine Kaution, nur ein Vertragsknopf; nach 30 Tagen kein Vertragsende (Review Focus 2), auch nach Speichern/Laden; Kartenanzeige zeigt Tage seit Anheuern. Ohne UB: JA2-Verträge unverändert (Review Focus 1).
- [x] **Step 2: Umsetzen** nach den Vorlagen (Entscheidung 4); `StartSomeMercsOnAssignment` 3·Stufe nur AIM/MERC; Policen-Text über `aimpol25.edt`; keine Bobby-Ray-Werbung.
- [x] **Step 3: Commit** `Hire AIM mercs as in Unfinished Business`.

### Task 2: MERC

**Files:**
- Modify: `src/game/Laptop/Mercs.cc`, `assets/mods/unfinished-business/data/mercs-MERC-listings.patch.json` (Gaston/Stogie, Biografien 11/12, Freischaltung ab Tag 1), `game.json`-Patch (MERC online ab Tag 1), `src/game/Tactical/Merc_Hiring.cc` (Schirm beim Anheuern)
- Modify: Selbsttest `hiring`

- [x] **Step 1: Failing Selbsttest (MERC):** Mit UB: Konto ab Spielstart, alle 13 Söldner in der Reihenfolge des Originals ab Tag 1, Gebühr im Voraus mit Finanzeintrag, kein Zahlen nach Tagen, Seite geht nie offline, Gaston und Stogie mit Biografie und Bild, MERC-Söldner bekommen beim Anheuern einen Schirm. Ohne UB unverändert.
- [x] **Step 2: Umsetzen** (Entscheidungen 1, 3).
- [x] **Step 3: Commit** `Hire MERC mercs as in Unfinished Business`.

### Task 3: Erstattung, Biggens, Entlassungssperre

**Files:**
- Modify: Entlassen-Pfade (`MapScreen.cc` ~Kontextmenü, `Personnel.cc`, `Assignments.cc`), `Strategic_Merc_Handler.cc` (Biggens), Textdateien für den eigenen Hinweis
- Modify: Selbsttest `hiring`

- [x] **Step 1: Failing Selbsttests:** Entlassen vor der Ankunft (auch während des Transports) erstattet AIM voll, MERC Gebühr −10, ohne liegengelassene Ausrüstung (Review Focus 3); Biggens kostet einmalig statt täglich; ab Spalte 14 (auch Ebene 1-3) lässt sich kein Söldner entlassen, auf jedem Weg, mit eigenem Hinweis (Review Focus 4). Ohne UB unverändert.
- [x] **Step 2: Umsetzen** (Entscheidungen 1, 2).
- [x] **Step 3: Commit** `Refund and keep mercs as in Unfinished Business`.

### Task 4: Abnahme und Dokumentation

**Files:**
- Modify: `docs/unfinished-business/progress.md`, `README.md`, `naechste-schritte.md`, ggf. `UB_GameStart.h`/`manifest.json`

- [x] **Step 1: Dokumentation** (Patches PATCH065, 075, 076, 079, Entscheidungen, bekannte Grenzen) und Sichtprüfung im README (AIM- und MERC-Seite, Entlassen).
- [x] **Step 2: Gesamtabnahme:** voller Build ohne neue Warnungen, `cargo test --workspace`, Unit-Tests, alle Selbsttests mit und ohne UB, ein JA2-Spielstand lädt.
- [x] **Step 3: Commit** `Document hiring in Unfinished Business`.
