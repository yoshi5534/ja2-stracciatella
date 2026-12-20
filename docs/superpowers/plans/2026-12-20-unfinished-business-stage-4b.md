# Unfinished Business, Etappe 4b (Gegenstände) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Mit UB gibt es alle Gegenstände von UB mit ihren Werten, Namen und Bildern; die 11 umgedeuteten Nummern verhalten sich wie in UB und nicht mehr wie die JA2-Gegenstände (Kreaturenangriffe, Flammenwerfer), und ein neues UB-Spiel mit den UB-Figurendaten (4a Task 1) startet.

**Architecture:** Daten als JSON-Patches der Mod (`items`, `weapons`, `magazines`, `explosives`, `calibres`, Strings) mit `test`+`replace` für umgedeutete und `add` für neue Einträge; Namen über `UB::DataFile` (`itemdesc.edt` → `itmdsc25.edt`). Fest verdrahtete Gegenstandsnummern im Code bekommen UB-Weichen, die UB-Regeln der Patches kommen als kleine UB-Abfragen dazu.

**Tech Stack:** C++20, JSON-Patch der Mod, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 4); Überblick über Etappe 4 und Nutzerentscheidungen im Plan von 4a.

**Reihenfolge:** 4a Task 1 (UB-Figurendaten) ist committet, aber ein neues UB-Spiel wirft, weil die Profile Gegenstände tragen, die der Fork noch nicht kennt (117, 68, 116) bzw. falsch deutet (43, 47, 57). Deshalb kommt 4b vor 4a Tasks 2-4; 4a und 4b werden gemeinsam gepusht, wenn alles grün ist.

**Vorlage:** Original `Tactical/Item Types.h` (290-671), `Tactical/Items.c` (Tabelle ab 58, 905-940), `Tactical/Weapons.c` (122-267, 351), `Tactical/Weapons.h` (80-99), `Tactical/Interface Items.c` (5518), `Tactical/Inventory Choosing.c` (32-60), `Utils/_EnglishText.c` (126-148); Patches PATCH006, 031, 033, 060, 159, 161, 174, 177, 178, 179.

## Global Constraints

- Wie 4a: Branch `feature/unfinished-business`, kein Upstream-PR, `ios-port` nicht mergen; Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`; keine Originaldateien und keine Originaltexte im Repo (Namen nur als Verweise in die UB-Daten), keine persönlichen Pfade.
- Ohne aktive UB-Mod bleibt JA2 unverändert (Gegenstände, Waffen, KI, Zufallsfolge, Spielstände).
- UB nur über `UB::IsActive()`/`UB::IsEnabledIn()`. `UB::STATE_VERSION` 8 und Mod `0.8.0` setzt 4a Task 4; 4b ändert sie nicht.
- Zahlen 1:1 aus dem UB-Code. Vor dem Commit `-Werror=narrowing`. Tabs.

## Entscheidungen

1. **Namen und Beschreibungen** aller Gegenstände mit UB aus `itmdsc25.edt` über `UB::DataFile` (damit auch umbenannte JA2-Gegenstände ihren UB-Namen tragen). Die einzelnen Verweise aus 3c für 336 dürfen bleiben oder entfallen.
2. **Bodenbilder** wie im Original: der Überlauf in die nächste Bildgruppe (GUNS ab 51 → P1ITEMS, P1ITEMS ab 139 → P2ITEMS) wird nachgebildet, damit jeder Gegenstand das Bild hat, das er im Original auf dem Boden hatte.
3. **Kaliber:** drei neue (Kanonenkugel, .50, 9 mm VAL) als 17-19 angehängt; Namen aus den UB-Daten oder, wo nicht als Datei vorhanden, als eigene kurze Bezeichnungen (keine Originaltexte).
4. **Waffengeräusche** aus den UB-Daten über die vorhandenen Überschreibungen pro Waffe.
5. **Regeln:** PATCH177 (VAL gilt als schallgedämpft), PATCH060 (Che-Feldflasche wie Feldflasche, GL_FLARE aus dem Granatwerfer), PATCH161 (Hand Cannon), PATCH178 (kein Flammenwerfer, Nummer 63 schießt keine Flammen), PATCH031 (kein Kreaturengas), PATCH033/006 (Knicklicht-Geräusch), PATCH159 (KI und Leuchtgranate), PATCH174 (KI benutzt den Unterlauf-Granatwerfer nicht), PATCH179 (Gegner tragen keine Kleinteile und Messer), Armee-Waffenwahl Stufe 10 = PSG1.

## Review Focus

1. JA2 ohne UB: Gegenstände 43-48, 57, 63, 115, 154, 331 und alle Kreaturenangriffe wie vorher.
2. Mit UB: Barrett, TAR21, VAL, Micro Uzi, Hand Cannon schießen wie Waffen ihrer Art; nichts davon löst Kreaturen- oder Flammenlogik aus.
3. Neues UB-Spiel startet; alle Figuren mit UB-Ausrüstung; Karten laden ohne übersprungene Gegenstände.
4. Spielstand speichern und laden mit den neuen Gegenständen im Inventar.
5. Bilder: Inventar-, Groß- und Bodenbild jedes neuen Gegenstands laden ohne Ausnahme.

---

### Task 1: Daten der Gegenstände

**Files:**
- Create: `assets/mods/unfinished-business/data/{items,weapons,magazines,explosives,calibres}.patch.json` (erweitern, wo vorhanden), String-Patches für Kaliber
- Modify: `UB::DataFile` (Eintrag `itemdesc.edt`), `src/externalized/ItemModel.cc` (~11) o. ä., Selbsttests `profiles`/`maps`/`mapsurvey`, neuer Selbsttest `items`

- [ ] **Step 1: Failing Selbsttest `items`:** Mit UB sind alle Nummern, die das Original definiert, definiert, mit Klasse, Kaliber, Magazin und Werten wie im Original (Stichproben aus der Tabelle der Recherche: 43, 47, 48, 57, 63, 66, 68, 117, 120, 154, 331); jeder Name nicht leer; Inventar- und Großbild laden. Ohne UB unverändert. `profiles` und ein neues UB-Spiel laufen durch (Review Focus 3).
- [ ] **Step 2: Umsetzen** (Entscheidungen 1, 3, 4).
- [ ] **Step 3: Commit** `Add the items of Unfinished Business`.

### Task 2: Fest verdrahtete Gegenstandsnummern

**Files:**
- Modify: `LOS.cc` (~3282), `Weapons.cc` (~3227, 3386, 3395, 3843, 3862), `Attacks.cc` (~1156, 1386), `Inventory_Choosing.cc` (~1769-1812), `Turn_Based_Input.cc` (~1881) und weitere Fundstellen

- [ ] **Step 1: Inventar:** alle Verwendungen der Konstanten für 43-48, 57, 63, 115, 154, 331 mit „mit UB falsch / harmlos“.
- [ ] **Step 2: Failing Selbsttests:** Mit UB schießt ein Söldner mit Hand Cannon (63) ohne Flammen, mit TAR21 (47) und VAL (48) als Gewehr; ohne UB unverändert (Review Focus 1, 2).
- [ ] **Step 3: Umsetzen** (PATCH178, PATCH031 und UB-Weichen).
- [ ] **Step 4: Commit** `Keep JA2 item rules off the items of Unfinished Business`.

### Task 3: Regeln der UB-Gegenstände

**Files:**
- Modify: Fundstellen der Patches laut Entscheidung 5, `army-gun-choice-*.patch.json`

- [ ] **Step 1: Failing Tests** je Regel (Unit- oder Selbsttest, so klein wie möglich): VAL ohne Schalldämpfer leise; Che-Feldflasche trinkbar; GL_FLARE im Granatwerfer ladbar; Gegner ohne Kleinteile/Messer; Armee Stufe 10 bekommt PSG1; KI ohne Unterlauf-Granatwerfer.
- [ ] **Step 2: Umsetzen.**
- [ ] **Step 3: Commit** `Apply the item rules of Unfinished Business`.

### Task 4: Bodenbilder, Abnahme, Dokumentation

**Files:**
- Modify: Bildwahl für Bodenbilder (Fork-Gegenstück zu `GetTileGraphicForItem`), Selbsttest `maps` (0 übersprungene Gegenstände mit UB), `docs/unfinished-business/progress.md`, `README.md`

- [ ] **Step 1: Failing Selbsttest:** Bodenbild jedes UB-Gegenstands lädt und entspricht dem Überlauf des Originals (Entscheidung 2); `maps` mit UB überspringt 0 Gegenstände.
- [ ] **Step 2: Umsetzen.**
- [ ] **Step 3: Dokumentation** (Patches, Entscheidungen, Gegenstandstabelle ohne Originaltexte) und **Gesamtabnahme** wie in den vorigen Etappen.
- [ ] **Step 4: Commit** `Document the items of Unfinished Business`.
