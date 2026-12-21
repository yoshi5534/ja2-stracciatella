# Unfinished Business, Etappe 4e (Händler) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Mit UB handeln Raul (I11) und Betty (I10) mit Werten, Angebot und Regeln von UB, und keine JA2-Sonderregel für einen Händlerplatz greift bei ihnen.

**Architecture:** Betty und Raul bleiben auf den Händlerplätzen 5 und 16 (seit 4a; die Liste braucht 19 Einträge und das Spielstandformat 19 Plätze). Werte und Angebot als Mod-JSON (`dealers.json`-Patch, `dealer-inventory-betty.json`, `dealer-inventory-raul.json`), UB-Regeln als UB-Zweig in der täglichen Händlerpflege, JA2-Sonderregeln fester Händlerplätze mit `!UB::IsActive()`.

**Tech Stack:** C++20, JSON-Patch der Mod, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 4); Überblick und Nutzerentscheidungen im Plan von 4a.

**Vorlage:** Original `Tactical/Arms Dealer Init.c` (42-50, 3025, 3067), `Tactical/ArmsDealerInvInit.c` (56-335, 1195-1203), Vergleichs-Commits 70809a14 (PATCH132) und 8e69b485 (PATCH133).

## Global Constraints

- Wie 4a-4d: Branch `feature/unfinished-business`, kein Upstream-PR, `ios-port` nicht mergen, Push nach Abschluss; Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`; keine Originaldateien und keine Originaltexte im Repo, keine persönlichen Pfade.
- Ohne aktive UB-Mod bleibt JA2 unverändert (alle 19 Händler, Angebot, Reparatur, Zufallsfolge, Spielstände).
- UB nur über `UB::IsActive()`/`UB::IsEnabledIn()`. Zahlen 1:1 aus UB. `-Werror=narrowing`. Tabs.

## Entscheidungen

1. **Plätze 5 und 16** bleiben (Spielstandformat und Listenlänge); die übrigen 17 JA2-Händler sind mit UB nicht im Spiel und werden von keiner UB-Regel berührt.
2. **Bettys Ware nach der Blutkatzen-Quest** (Verbandszeug, Medikits, Compound 18, Keramikplatten, Lame Boy) hängt wie im Original am Queststatus; die Quest kommt in Etappe 5, bis dahin führt Betty diese Ware nicht.
3. **Zitate und Sonderfälle der Handelsoberfläche** (Rauls und Bettys Sprüche), Rauls Sprengfallen und Selbstmord: Etappe 5.
4. **Rauls Barrett:** genau eine, bis sie verkauft ist (Kennzeichen im Spielstand unter `ub.`); falls dafür neuer Zustand nötig ist: `UB::STATE_VERSION` 10, Mod `0.10.0`.

## Review Focus

1. JA2 ohne UB: alle Händler (Tony, Devin, Franz, Gabby, Jake, Keith, Sam …) mit Angebot und Sonderregeln wie vorher.
2. UB: Raul und Betty handeln (kaufen, verkaufen, Wechselgeld) mit UB-Preisfaktoren und Kasse; kein JA2-Sonderfall von Platz 5 (Devin) oder 16 (Perko) greift.
3. Rauls Barrett: nach dem Kauf kommt keine neue; nach Speichern/Laden bleibt das so.
4. Bettys Tex-Videos und der Laptop-Sender werden nie an simulierte Kunden verkauft; mindestens ein PORNOS.
5. Tägliche Pflege über mehrere Tage: gebrauchte Ware 30 %, Zustand 40-90, Barrett immer 100 %, keine tägliche Kassenauffüllung.

---

### Task 1: Händlerdaten

**Files:**
- Modify/Create: `assets/mods/unfinished-business/data/dealers.patch.json`, `dealer-inventory-betty.json`, `dealer-inventory-raul.json` (Mod)
- Create: Selbsttest `dealers`

- [x] **Step 1: Failing Selbsttest `dealers`:** Mit UB: Platz 5 = Betty, 16 = Raul mit UB-Typ, Preisfaktoren, Kasse und Kennzeichen; Angebot nach Spielstart entspricht den Tabellen des Originals (Stichproben); Handel kauft und verkauft mit den UB-Faktoren. Ohne UB unverändert.
- [x] **Step 2: Umsetzen** (Werte aus `Arms Dealer Init.c` 42-50, Angebot aus `ArmsDealerInvInit.c` 56-335).
- [x] **Step 3: Commit** `Stock the dealers of Unfinished Business`.

### Task 2: Händlerregeln und JA2-Sonderfälle

**Files:**
- Modify: `src/game/Tactical/Arms_Dealer_Init.cc`, `ArmsDealerInvInit.cc`, `ShopKeeper_Interface.cc`, `Strategic/Quests.cc`, `Tactical/NPC.cc` (Fundstellen fester Händler-IDs)

- [x] **Step 1: Inventar** aller Stellen mit festen Händler-IDs (Tony 0, Devin 5, Franz, Gabby, Jake, Keith, Sam, Perko 16 …), je „mit UB falsch / harmlos“.
- [x] **Step 2: Failing Selbsttests** für Review Focus 2-5 (mehrere Tage Händlerpflege simulieren).
- [x] **Step 3: Umsetzen** (PATCH132, PATCH133; Entscheidungen 2, 4).
- [x] **Step 4: Commit** `Apply the dealer rules of Unfinished Business`.

### Task 3: Abnahme und Dokumentation

- [x] **Step 1: Dokumentation:** `progress.md` (PATCH124, 132, 133, Entscheidungen, Grenzen), `README.md` (Selbsttest `dealers`, Sichtprüfung Handel bei Raul und Betty), `naechste-schritte.md` (4e erledigt, weiter mit 4f).
- [x] **Step 2: Gesamtabnahme** wie in den vorigen Teilen.
- [x] **Step 3: Commit** `Document the dealers of Unfinished Business`.
