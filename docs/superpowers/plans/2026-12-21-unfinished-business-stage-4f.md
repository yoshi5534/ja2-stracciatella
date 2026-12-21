# Unfinished Business, Etappe 4f (E-Mails und Speck) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Mit UB liest der Laptop die E-Mails aus `EMAIL25.EDT` mit der Offset-Tabelle von UB und schickt die Mails, die nicht an Quests hängen (Spielstart, I.M.P., A.I.M.-Antworten, Erstattungen); Speck spricht auf der MERC-Seite die Sprüche, die UB für ihn vorsieht. Danach ist Etappe 4 fertig.

**Architecture:** `UB::DataFile` bekommt `email.edt` → `email25.edt`; die Stelle, die Mail-Texte lädt (`EMail.cc` `loadEncryptedString`), fragt sie direkt. Die Offsets von UB stehen als Konstanten in einem UB-Modul; die Mail-Verteiler prüfen UB zuerst (die Offsets überschneiden sich mit JA2s). Speck: UB-Zweig in `Mercs.cc` mit den UB-Zitaten 76-103, einmalige Zitate im Zustand `ub.`.

**Tech Stack:** C++20, JSON-Patch der Mod, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 4); Überblick und Nutzerentscheidungen (E-Mails in Etappe 4) im Plan von 4a.

**Vorlage:** Original `Laptop/email.c`, `Laptop/email.h`, `Laptop/mercs.c`, `Laptop/Speck Quotes.h`; Vergleichs-Commits zur Mail-Tabelle (PATCH071, PATCH128), a436e0da und c708a1d4 (Erstattungsmails).

## Global Constraints

- Wie 4a-4e: Branch `feature/unfinished-business`, kein Upstream-PR, `ios-port` nicht mergen, Push nach Abschluss; Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`; keine Originaldateien und keine Originaltexte im Repo (Mail- und Zitattexte nur aus den UB-Daten), keine persönlichen Pfade.
- Ohne aktive UB-Mod bleibt JA2 unverändert (Mails, Speck, I.M.P.-Code, Zufallsfolge, Spielstände).
- UB nur über `UB::IsActive()`/`UB::IsEnabledIn()`. Neuer Zustand unter `ub.`; `UB::STATE_VERSION` auf die nächste Nummer nach 4e, Mod-Version entsprechend. Zahlen 1:1 aus UB. `-Werror=narrowing`. Tabs.

## Entscheidungen

1. **Specks Zitate sind nicht umnummeriert** (0-75 wie JA2, UB ergänzt 76-103); geändert wird, welche er spielt: erster Besuch 76-82, später 83 oder 84, nach dem Anheuern 85 und 87 je einmal, „kann ich mir nicht leisten“ als Zitat 86 statt Meldungsfenster, Plaudern 100-102, Gaston 94/96/98, Stogie 95/97/99; alle Konto-, Pleite-, allgemeinen und Leerlauf-Eröffnungen aus. Die Speck-Zitate sind Original-Sprachaufnahmen des Nutzers (keine Söldner-Zitate von JA2), daher keine Ausnahme wie in 3a.
2. **Mails in 4f:** Spielstart (STARTGAME, AIMDISCOUNT), I.M.P. (IMP_INTRO, IMP_AGAIN), A.I.M.-Antworten, Erstattungen (AIM_REFUND, MERC_REFUND). Die I.M.P.-Ergebnismail schickt UB nie (aus über `imp.patch.json`); Pilot, Manuel, Miguel, Glückwünsche, Beförderungen und Enrico am Ende: Etappe 5.
3. **I.M.P.-Code** mit UB der Code aus der UB-Mail (GP97SL), damit Mail und Eingabe zusammenpassen.
4. **Abschalten wie im Original:** MERC-Stufenaufstieg-Mail und die Mail über tote, nicht angeheuerte Söldner.
5. **Offsets als Code-Konstanten** in einem UB-Modul (ein JSON-Format für Mails gibt es im Fork nicht).

## Review Focus

1. JA2 ohne UB: alle Mails, Speck-Zitate, I.M.P.-Code wie vorher.
2. UB: Spielstart-Mails und I.M.P.-Mail lesbar mit Text aus `EMAIL25.EDT`, kein JA2-Text an der falschen Stelle (Offsets 0, 13, 176 überschneiden sich).
3. UB: Erstattungsmail kommt genau einmal je Erstattung, mit dem richtigen Söldnernamen.
4. UB: Speck spielt Einführung und Anheuer-Zitate je einmal, auch nach Speichern/Laden; nie „fast pleite“.
5. Spielstand mit Mails im Posteingang speichern und laden.

---

### Task 1: Mail-Datei, Spielstart- und I.M.P.-Mails

**Files:**
- Modify: `UB::DataFile` (`email.edt`), `src/game/Laptop/EMail.cc`, neues UB-Modul für Offsets, `imp.patch.json`, `game.json`-Patch (Mails über tote Söldner), `Campaign.cc` (Stufenaufstieg), Selbsttests `quietweek`, `hiring`, `imp`
- Create: Selbsttest `emails`

- [x] **Step 1: Failing Selbsttest `emails`:** Mit UB nach Spielstart die Mails des Originals im Posteingang mit nicht leerem Text aus `EMAIL25.EDT` (Vergleich zur Laufzeit gegen die Datei, keine Texte im Repo); I.M.P.-Mail und Code GP97SL funktionieren; A.I.M.-Antwort-Offset; keine Stufenaufstieg- oder Totenmail; Speichern/Laden. Ohne UB unverändert.
- [x] **Step 2: Umsetzen** (Entscheidungen 2-5).
- [x] **Step 3: Commit** `Send the e-mails of Unfinished Business`.

### Task 2: Erstattungsmails und Speck

**Files:**
- Modify: `src/game/Strategic/Merc_Contract.cc` (markierte Stelle), `src/game/Laptop/Mercs.cc`, `mercs-MERC-listings.patch.json` (Gaston/Stogie-Zitate), Selbsttest `hiring`

- [x] **Step 1: Failing Selbsttests:** Erstattung AIM/MERC schickt die passende Mail einmal (Review Focus 3); Speck: erster Besuch spielt 76-82, später 83/84, nach dem Anheuern 85 und 87 je einmal (auch nach Laden), zu wenig Geld → Zitat 86, nie 15/16, Gaston/Stogie-Zitate (Review Focus 4). Ohne UB unverändert.
- [x] **Step 2: Umsetzen** (Entscheidung 1).
- [x] **Step 3: Commit** `Let Speck and the refund mails speak Unfinished Business`.

### Task 3: Abschluss von Etappe 4

- [x] **Step 1: Dokumentation:** `progress.md` (Patches, Entscheidungen, Grenzen; Zusammenfassung von Etappe 4), `README.md` (Selbsttest `emails`, Sichtprüfung Posteingang und Speck), `naechste-schritte.md` (Etappe 4 fertig, weiter mit Etappe 5 – Plan mit dem Nutzer abstimmen).
- [x] **Step 2: Gesamtabnahme** wie in den vorigen Teilen.
- [x] **Step 3: Commit** `Document e-mails and Speck in Unfinished Business`.
