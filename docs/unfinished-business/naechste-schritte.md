# Nächste Schritte

Stand: 14. Dezember 2026, spät abends. Die Arbeit ist hier unterbrochen. Nichts läuft mehr. Die
letzten Commits von Etappe 2a sind noch nicht gepusht.

## Überblick

| # | Schritt | Wer | Stand |
|---|---|---|---|
| 1 | iPad-Version testen (Branch `ios-port`) | yoshi5534 | IPA ist gebaut, Test offen |
| 2 | Fehler aus dem iPad-Test beheben | Claude | wartet auf 1 |
| 3 | Etappe 2a fertigstellen | Claude | Tasks 1–7 fertig, Prüfung des ganzen Branches offen |
| 4 | UB unter Linux ausprobieren | yoshi5534 | Etappe 1 jederzeit, 2a nach Schritt 3 |
| 5 | Etappe 2b: Gegenangriffe | Claude | noch kein Plan |
| 6 | Pull Requests im Original | Maintainer | neun offen, siehe unten |

## 1. iPad-Test

Nötig ist mindestens Commit `820ced70f` auf `ios-port`, zu erkennen an zwei Disketten oben in der
linken Leiste. Ab `8189fbaa5` baut der Stand mit Clang ohne Nacharbeit.

- [x] Im Rundenmodus mehrmals auf denselben Gegner schießen, auch am Bildrand
- [ ] Dasselbe in Echtzeit (das ist noch nie getestet worden)
- [ ] Nach dem Schießen ein ganz anderes Feld antippen
- [x] Einen Gegenstand mit der Hand aufheben
- [x] Ein Magazin nehmen, Inventar schließen, mit dem X zurücklegen
- [ ] Schnellspeichern, Spiel neu starten, schnellladen

Auf `ios-port` liegen neue lokale Commits aus dem iPad-Test, die noch auf dem iPad getestet werden
müssen: Schnellspeichern und -laden abgesetzt von den anderen Knöpfen, ein neues Symbol zum
Klettern, die Auswahl des Trupps bleibt beim Scrollen erhalten, und ein Knopf zum Tauschen der
Plätze statt des wechselnden Cursors.

Der iOS-Workflow auf GitHub bekommt manchmal lange keinen Mac. Ein Job, der mit null Schritten
fehlschlägt, hat nur keinen Rechner bekommen: neu starten oder von Hand mit dem anderen
`runner` starten.

## 3. Etappe 2a fertigstellen

Plan: [Etappe 2a](../superpowers/plans/2026-12-14-unfinished-business-stage-2a.md). Dort sind die
erledigten Schritte abgehakt. Umsetzung wie bisher: pro Task ein Agent, danach eine unabhängige
Prüfung, am Ende eine Prüfung des ganzen Branches.

- [x] **Task 5: Geld, Verträge, Landezone.** 7474e2d43
- [x] **Task 6: Karte und Radar.** 7e115da31
- [x] **Task 7: alle 23 Sektoren betreten, Doku, Abnahme.**
- [ ] `ios-port` in den Branch mergen (Touch-Korrekturen, Schnellladen).
- [ ] Prüfung des ganzen Branches.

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
- Söldner-Zitate, die in einem feindlichen Sektor beginnen, endeten in den Selbsttests ohne Bildschirm
  nicht auf der Kartenansicht (der Test `sectors` wartet darauf). Nicht untersucht.

## 5. Etappe 2b

Vorlage ist `Ja25 Strategic Ai.c`: Angriff auf H7 um 7:10 Uhr, Angriffe nach Wahrscheinlichkeit je
Sektor, mindestens vier Stunden Abstand, Prüfung alle 5/3/2 Stunden je nach Schwierigkeit. Dazu
PATCH127, 189, 191, 167 und die Gegnerstärke nach PATCH136.

- Ein Sektor, den der Gegner erobert, bleibt wie im Original „im Besitz“, solange Gegner darin sind.
- Der Schalter `town_loyalty` lässt `CheckIfEntireTownHasBeenLiberated` vor
  `UpdateLastDayOfPlayerActivity` zurückkehren (Buchführung der Strategie-KI). Solange `queen_ai` aus
  ist, schadet das nicht; muss entflochten werden, wenn 2b die Strategie-KI einschaltet.
- `EvolveQueenPriorityPhase` fragt beim Laden den Fortschritt ab, bevor der Zustand gelesen ist.

## 6. Original-Projekt

- Offene Pull Requests: #2597 bis #2605. Bei #2598 (CI) sind die Wünsche des Maintainers umgesetzt.
- Guter Kandidat für später: `958625ac9` auf `ios-port`, Schnellladen tut vor dem ersten Öffnen eines
  Speicher- oder Ladebildschirms nichts.
- Für UB selbst gibt es keinen Pull Request.

## Touch-Eingaben ohne iPad testen

Der Branch `wip/touch-selftest` enthält einen Selbsttest mit künstlichen Fingertipps. Damit wurden die
Fehler beim wiederholten Schießen nachgestellt. Für das Original ist er nicht gedacht.
