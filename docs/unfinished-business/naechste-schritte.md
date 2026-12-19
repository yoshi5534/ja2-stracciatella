# Nächste Schritte

Stand: 19. Dezember 2026. Etappe 3a ist fertig, aber noch nicht gepusht.

Die iPad-Version (`ios-port`) und Unfinished Business bleiben komplett getrennt: kein Merge in
eine der beiden Richtungen.

## Überblick

| # | Schritt | Wer | Stand |
|---|---|---|---|
| 1 | iPad-Version testen (Branch `ios-port`, getrennt von UB) | yoshi5534 | läuft |
| 2 | UB unter Linux ausprobieren, Sichtprüfung aus dem [README](README.md) | yoshi5534 | jederzeit |
| 3 | Etappe 3: Hauptquest (3a fertig, weiter mit 3b) | Claude | 3b noch kein Plan |
| 4 | Pull Requests im Original | Maintainer | neun offen, siehe unten |

**Bisher:** Etappe 1 (Aktivierung, Daten, neues Spiel), Etappe 2a (Welt ohne Arulco,
[Plan](../superpowers/plans/2026-12-14-unfinished-business-stage-2a.md)) und Etappe 2b
(Gegenangriffe und Gegnerstärke, [Plan](../superpowers/plans/2026-12-19-unfinished-business-stage-2b.md),
ef7d8af9d..150eeb510 und dem Korrekturcommit danach) sind fertig. Was dabei entschieden wurde und welche Grenzen bleiben,
steht in [progress.md](progress.md). Etappe 3a (Kraftwerk und Ventilator,
[Plan](../superpowers/plans/2026-12-19-unfinished-business-stage-3a.md), c7dbd7583..a86b311ce und
dem Dokumentationscommit danach) ist ebenfalls fertig.

## 1. iPad-Test

Der Test der iPad-Version läuft getrennt auf dem Branch `ios-port` weiter. Er wird nicht in UB
gemergt.

## 2. UB unter Linux ausprobieren

Die Sichtprüfung steht im [README](README.md). Sie ist jederzeit möglich.

## 3. Etappe 3: Hauptquest

Nach dem [Entwurf](../superpowers/specs/2026-12-13-unfinished-business-design.md) die Hauptquest
von UB: das Kraftwerk mit Lüfter und elektrischem Zaun, der Tunnel, der Komplex, die Raketen
(`QUEST_DESTROY_MISSLES`), das Ende und die Videos, die dafür umgewandelt und abgespielt werden
müssen. Fertig ist die Etappe, wenn sich die Hauptquest von H7 bis zum Abspann ohne Cheats
abschließen lässt. Dazu gehören die Angriffe der Gegner im Untergrund (K15-1, K15-2, L15-2) und
ihr Verhalten in Tunnel und Komplex, die Etappe 2b ausgelassen hat. Die betroffenen Patches
stehen in [progress.md](progress.md) mit „Etappe 3“.

### Etappe 3a: erledigt, offene Punkte für 3b

Fertig sind die Hauptquest ab Spielstart, das Geld in H9 und I10, der Zaun-Schock, Anhalten und
Sprengen des Ventilators in J13 mit dem Durchgang nach J14-1 und die Gegner in den Tunneln. Aufteilung
der Etappe: 3a Kraftwerk und Ventilator, 3b Tunnel, Komplex und Angriffe im Untergrund, 3c
Raketenschalter und Ende, 3d Videos. Für 3b bleiben:

- „Schon im Komplex“ heißt heute: K15-1 gehört dem Spieler oder Söldner stehen dort (nach der
  Sprengung kommen sonst Gegner in die Tunnel). Das Original fragt, ob K15-1 je befreit wurde. Sobald
  Gegner K15-1 zurückerobern können, braucht es ein eigenes Kennzeichen „je befreit“.
- Kein Selbsttest für die Sprengung, während Söldner in K14-1 stehen. Entscheidung 5 selbst (das
  Kennzeichen von K14-1 stellt die Gegner dort an den Eingang) prüft `fanblast`.
- Die befestigte Tür 11419 hat keinen Eintrag für ein Schloss, und ihre Aktion 28 liegt an der
  Oberfläche in K15 (siehe [kartendaten.md](kartendaten.md)).
- Morris trägt weder Schlüssel 32 noch Notiz 336. Die Notiz muss Etappe 3c anlegen.
- Weiter gilt: Sichtprüfung des angehaltenen Ventilators (Untertyp 7) und Abstimmung der
  Zeichenreihenfolge, siehe [progress.md](progress.md).

### Voraussetzungen aus Etappe 2b

Diese Stolperfallen wirken heute nicht, weil Angriffe nie einen Sektor im Untergrund treffen.
Sobald Etappe 3 das ändert, müssen sie behoben sein:

- `src/game/Strategic/Queen_Command.cc` um Zeile 1029: Der Rückfall auf den Kartenrand wirft
  einen `logic_error` für Gruppen, die nur die Ebene (z) wechseln. Im Untergrund gibt es keinen
  Rand. Dort das Feld ohne Begehbarkeitsprüfung behalten oder ein anderes Ausweichfeld wählen.
- `Queen_Command.cc` um Zeile 316 bis 319: `PrepareEnemyForUndergroundBattle` ruft nie
  `HandleArrivalOfReinforcements` auf. Ein Angriffsfeld wird im Untergrund weder benutzt noch
  verbraucht.
- `src/game/UnfinishedBusiness/UB_StrategicAI.cc` um Zeile 253: `OccupySector` schreibt in
  `SectorInfo`. Für einen Sektor im Untergrund würde das den Sektor an der Oberfläche
  überschreiben. Dafür braucht es `FindUnderGroundSector`.
- `UB_StrategicAI.cc` um Zeile 228 bis 232: `SendAttackers` baut Herkunfts- und Zielsektor ohne
  Ebene (z). Es gibt keine Wahl der Ebene wie `Ja25SAI_DetermineWhichLevelToAttackFrom` und
  keine sofortige Kampfvorschau wie im Original.

## Zurückgestellt, nicht dringend

- Selbsttest `world` prüft nur „passierbar/gesperrt“, nicht die Geländeart, und Blutkatzen nur auf
  leicht.
- `quietweek` prüft Gegnergruppen nur am Ende und hält die Angriffe von UB zurück. Für Etappe 3
  und 4 anpassen, dann gibt es Quests und Figuren.
- Kein Test für die Gefangennahme bei automatisch berechneten Gefechten.
- Kein Test für einen verlorenen Kampf im angegriffenen Sektor.
- Söldner-Zitate, die in einem feindlichen Sektor beginnen, endeten in den Selbsttests ohne Bildschirm
  nicht auf der Kartenansicht (der Test `sectors` wartet darauf). Nicht untersucht.
- Kehrt der Trupp nach H9 zurück, ersetzt UB einen der 20 Elitesoldaten durch einen neuen (siehe
  [progress.md](progress.md)). Nicht untersucht.
- `SelfTest_Attacks.cc` ist mit etwa 1040 Zeilen groß geworden.
- Etappe 2b benutzt eine eigene Strategie-KI, der Schalter `queen_ai` bleibt aus. Wird er je
  eingeschaltet, gilt: Der Schalter `town_loyalty` lässt `CheckIfEntireTownHasBeenLiberated` vor
  `UpdateLastDayOfPlayerActivity` zurückkehren (Buchführung der Strategie-KI von JA2), und
  `EvolveQueenPriorityPhase` fragt beim Laden den Fortschritt ab, bevor der Zustand gelesen ist.

## 4. Original-Projekt

- Offene Pull Requests: #2597 bis #2605. Bei #2598 (CI) sind die Wünsche des Maintainers umgesetzt.
- Guter Kandidat für später: `958625ac9` auf `ios-port`, Schnellladen tut vor dem ersten Öffnen eines
  Speicher- oder Ladebildschirms nichts.
- Für UB selbst gibt es keinen Pull Request.

## Touch-Eingaben ohne iPad testen

Der Branch `wip/touch-selftest` enthält einen Selbsttest mit künstlichen Fingertipps. Damit wurden die
Fehler beim wiederholten Schießen nachgestellt. Für das Original ist er nicht gedacht.
