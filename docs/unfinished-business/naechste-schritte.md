# Nächste Schritte

Stand: 20. Dezember 2026. Etappe 3 ist abgeschlossen (3a bis 3d). In Etappe 4 ist 4b (Gegenstände)
fertig, von 4a (Figurendaten) der erste Teil.

Die iPad-Version (`ios-port`) und Unfinished Business bleiben komplett getrennt: kein Merge in
eine der beiden Richtungen.

## Überblick

| # | Schritt | Wer | Stand |
|---|---|---|---|
| 1 | iPad-Version testen (Branch `ios-port`, getrennt von UB) | yoshi5534 | läuft |
| 2 | UB unter Linux ausprobieren, Sichtprüfung aus dem [README](README.md) | yoshi5534 | jederzeit |
| 3 | Etappe 4: Söldner, Anheuern, Waffen, Gegenstände, Händler | Claude | 4b fertig, 4a läuft, noch nicht gepusht |
| 4 | Pull Requests im Original | Maintainer | neun offen, siehe unten |

**Bisher:** Etappe 1 (Aktivierung, Daten, neues Spiel), Etappe 2a (Welt ohne Arulco,
[Plan](../superpowers/plans/2026-12-14-unfinished-business-stage-2a.md)) und Etappe 2b
(Gegenangriffe und Gegnerstärke, [Plan](../superpowers/plans/2026-12-19-unfinished-business-stage-2b.md),
ef7d8af9d..150eeb510 und dem Korrekturcommit danach) sind fertig. Was dabei entschieden wurde und welche Grenzen bleiben,
steht in [progress.md](progress.md). Etappe 3a (Kraftwerk und Ventilator,
[Plan](../superpowers/plans/2026-12-19-unfinished-business-stage-3a.md), c7dbd7583..a86b311ce und
dem Dokumentationscommit danach), Etappe 3b (Tunnel, Komplex und Angriffe im Untergrund,
[Plan](../superpowers/plans/2026-12-20-unfinished-business-stage-3b.md), 66654390b..951341580 und
dem Dokumentationscommit danach), Etappe 3c (Raketenschalter und Ende,
[Plan](../superpowers/plans/2026-12-20-unfinished-business-stage-3c.md), 3e15f824f..11408fedc und
dem Dokumentationscommit danach) und Etappe 3d (Videos,
[Plan](../superpowers/plans/2026-12-20-unfinished-business-stage-3d.md), fcfcfacb4..8d02bec95 und
dem Dokumentationscommit danach) sind ebenfalls fertig. Damit ist Etappe 3 abgeschlossen.

## 1. iPad-Test

Der Test der iPad-Version läuft getrennt auf dem Branch `ios-port` weiter. Er wird nicht in UB
gemergt.

## 2. UB unter Linux ausprobieren

Die Sichtprüfung steht im [README](README.md). Sie ist jederzeit möglich.

## 3. Etappe 4: Söldner, Anheuern, Waffen, Gegenstände, Händler

Etappe 4 hat sechs Teile, je mit eigenem Plan (Überblick im
[Plan von 4a](../superpowers/plans/2026-12-20-unfinished-business-stage-4a.md)):

| Teil | Inhalt | Stand |
|---|---|---|
| 4a | Figurendaten (`JA25PROF.DAT`, Rollen, fest verdrahtete Figurennummern, Morris) | Task 1 fertig (99213a317), Tasks 2 bis 4 offen |
| 4b | Gegenstände, Waffen, Kaliber ([Plan](../superpowers/plans/2026-12-20-unfinished-business-stage-4b.md)) | fertig, ecdcd10b6..2c539c2cd und der Dokumentationscommit danach |
| 4c | Anheuern bei AIM und M.E.R.C., Entlassungssperre ab Spalte 14, Biggens | offen |
| 4d | IMP (Stufe 4, Calico 950, Stimme 57) | offen |
| 4e | Händler Raul und Betty | offen |
| 4f | Specks Sprüche, E-Mails aus `EMAIL25.EDT` | offen |

4b kam vor den Tasks 2 bis 4 von 4a, weil ein neues UB-Spiel mit den UB-Figurendaten an
unbekannten Gegenständen scheiterte. Jetzt startet es. Was in 4b entschieden wurde und welche
Grenzen bleiben, steht in [progress.md](progress.md) unter „Etappe 4b“.

Als Nächstes:

- **4a Tasks 2 bis 4** (Typen und Namen der Figuren in der Mod, fest verdrahtete Figurennummern,
  Morris, Spielstandversion 8 und Mod 0.8.0). Bis dahin scheitern mit UB die Selbsttests
  `quietweek` und `march`: Die UB-Profile stellen Manuel, Biggens, Betty, Raul, Jerry und Rudy in
  ihre Sektoren, und `march` hält in I9 bei Manuel an.
- **Gemeinsamer Push** von 4a und 4b, wenn alle Selbsttests grün sind.
- Danach 4c bis 4f.

Vor dem Push:

- **iOS-Build in der CI:** `gh workflow run ios.yml --ref feature/unfinished-business` starten und
  prüfen, dass pl_mpeg und `MpegVideo` mit clang ohne Fehler übersetzen. Hier ist nur gcc
  geprüft.
- **Sichtprüfung der Videos** (siehe [README](README.md)): Videos einmal umwandeln, dann Bild und
  Ton beider Videos ansehen und anhören, auch den Abbruch mit einer Taste. Die Selbsttests laufen
  ohne Ton.

Offene Punkte aus Etappe 3:

- Sichtprüfung von Notiz, Textfenster, Schaltpult, Schalter, Ausblenden, K16 und Abspann (siehe
  [README](README.md)). Hintergrund und Lage der Gesichter im Abspann sind die von JA2.
- Ein Video, das erst in der Mitte beschädigt ist, spielt bis zum Ende weiter und zeigt verrauschte
  Bilder, statt abzubrechen. pl_mpeg ist dafür lokal geändert (Grenzprüfungen), ein Update muss den
  Patch in `dependencies/lib-pl_mpeg/patches` wieder anwenden.
- Kein Test dafür, dass die 2 Sekunden nach dem Schalter ablaufen, während ein Gegner einen
  Unterbrechungszug hat. Das muss von Hand geprüft werden: Schalter betätigen, während ein Gegner
  einen Unterbrechungszug bekommt, und darauf achten, dass das Ende trotzdem nach 2 Sekunden
  beginnt.
- Kein Test für das Speichern während des Endes im Modus „Tot ist tot“. Der Code sperrt es in
  `DoDeadIsDeadSave()`, der Selbsttest `ending` läuft aber nur ohne diesen Modus.
- Laptop, Abschiedszitate, Morris' Zitate und die Texte der Notiz aus UB kommen in Etappe 5, die
  Profildaten von Morris in Etappe 4. Bis dahin setzt ein neues Spiel Profil 75 nach L15-3.
- Kein Selbsttest für die Sprengung des Ventilators, während Söldner in K14-1 stehen. Dafür braucht
  es einen auf zwei Sektoren geteilten Trupp.
- Sichtprüfung des angehaltenen Ventilators (Untertyp 7) und Abstimmung der Zeichenreihenfolge,
  siehe [progress.md](progress.md).
- Detail-Platzierungen in zurückeroberten Sektoren werden nicht entfernt (Entscheidung 7 von 3b,
  `Ja25 Strategic Ai.c:2609-2622`).
- Pausensperre auf der Kartenansicht, einmal nach Söldner-Zitaten in einem Selbsttest gesehen. Beim
  nächsten Auftreten den Grund der Sperre ins Log schreiben.
- `attack-l15-2` stellt den Sektorwechsel nur mit dem Merker `gfTacticalTraversal` nach.
- In `ApproachOf` (`UB_StrategicAI.cc`) fehlt ein Kommentar, dass der Rückfall nie erreicht wird.
- Die Hilfsfunktionen der Selbsttests (Betreten, Laden, Speichern, Gegner töten) stehen doppelt in
  mehreren Dateien. `SelfTest_Attacks.cc`, `SelfTest_Complex.cc`,
  `SelfTest_UndergroundAttacks.cc` und `SelfTest_Ending.cc` sind groß geworden.
- Kleinigkeiten aus den Reviews von 3c: `missileswitch` lässt 500 ms Spielraum für die Zeit
  zwischen Schalter und Prüfung, das kann auf einem langsamen Rechner knapp werden. Ein Söldner mit
  Profil lädt beim Entstehen jedes Mal den Zustand der Hauptquest.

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
