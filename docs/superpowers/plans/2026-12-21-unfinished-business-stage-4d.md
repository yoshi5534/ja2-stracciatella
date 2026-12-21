# Unfinished Business, Etappe 4d (IMP) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Mit UB erstellt das IMP-Programm Söldner nach den Regeln von UB: Stufe 4, eine Calico 950 in der Hand, die vierte Stimme (Profil 57), UB-Texte und -Bedienung.

**Architecture:** Daten als Mod-JSON (`imp.json`-Patch: Startstufe, Ausrüstung, Stimmen), Texte über `UB::DataFile` (`imptext.edt` → `imptxt25.edt`), kleine UB-Weichen in den IMP-Bildschirmen und bei den Kampfgeräuschen der neuen Stimme.

**Tech Stack:** C++20, JSON-Patch der Mod, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 4); Überblick und Nutzerentscheidungen im Plan von 4a.

**Vorlage:** Vergleichs-Commits 286cd1cd (Stufe 4), 05539371 (Calico 950), dc522ad9 (Fähigkeiten statt Fragebogen), a42e25d6 (Hauptknöpfe), a3efafcc und 5dbe3c16 (Stimme 4, Kampfgeräusche); Original `Laptop/IMP*.c`.

## Global Constraints

- Wie 4a-4c: Branch `feature/unfinished-business`, kein Upstream-PR, `ios-port` nicht mergen, Push nach Abschluss; Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`; keine Originaldateien und keine Originaltexte im Repo, keine persönlichen Pfade.
- Ohne aktive UB-Mod bleibt JA2 unverändert (IMP, Stimmen, Zufallsfolge, Spielstände).
- UB nur über `UB::IsActive()`/`UB::IsEnabledIn()`. Zahlen 1:1 aus UB. `-Werror=narrowing`. Tabs.

## Entscheidungen

1. **IMP-E-Mails** (Einführung, Ergebnis) kommen mit den E-Mails in Teil 4f.
2. **Fähigkeiten statt Fragebogen:** Der Fork hat dafür den Schalter `imp.pick_skills_directly`; mit UB wird er so gesetzt, wie das Original es tut, sofern das Spiel ihn sonst nicht abschaltet.
3. **Kampfgeräusche der neuen Stimme** wie im Original (Zitat bei starkem Beschuss überspringen, alte und neue Geräusche zufällig mischen) – nur mit UB.

## Review Focus

1. JA2 ohne UB: IMP mit Fragebogen, Stufe, Ausrüstung und drei bzw. sechs Stimmen wie vorher.
2. UB: ein neuer IMP-Söldner hat Stufe 4 und eine Calico 950 ohne Magazin in der Hand.
3. UB: Stimme 4 (Profil 57) wählbar und spielt beim Anheuern und im Kampf ohne Absturz.
4. IMP-Texte mit UB aus den UB-Daten, ohne Originaltext im Repo.
5. Spielstand mit IMP-Söldner speichern und laden.

---

### Task 1: IMP nach UB-Regeln

**Files:**
- Create/Modify: `assets/mods/unfinished-business/data/imp.patch.json`, `game.json`-Patch falls nötig, `UB::DataFile` (`imptext.edt`), IMP-Bildschirme (`src/game/Laptop/IMP*.cc`) für Knöpfe und Ablauf, Kampfgeräusche (`Soldier_Control.cc`/`Dialogue_Control.cc` o. ä.)
- Create: Selbsttest `imp`

- [ ] **Step 1: Failing Selbsttest `imp`:** Mit UB einen IMP-Söldner auf dem Weg des Spiels erstellen (Funktionen, die der Laptop aufruft): Stufe 4, Calico 950 ohne Magazin in der Hand, Stimme 4 wählbar → Profil 57, Texte aus `imptxt25.edt` nicht leer; Speichern und Laden. Ohne UB unverändert (Review Focus 1).
- [ ] **Step 2: Umsetzen** nach den Vergleichs-Commits (Entscheidungen 2, 3).
- [ ] **Step 3: Commit** `Create IMP mercs as in Unfinished Business`.

### Task 2: Abnahme und Dokumentation

- [ ] **Step 1: Dokumentation:** `progress.md` (Patches, Entscheidungen, Grenzen), `README.md` (Selbsttest `imp`, Sichtprüfung der IMP-Seiten), `naechste-schritte.md` (4d erledigt, weiter mit 4e).
- [ ] **Step 2: Gesamtabnahme** wie in den vorigen Teilen.
- [ ] **Step 3: Commit** `Document IMP in Unfinished Business`.
