# Nächste Schritte

Stand: 14. Dezember 2026, abends. Die Arbeit ist hier unterbrochen. Nichts läuft mehr, alles ist
gepusht.

## Überblick

| # | Schritt | Wer | Stand |
|---|---|---|---|
| 1 | iPad-Version testen (Branch `ios-port`) | yoshi5534 | IPA ist gebaut, Test offen |
| 2 | Fehler aus dem iPad-Test beheben | Claude | wartet auf 1 |
| 3 | Etappe 2a fertigstellen | Claude | Tasks 1–4 fertig und geprüft, Task 5 angefangen |
| 4 | UB unter Linux ausprobieren | yoshi5534 | Etappe 1 jederzeit, 2a nach Schritt 3 |
| 5 | Etappe 2b: Gegenangriffe | Claude | noch kein Plan |
| 6 | Pull Requests im Original | Maintainer | neun offen, siehe unten |

## 1. iPad-Test

Nötig ist mindestens Commit `820ced70f` auf `ios-port`, zu erkennen an zwei Disketten oben in der
linken Leiste. Ab `8189fbaa5` baut der Stand mit Clang ohne Nacharbeit.

- [ ] Im Rundenmodus mehrmals auf denselben Gegner schießen, auch am Bildrand
- [ ] Dasselbe in Echtzeit (das ist noch nie getestet worden)
- [ ] Nach dem Schießen ein ganz anderes Feld antippen
- [ ] Einen Gegenstand mit der Hand aufheben
- [ ] Ein Magazin nehmen, Inventar schließen, mit dem X zurücklegen
- [ ] Schnellspeichern, Spiel neu starten, schnellladen

Der iOS-Workflow auf GitHub bekommt manchmal lange keinen Mac. Ein Job, der mit null Schritten
fehlschlägt, hat nur keinen Rechner bekommen: neu starten oder von Hand mit dem anderen
`runner` starten.

## 3. Etappe 2a fertigstellen

Plan: [Etappe 2a](../superpowers/plans/2026-12-14-unfinished-business-stage-2a.md). Dort sind die
erledigten Schritte abgehakt. Umsetzung wie bisher: pro Task ein Agent, danach eine unabhängige
Prüfung, am Ende eine Prüfung des ganzen Branches.

- [ ] **Task 5: Geld, Verträge, Landezone.** Angefangen auf dem Branch `wip/ub-2a-task5`: Der
  Selbsttest `economy` und die Vorarbeit für die Landezone stehen, gebaut oder gelaufen ist dieser
  Stand nicht. Noch kein Schalter ist umgesetzt. Auf `feature/unfinished-business` übernehmen und
  weitermachen.
- [ ] **Task 6: Karte und Radar.** Zusätzlich zum Plan: Die Karte zeigt noch die Minensymbole von
  Arulco. Minensektoren müssen unwählbar bleiben.
- [ ] **Task 7: alle 23 Sektoren betreten, Doku, Abnahme.**
- [ ] `ios-port` in den Branch mergen (Touch-Korrekturen, Schnellladen).
- [ ] Prüfung des ganzen Branches.

**Hinweise zu Task 5** (Zeilen können sich verschoben haben, Pfade unter `src/game`)
- `InitializeMines` (`Strategic/Strategic_Mines.cc`) läuft endlos, wenn alle Minen leer sind. Ohne
  `mine_income` die Schleifen auslassen. An drei Stellen wird durch `GetTownSectorSize` geteilt, das
  in UB 0 ist: `Strategic_Mines.cc` (zweimal), `Map_Screen_Interface_TownMine_Info.cc`.
- `HandleMurderOfCivilian` nicht ganz abschalten, nur die Loyalität.
- `EVENT_DAILY_UPDATE_BOBBY_RAY_INVENTORY` versorgt auch die Händler, dieser Teil bleibt.
- Die Kaution wird in `InitProfileFromContent` (`Tactical/Soldier_Profile.cc`) gesetzt.
- Ausrüstung scheidender Söldner: `Strategic/Merc_Contract.cc`, Sprung zu `no_choice`. Der
  Selbsttest `mercleaves` prüft noch die alte Regel.
- Ältere UB-Spielstände ablehnen: Mod-Version `0.2.0`, `UB::STATE_VERSION` 2, einzige Stelle ist
  `GetLoadRefusal`. Bis dahin laden Stände aus Etappe 1 noch, in ihrer Warteschlange stehen aber
  alte Arulco-Ereignisse.
- Aus der Prüfung von Task 4: `Tactical/Overhead.cc`, Abfrage auf `QUEEN` nach der Liste der
  Todesfolgen auch an `arulco_events` hängen. `Strategic_Event_Handler.cc`, leerer `if`-Zweig bei
  Carmen samt falschem Kommentar.

**Entscheidungen bisher**
- Texte nur auf Englisch. Die neuen Geländenamen stehen mit englischem Text in allen Sprachen, weil
  die Karte sonst abstürzt.
- Varrez benutzt die Nummer von Estoni, die verlassene Mine die von Balime. Alle anderen Städte
  behalten ihre Nummer, haben aber keine Sektoren.
- Wo UB für Hin- und Rückweg verschiedene Kosten hat, gilt der höhere Wert.
- H7, H9, J13 und K15 zeigen ihren Namen sofort, nicht erst nach einem Besuch.

**Zurückgestellt, nicht dringend**
- Selbsttest `world` prüft nur „passierbar/gesperrt“, nicht die Geländeart, und Blutkatzen nur auf
  leicht.
- `quietweek` prüft Gegnergruppen nur am Ende. Für Etappe 3 und 4 anpassen, dann gibt es Quests
  und Figuren.
- Kein Test für die Gefangennahme bei automatisch berechneten Gefechten (2b).

## 5. Etappe 2b

Vorlage ist `Ja25 Strategic Ai.c`: Angriff auf H7 um 7:10 Uhr, Angriffe nach Wahrscheinlichkeit je
Sektor, mindestens vier Stunden Abstand, Prüfung alle 5/3/2 Stunden je nach Schwierigkeit. Dazu
PATCH127, 189, 191, 167 und die Gegnerstärke nach PATCH136.

- Ein Sektor, den der Gegner erobert, bleibt wie im Original „im Besitz“, solange Gegner darin sind.
- `EvolveQueenPriorityPhase` fragt beim Laden den Fortschritt ab, bevor der Zustand gelesen ist.

## 6. Original-Projekt

- Offene Pull Requests: #2597 bis #2605. Bei #2598 (CI) sind die Wünsche des Maintainers umgesetzt.
- Guter Kandidat für später: `958625ac9` auf `ios-port`, Schnellladen tut vor dem ersten Öffnen eines
  Speicher- oder Ladebildschirms nichts.
- Für UB selbst gibt es keinen Pull Request.

## Touch-Eingaben ohne iPad testen

Der Branch `wip/touch-selftest` enthält einen Selbsttest mit künstlichen Fingertipps. Damit wurden die
Fehler beim wiederholten Schießen nachgestellt. Für das Original ist er nicht gedacht.
