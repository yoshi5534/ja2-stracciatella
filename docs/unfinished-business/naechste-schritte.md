# Nächste Schritte

Stand: 21. Dezember 2026. Etappe 3 ist abgeschlossen (3a bis 3d). In Etappe 4 sind 4a (Figuren),
4b (Gegenstände), 4c (Anheuern), 4d (I.M.P.) und 4e (Händler) fertig, als Nächstes kommt 4f (E-Mails und Speck).

Die iPad-Version (`ios-port`) und Unfinished Business bleiben komplett getrennt: kein Merge in
eine der beiden Richtungen.

## Überblick

| # | Schritt | Wer | Stand |
|---|---|---|---|
| 1 | iPad-Version testen (Branch `ios-port`, getrennt von UB) | yoshi5534 | läuft |
| 2 | UB unter Linux ausprobieren, Sichtprüfung aus dem [README](README.md) | yoshi5534 | jederzeit |
| 3 | Etappe 4: Söldner, Anheuern, Waffen, Gegenstände, Händler | Claude | 4a bis 4e fertig, als Nächstes 4f |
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

Fertig ist Etappe 4, wenn alles UB-Inventar verfügbar ist und die UB-Regeln fürs Anheuern gelten.
Sie hat sechs Teile, je mit eigenem Plan (Überblick im
[Plan von 4a](../superpowers/plans/2026-12-20-unfinished-business-stage-4a.md)):

| Teil | Inhalt | Stand |
|---|---|---|
| 4a | Figurendaten (`JA25PROF.DAT`, Namen und Rollen, fest verdrahtete Figurennummern, Morris) | fertig, 99213a317, d2acab19e..75241568e und die Commits der Abnahme danach |
| 4b | Gegenstände, Waffen, Kaliber ([Plan](../superpowers/plans/2026-12-20-unfinished-business-stage-4b.md)) | fertig, ecdcd10b6..2c539c2cd und der Dokumentationscommit danach |
| 4c | Anheuern bei AIM und M.E.R.C. (einmalige Gebühr mit Ausrüstung, ohne Kaution und Vertragsende; M.E.R.C. ab Tag 1 mit Gaston und Stogie), Entlassungssperre ab Spalte 14, Biggens | fertig, 42feba4fb..38d9f79e8 und die Korrektur danach ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-4c.md)) |
| 4d | I.M.P. (Stufe 4, Calico 950, Stimme 57, Fähigkeiten statt Fragebogen, neue Reihenfolge der Seiten) | fertig, bb4ff6212, 1dc1a520b und der Dokumentationscommit danach ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-4d.md)) |
| 4e | Händler Raul (I11) und Betty (I10) | fertig, e07a47568, c514f9531 und der Dokumentationscommit danach ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-4e.md)) |
| 4f | Specks Sprüche auf der M.E.R.C.-Seite, E-Mails aus `EMAIL25.EDT` | als Nächstes |

**Entscheidungen des Nutzers (20. Dezember 2026):**

- Kein Import von Söldnern aus JA2-Spielständen. Das Original braucht dafür ein eigenes
  Windows-Programm. Tex ist also im Spiel, John Kulba fehlt, wie im Original ohne Import.
- Zahlen und Preise von Söldnern, Waffen und Händlern kommen 1:1 aus UB, **außer dem Startgeld**,
  das wie im Fork bleibt.
- Die E-Mails von UB kommen schon in Etappe 4 (Teil 4f), nicht erst mit den Gesprächen in Etappe 5.
- Die Entlassungssperre ab Spalte 14 kommt mit den Regeln fürs Anheuern in 4c.

Für Etappe 5 bleiben: Biggens' Bomben (Aktionen 25 und 26), Gespräche zum Anwerben, Jerrys
Absturzszene, Rauls Selbstmord und Bettys Ware nach Quests.

4b kam vor den Aufgaben 2 bis 4 von 4a, weil ein neues UB-Spiel mit den UB-Figurendaten an
unbekannten Gegenständen scheiterte. Was in 4a und 4b entschieden wurde und welche Grenzen
bleiben, steht in [progress.md](progress.md) unter „Etappe 4a“, „Etappe 4b“ und „Etappe 4c“.
Spielstände der Etappen 1 bis 3 laden seit 4a nicht mehr, die von 4a und 4b seit 4c nicht mehr
(Zustand 9, Mod 0.9.0).

Als Nächstes:

- **Push** von 4e.
- **4f** (E-Mails und Speck).

Offene Punkte aus 4d:

- **Sichtprüfung** der I.M.P.-Seiten (siehe [README](README.md)): Reihenfolge Porträt, Stimme,
  Fähigkeiten, Eigenschaften, passen die Hinweistexte, spielt die Probe der Stimme 4.
- **4f:** Die Mails von I.M.P. (Einführung, Ergebnis). Der Fork schickt die Ergebnis-Mail mit UB
  noch (`send_profile_results_email`), das Original nicht. Dabei `EMail.cc` prüfen: Ist das Profil
  nicht vergeben, nimmt die Ergebnis-Mail `PLAYER_GENERATED_CHARACTER_ID + iVoiceId`. Mit UB kann
  `iVoiceId` 6 sein, das ergibt Profil 57, keinen Platz von I.M.P.
- **Selbsttest `imp`:** Er prüft keine Zurückwege (Abbrechen auf der letzten Seite, Porträt und
  Stimme erneut öffnen) und setzt Code und Geschlecht direkt.
- **API:** `UB::PlaysOldBattleSound` nimmt anders als `SaysUnderHeavyFire` kein Kampagnenflag, der
  Aufrufer prüft `UB::IsActive()`. Eine Linie wäre klarer.

Offene Punkte aus 4c:

- **Sichtprüfung** der Seiten von A.I.M. und M.E.R.C. und des Entlassens (siehe
  [README](README.md)): Passen „Einmalig“ und „Mit Ausrüstung“ in ihre Knöpfe und „Einmalig:“ in
  die Akten von M.E.R.C., wie sieht die leere Stelle des Kontos auf der Startseite aus, ist die
  Meldung der Entlassungssperre ganz zu lesen.
- **4f:** Specks Sprüche in der Nummerierung von UB (auch zu Gaston und Stogie), die E-Mails zur
  Erstattung von A.I.M. und M.E.R.C. (die Stelle in `Merc_Contract.cc` ist markiert).
- **Etappe 5:** die Gaben nach der Laptop-Quest (Messer, Feldflasche, Uhr), der Spruch eines
  Söldners, der ab Spalte 14 nicht geht, Biggens' einmalige Zahlung über sein Gespräch.
- **Finanzen:** Die Erstattung erscheint wie im Original als Anheuerung mit positivem Betrag. Mit
  den Mails in 4f prüfen, ob ein eigener Text besser ist.

Offene Punkte aus 4e (Händler), für Etappe 5:

- **`RestockUBDealersInstantly`** braucht einen Aufrufer in `HandleBloodCatDeaths`. Das Abhaken der
  Quests fehlt ebenfalls: 24 `QUEST_FIX_LAPTOP` (endet im Original beim Kauf von Bettys Laptop-Sender,
  `ShopKeeper Interface.c:4046, 8044`), 25 `QUEST_GET_RID_BLOODCATS_AT_BETTYS` (in `HandleBloodCatDeaths`)
  und 26 (Rauls Muskete, Start und Ende im Handelsbildschirm).
- **Laptop-Sender:** Bis dahin ist der Kauf bei Betty ein gewöhnlicher Gegenstand, `QUEST_FIX_LAPTOP`
  endet nie, und Betty hat jeden Tag einen neuen Sender (kein Exploit: Kauf ×1,25, Rückkauf ×0,75). Bettys Ware nach der Blutkatzen-Quest erscheint erst dann.
- **Handelsbildschirm:** Preis der Tex-Videos, halber Preis der Barrett nach der Muskete, Sprüche und
  Fakten von Raul und Betty (auch „Bestand verändert“), Rauls Sprengfallen und Selbstmord.
- **Quest 25** teilt die Nummer mit JA2s `QUEST_KILL_DEIDRANNA` (Lua-Namen), beim Trennen der Quests
  klären.
- **Spielstände von vor 4e:** Betty hat dort keine Tex-Videos. 4f hebt den Zustand an.

Offene Punkte aus 4a und 4b:

- **Tileset 1:** Die Karten I13-1 und J13-1 benutzen das JA2-Tileset 1. Für fehlende Bilder nimmt
  das Original Tileset 0, der Fork Tileset 50. Einige Bodenbilder von Gegenständen weichen dort
  ab, siehe [progress.md](progress.md). Prüfen, ob der Fork mit UB auf Tileset 0 zurückfallen soll.
- **VAL:** Dass sie leise ist, fehlt unter den Vorteilen in der Beschreibung. Der Text steht im
  Original im Programm, der Fork hat keine Datenstelle dafür.
- **Editor:** Eine Kreatur, die man mit UB im Editor setzt, bekommt UB-Waffen (Nummern 43 bis 48
  und 57).
- **Kleines Porträt von Maria:** UB streicht es, die Mod behält es (harmlos, Maria fehlt in UB).
- **`firstbattle` mit UB** scheitert selten an „time passes at normal speed“ bei der Landung, zweimal
  gesehen. Rate siehe [progress.md](progress.md). Scheitert er wieder, nennt die Meldung den Zustand
  der Pause, und das Spielprotokoll bleibt im Ordner `selftest-tmp` des Builds. Damit den Grund
  suchen, ohne den Test zu wiederholen.
- **Anwerben:** Die UB-Regeln in `RecruitRPC` (Tex getarnt, Spruch, Aktion 309) in Etappe 5
  übernehmen. Den Vertragsbeginn setzt seit 4c jedes Anwerben.
- **Gesprächsaktionen** von JA2 mit JA2-Figuren und die UB-Aktionen 301 bis 310: Etappe 5.
- **Gesicht von Jerry:** Das Original lädt Jerry (76) mit den Gesichtern für Gespräche ohne Figur
  vor. Im Fork steht diese Liste im C++-Code (`Dialogue_Control.cc`). Mit seinen Gesprächen in
  Etappe 5 übernehmen.
- **Spruchtabellen ab Profil 75:** `QArray.cc` prüft die Profilnummer nicht gegen die Größe der
  Tabellen, wie im Original. Nur ändern, falls je eine Figur ab 75 dorthin gelangt.
- **Faustschläge:** Die Sicherheitsprüfung lässt im Fork auch leere Hände zu (`IC_NONE`), das
  Original nicht. Eine ältere Abweichung des Forks, auch ohne UB.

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
- Laptop, Abschiedszitate, Morris' Zitate und die Texte der Notiz aus UB kommen in Etappe 5. Die
  Profildaten von Morris kommen seit 4a aus `JA25PROF.DAT`.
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
- `quietweek` prüft Gegnergruppen nur am Ende und hält die Angriffe von UB zurück. Für Etappe 5
  anpassen, dann gibt es Quests.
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
