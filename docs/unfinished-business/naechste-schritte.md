# Nächste Schritte

Stand: 25. Dezember 2026. Etappe 3 (3a bis 3d) und Etappe 4 (4a bis 4f: Figuren, Gegenstände,
Anheuern, I.M.P., Händler, E-Mails und Speck) sind abgeschlossen. Etappe 5 (Gespräche, Begleiter,
Nebenquests und die Reste der Priorität 2) ist mit dem Nutzer abgestimmt und läuft: Die Teile 5a
(Grundlagen für Dialoge, lesbare Spielstände), 5b (Absturz, Jerry, kaputter Laptop), 5c (Betty,
Raul, Quests 24 bis 26, Quest-Mails), 5d (Manuel, Biggens, Tex), 5e (Söldner-Zitate und Morris), 5f
(Abschied und Laptop am Ende) und 5g (Reste der Priorität 2 und Aufräumen) sind fertig. Etappe 6
(iPad) und Etappe 7 (alle Plattformen) sind umgesetzt und unter Linux und in der CI abgenommen. Als
Nächstes spielt der Nutzer durch (5h) und prüft die Plattformen auf den Geräten. Siehe „Etappe 5“,
„Etappe 6: iPad“ und „Etappe 7: alle Plattformen“ unten.

Die iPad-Version (`ios-port`) bleibt frei von Unfinished Business. In Etappe 6 wurde `ios-port` in den
UB-Branch gemergt (25ecae1a6, Entscheidung des Nutzers vom 22. Dezember 2026), nicht umgekehrt.

## Überblick

| # | Schritt | Wer | Stand |
|---|---|---|---|
| 1 | iPad-Version testen (Branch `ios-port`, getrennt von UB) | yoshi5534 | läuft |
| 2 | UB unter Linux ausprobieren, Sichtprüfung aus dem [README](README.md) | yoshi5534 | jederzeit |
| 3 | Etappe 4: Söldner, Anheuern, Waffen, Gegenstände, Händler, E-Mails | Claude | fertig (4a bis 4f) |
| 3b | Etappe 5: Gespräche, Begleiter, Nebenquests | Claude | 5a bis 5g fertig |
| 3c | Etappe 5h: Durchspielen unter Linux, Fehlerbehebung | yoshi5534, Claude | als Nächstes |
| 3d | Etappe 6: `ios-port` in den UB-Branch mergen, iPad-Version mit UB | Claude | umgesetzt, unter Linux abgenommen; IPA wartet auf einen macOS-Runner |
| 3e | Etappe 6 auf dem iPad prüfen (siehe „Etappe 6: iPad“) | yoshi5534 | mit 5h |
| 3f | Etappe 7: alle Plattformen (Launcher, CI für Linux, Windows, Android, macOS auf Anfrage) | Claude | umgesetzt, unter Linux und in der CI abgenommen; macOS wartet auf einen Runner |
| 3g | Etappe 7 auf den Geräten prüfen (Windows, Android, macOS, siehe „Etappe 7“) | yoshi5534 | mit 5h |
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

Der Test der iPad-Version ohne UB läuft getrennt auf dem Branch `ios-port` weiter. `ios-port` bleibt
ohne UB; seit Etappe 6 ist es in den UB-Branch gemergt. Die iPad-Version mit UB steht unter
„Etappe 6: iPad“.

## 2. UB unter Linux ausprobieren

Die Sichtprüfung steht im [README](README.md). Sie ist jederzeit möglich.

## 3. Etappe 4: Söldner, Anheuern, Waffen, Gegenstände, Händler

Fertig ist Etappe 4, wenn alles UB-Inventar verfügbar ist, die UB-Regeln fürs Anheuern gelten und
die E-Mails und Specks Sprüche von UB laufen. Das ist erreicht. Sie hatte sechs Teile, je mit eigenem Plan (Überblick im
[Plan von 4a](../superpowers/plans/2026-12-20-unfinished-business-stage-4a.md)):

| Teil | Inhalt | Stand |
|---|---|---|
| 4a | Figurendaten (`JA25PROF.DAT`, Namen und Rollen, fest verdrahtete Figurennummern, Morris) | fertig, 99213a317, d2acab19e..75241568e und die Commits der Abnahme danach |
| 4b | Gegenstände, Waffen, Kaliber ([Plan](../superpowers/plans/2026-12-20-unfinished-business-stage-4b.md)) | fertig, ecdcd10b6..2c539c2cd und der Dokumentationscommit danach |
| 4c | Anheuern bei AIM und M.E.R.C. (einmalige Gebühr mit Ausrüstung, ohne Kaution und Vertragsende; M.E.R.C. ab Tag 1 mit Gaston und Stogie), Entlassungssperre ab Spalte 14, Biggens | fertig, 42feba4fb..38d9f79e8 und die Korrektur danach ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-4c.md)) |
| 4d | I.M.P. (Stufe 4, Calico 950, Stimme 57, Fähigkeiten statt Fragebogen, neue Reihenfolge der Seiten) | fertig, bb4ff6212, 1dc1a520b und der Dokumentationscommit danach ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-4d.md)) |
| 4e | Händler Raul (I11) und Betty (I10) | fertig, e07a47568, c514f9531 und der Dokumentationscommit danach ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-4e.md)) |
| 4f | E-Mails aus `EMAIL25.EDT` (Spielstart, I.M.P., Antworten, Erstattungen), Specks Sprüche von UB, Code GP97SL | fertig, 2f22a8595..5aab501f2 und der Dokumentationscommit danach ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-4f.md)) |

**Entscheidungen des Nutzers (20. Dezember 2026):**

- Kein Import von Söldnern aus JA2-Spielständen. Das Original braucht dafür ein eigenes
  Windows-Programm. Tex ist also im Spiel, John Kulba fehlt, wie im Original ohne Import.
- Zahlen und Preise von Söldnern, Waffen und Händlern kommen 1:1 aus UB, **außer dem Startgeld**,
  das wie im Fork bleibt.
- Die E-Mails von UB kommen schon in Etappe 4 (Teil 4f), nicht erst mit den Gesprächen in Etappe 5.
- Die Entlassungssperre ab Spalte 14 kommt mit den Regeln fürs Anheuern in 4c.

Was für Etappe 5 bleibt, steht gesammelt unter „Etappe 5“ unten.

4b kam vor den Aufgaben 2 bis 4 von 4a, weil ein neues UB-Spiel mit den UB-Figurendaten an
unbekannten Gegenständen scheiterte. Was in 4a und 4b entschieden wurde und welche Grenzen
bleiben, steht in [progress.md](progress.md) unter „Etappe 4a“, „Etappe 4b“ und „Etappe 4c“.
Spielstände der Etappen 1 bis 3 laden seit 4a nicht mehr, die von 4a und 4b seit 4c nicht mehr, die
von 4c bis 4e seit 4f nicht mehr (Zustand 10, Mod 0.10.0).

Als Nächstes: Durchspielen (5h) und die Prüfung auf dem iPad (siehe „Etappe 5“ und „Etappe 6: iPad“
unten).

Offene Punkte aus 4f:

- **Sichtprüfung** (siehe [README](README.md)): Posteingang beim Spielstart, der Code GP97SL aus der
  Mail, Specks Sprüche mit Ton (Begrüßung, Anheuern, zu wenig Geld), die Erstattungen mit Namen.
  Die Selbsttests laufen ohne Ton, ob Ton und Text zusammenpassen, prüft nur der Mensch.
- **Specks Begrüßung** nur beim ersten Besuch nach dem Öffnen des Laptops, wie in JA2.
- **Finanzen:** Die Erstattung steht weiter als Anheuerung mit positivem Betrag im Konto, wie im Original.
- **Test `hiring`** hatte etwa 53 Sekunden. Specks Teil ist seit 5g der eigene Test `hiring-speck`
  (erledigt in 5g).
- **Kleinigkeiten aus den Reviews:** Die Einführung von I.M.P. hängt noch an
  `CanCreateAnotherIMPCharacter`; im Test von 4f ist die Antwort für Meltdown (Anfang 176) nur über die
  gezeigten Einträge geprüft, nicht über die Darstellung im Bildschirm.

Offene Punkte aus 4d:

- **Sichtprüfung** der I.M.P.-Seiten (siehe [README](README.md)): Reihenfolge Porträt, Stimme,
  Fähigkeiten, Eigenschaften, passen die Hinweistexte, spielt die Probe der Stimme 4.
- **Mails von I.M.P.** (erledigt in 4f): Die Ergebnis-Mail ist mit UB aus, die Einführung kommt mit
  dem Code GP97SL.
- **Selbsttest `imp`:** Er prüft keine Zurückwege (Abbrechen auf der letzten Seite, Porträt und
  Stimme erneut öffnen) und setzt Code und Geschlecht direkt.
- **API:** `UB::PlaysOldBattleSound` nimmt anders als `SaysUnderHeavyFire` kein Kampagnenflag, der
  Aufrufer prüft `UB::IsActive()`. Eine Linie wäre klarer.

Offene Punkte aus 4c:

- **Sichtprüfung** der Seiten von A.I.M. und M.E.R.C. und des Entlassens (siehe
  [README](README.md)): Passen „Einmalig“ und „Mit Ausrüstung“ in ihre Knöpfe und „Einmalig:“ in
  die Akten von M.E.R.C., wie sieht die leere Stelle des Kontos auf der Startseite aus, ist die
  Meldung der Entlassungssperre ganz zu lesen.
- **Specks Sprüche und die Mails zur Erstattung** (erledigt in 4f).
- **Etappe 5:** die Gaben nach der Laptop-Quest (Messer, Feldflasche, Uhr; erledigt in 5c), der Spruch eines
  Söldners, der ab Spalte 14 nicht geht (erledigt in 5e), Biggens' einmalige Zahlung über sein
  Gespräch (erledigt in 5d).

Offene Punkte aus 4e (Händler), für Etappe 5:

- **`RestockUBDealersInstantly`** (erledigt in 5c) braucht einen Aufrufer in `HandleBloodCatDeaths`. Das Abhaken der
  Quests fehlt ebenfalls (erledigt in 5b und 5c): 24 `QUEST_FIX_LAPTOP` (endet im Original beim Kauf von Bettys Laptop-Sender,
  `ShopKeeper Interface.c:4046, 8044`), 25 `QUEST_GET_RID_BLOODCATS_AT_BETTYS` (in `HandleBloodCatDeaths`)
  und 26 (Rauls Muskete, Start und Ende im Handelsbildschirm).
- **Laptop-Sender** (erledigt in 5b und 5c): Bis dahin ist der Kauf bei Betty ein gewöhnlicher Gegenstand, `QUEST_FIX_LAPTOP`
  endet nie, und Betty hat jeden Tag einen neuen Sender (kein Exploit: Kauf ×1,25, Rückkauf ×0,75). Bettys Ware nach der Blutkatzen-Quest erscheint erst dann.
- **Handelsbildschirm** (erledigt in 5c): Preis der Tex-Videos, halber Preis der Barrett nach der Muskete, Sprüche und
  Fakten von Raul und Betty (auch „Bestand verändert“), Rauls Sprengfallen und Selbstmord.
- **Quest 25** teilt die Nummer mit JA2s `QUEST_KILL_DEIDRANNA` (Lua-Namen), beim Trennen der Quests
  klären.
- **Spielstände von vor 4e:** Betty hat dort keine Tex-Videos. Sie laden seit 4f ohnehin nicht mehr.

Offene Punkte aus 4a und 4b:

- **Tileset 1** (erledigt in 5g): Die Karten I13-1 und J13-1 benutzen das JA2-Tileset 1. Für
  fehlende Bilder nimmt der Fork mit UB jetzt wie das Original Tileset 0 (Sichtprüfung in 5h).
- **VAL** (in 5g weggelassen, PATCH060): Dass sie leise ist, fehlt unter den Vorteilen in der
  Beschreibung. Der Text steht im Original im Programm, der Fork bräuchte einen neuen Text in allen
  Sprachen.
- **Editor** (bleibt, Editor und eigene Karten gehören nicht zu UB): Eine Kreatur, die man mit UB im
  Editor setzt, bekommt UB-Waffen (Nummern 43 bis 48 und 57).
- **Kleines Porträt von Maria:** UB streicht es, die Mod behält es (harmlos, Maria fehlt in UB).
- **`firstbattle` mit UB** (bleibt offen, Stand unter „Offene Punkte aus 5g“) scheitert selten an
  „time passes at normal speed“ bei der Landung, zweimal gesehen. Rate siehe [progress.md](progress.md). Scheitert er wieder, nennt die Meldung den Zustand
  der Pause, und das Spielprotokoll bleibt im Ordner `selftest-tmp` des Builds. Damit den Grund
  suchen, ohne den Test zu wiederholen.
- **Anwerben** (erledigt in 5d): Die UB-Regeln in `RecruitRPC` (Tex getarnt, Spruch, Aktion 309). Den Vertragsbeginn setzt seit 4c jedes Anwerben.
- **Gesprächsaktionen** von JA2 mit JA2-Figuren und die UB-Aktionen 301 bis 310 (erledigt: 5a bis
  5d; in 5g geprüft, dass die Skripte von UB keine Aktion von JA2 mit JA2-Figuren benutzen).
- **Gesicht von Jerry** (erledigt in 5b): Das Original lädt Jerry (76) mit den Gesichtern für
  Gespräche ohne Figur vor. Der Fork lädt solche Gesichter bei Bedarf (`GetExternalNPCFace`), Jerrys
  Gespräch auf der Karte benutzt das.
- **Spruchtabellen ab Profil 75:** `QArray.cc` prüft die Profilnummer nicht gegen die Größe der
  Tabellen, wie im Original. Nur ändern, falls je eine Figur ab 75 dorthin gelangt.
- **Faustschläge** (bleibt, eine Änderung träfe JA2): Die Sicherheitsprüfung lässt im Fork auch
  leere Hände zu (`IC_NONE`), das Original nicht. Eine ältere Abweichung des Forks, auch ohne UB.

Vor dem Push:

- **iOS-Build in der CI** (Stand nach Etappe 6, siehe „Etappe 6: iPad“): Noch kein Lauf mit Runner.
  GitHub hat seit dem 23. Dezember 2026 keine macOS-Runner frei (zwei Läufe von Hand am
  24. Dezember, mit `macos-15-intel` und `macos-15`, wurden nach 15 Minuten nicht angenommen). Die
  IPA des UB-Branchs entsteht, wenn der Workflow von Hand gestartet wird und ein Runner frei ist. Dann prüfen, dass
  pl_mpeg und `MpegVideo` mit clang ohne Fehler übersetzen (hier ist nur gcc geprüft) und dass die
  IPA den Ordner `mods` mit `unfinished-business` enthält.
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
- Laptop, Abschiedszitate, Morris' Zitate und die Texte der Notiz aus UB (erledigt: Morris und die
  Notiz in 5e, Abschied und Laptop in 5f). Die Profildaten von Morris kommen seit 4a aus
  `JA25PROF.DAT`.
- Kein Selbsttest für die Sprengung des Ventilators, während Söldner in K14-1 stehen. Dafür braucht
  es einen auf zwei Sektoren geteilten Trupp.
- Sichtprüfung des angehaltenen Ventilators (Untertyp 7) und der Zeichenreihenfolge (in 5g
  weggelassen, PATCH025/041 bis 044; in 5h ansehen), siehe [progress.md](progress.md).
- Detail-Platzierungen in zurückeroberten Sektoren (erledigt in 5g, 8911d55d9).
- Pausensperre auf der Kartenansicht, einmal nach Söldner-Zitaten in einem Selbsttest gesehen
  (erledigt in 5g: jede Frist schreibt jetzt Sperre und Grund ins Spielprotokoll).
- `attack-l15-2` stellt den Sektorwechsel nur mit dem Merker `gfTacticalTraversal` nach.
- In `ApproachOf` (`UB_StrategicAI.cc`) fehlte ein Kommentar, dass der Rückfall nie erreicht wird
  (erledigt in 5g).
- Die Hilfsfunktionen der Selbsttests (Betreten, Laden, Speichern, Gegner töten) standen doppelt in
  mehreren Dateien (erledigt in 5g: `SelfTest_Helpers`). `SelfTest_Attacks.cc`, `SelfTest_Complex.cc`,
  `SelfTest_UndergroundAttacks.cc` und `SelfTest_Ending.cc` sind groß geworden (bleibt).
- Kleinigkeiten aus den Reviews von 3c: `missileswitch` ließ 500 ms Spielraum für die Zeit
  zwischen Schalter und Prüfung (erledigt in 5g: Messung auf der Spieluhr). Ein Söldner mit
  Profil lädt beim Entstehen jedes Mal den Zustand der Hauptquest.

## Etappe 5: Gespräche, Begleiter, Nebenquests

Fertig ist Etappe 5, wenn die Ziele des Entwurfs erfüllt sind und der Nutzer die Kampagne unter
Linux durchgespielt hat. Sie hat acht Teile, je mit eigenem Plan (Überblick im
[Plan von 5a](../superpowers/plans/2026-12-21-unfinished-business-stage-5a.md)):

| Teil | Inhalt | Stand |
|---|---|---|
| 5a | Grundlagen für Dialoge: Kennzeichen 400-431 in den Skripten, NPC-Aktionen 301-310 (304 und 310 fertig), verzögerte Söldnerzitate, lesbare Spielstände ab Zustand 11 | fertig, ebf9bb154..bfb3f963a, der Commit für die Spielstände und der Dokumentationscommit danach |
| 5b | Absturzszene in H7, Jerry, kaputter Laptop, später angeheuerte Söldner ohne Hubschrauber | fertig, bdab55347..d3f4be06c, der Commit für spätere Söldner und Spielstände und der Dokumentationscommit danach ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-5b.md)) |
| 5c | Betty, Raul, Quests 24 bis 26, Quest-Mails, Geschenke von A.I.M. und M.E.R.C. | fertig, 9871667a3..8276b0f3b und der Commit für Spielstände und Dokumentation danach ([Plan](../superpowers/plans/2026-12-22-unfinished-business-stage-5c.md)) |
| 5d | Manuel, Biggens (Bomben, Bezahlung), Tex | fertig, 6e51b7057..6cf79d22c und der Commit für Spielstände und Dokumentation danach ([Plan](../superpowers/plans/2026-12-22-unfinished-business-stage-5d.md)) |
| 5e | Söldner-Zitate und Hinweise (Ventilator, Tor, Tür, Notiz), Morris | fertig, 5b7fc4cb3..617013243 und der Commit für Spielstände und Dokumentation danach ([Plan](../superpowers/plans/2026-12-23-unfinished-business-stage-5e.md)) |
| 5f | Abschiedszitate und Laptop am Ende, Abspann ohne Laptop (`NOLAPTOP.EDT`) | fertig, a0124d4d6..d4097a384 und der Dokumentationscommit danach ([Plan](../superpowers/plans/2026-12-23-unfinished-business-stage-5f.md)) |
| 5g | Restliche Einträge der Priorität 2, stabile Selbsttests | fertig, e3d493094..76b4c99fc und der Dokumentationscommit danach ([Plan](../superpowers/plans/2026-12-24-unfinished-business-stage-5g.md)) |
| 5h | Durchspielen durch den Nutzer, Fehlerbehebung | als Nächstes |

**Entscheidungen des Nutzers (21. Dezember 2026):**

- Die Absturzszene mit Jerry und dem kaputten Laptop kommt **wie ausgeliefert**, also wie in den
  UB-Daten angelegt, nicht wie im veröffentlichten Quelltext abgeschaltet.
- Der Abschied am Ende kommt **vollständig**: Abschiedssprüche der Söldner und der Laptop mit Enricos
  Mail nach dem Raketenvideo.
- **Offensichtliche Fehler des Originals werden behoben** und in [progress.md](progress.md)
  dokumentiert (die von 5a stehen dort unter „Etappe 5a“).
- **Alle Teile 5a bis 5g** werden fertig, bevor der Nutzer durchspielt.

**Spielstände:** Ab 5a (Zustand 11, Mod 0.11.0) bleiben Spielstände in allen späteren Teilen lesbar.
Ältere lehnt das Spiel weiter ab. Jeder spätere Teil, der die Version erhöht, bringt einen Schritt
der Migration mit, und neue Schlüssel unter `ub.` haben Standardwerte. Die Regeln stehen in
[progress.md](progress.md) unter „Etappe 5a“.

**Etappe 5 ist umgesetzt (5a bis 5g).** Jede Zeile der Patch-Tabelle in [progress.md](progress.md)
ist erledigt oder mit Grund weggelassen. Als Nächstes spielt der Nutzer die Kampagne unter Linux
durch (5h), Fehler daraus behebt Claude. Etappe 6 ist inzwischen umgesetzt: `ios-port` ist in den
UB-Branch gemergt (Entscheidung des Nutzers vom 22. Dezember 2026), damit der UB-Branch die
iPad-Version mit JA2 und UB baut, siehe „Etappe 6: iPad“. `ios-port` selbst bleibt frei von UB.

**Fragen an den Nutzer:**

- **Zeile 0 des JA2-Abspanns** (aus 5f, siehe unten): beheben oder lassen?
- **Pull Request für `MakeCivHostile`:** Der Fehler von JA2, den 5g behebt (7585df63a, in `ios-port`
  als a03db7fab), ist im Original-Projekt noch offen (entstanden in 47c9cb927). Er wäre ein Kandidat
  für einen Pull Request. Der Nutzer: „nicht jetzt“ (24. Dezember 2026); die Frage bleibt.
- Die Fragen aus Etappe 6 stehen unter „Etappe 6: iPad“.

Offene Punkte aus 5g:

- **Sichtprüfung in 5h** (siehe [README](README.md)):
  - der Ton des Ventilators in J13 und J14-1, beim Anhalten, Wiederanlaufen und Sprengen
  - die Zivilisten ohne Kinder und ihre Zitate in I9, I10 und I11, ein Steinwurf feindlicher Bürger
    von I10 oder I11 (nur Zivilisten mit dem Körper eines Soldaten werfen, zufällige Zivilisten von
    UB nie)
  - die Gegenstände auf dem Boden in I13-1 und J13-1
  - das Hauptmenü, das Symbol des Kraftwerks, die Ladebilder der Treppen, Enricos Akte
  - der Abgang ohne Fenster
  - **das Zeichnen der Söldner am Ventilator:** PATCH025 und 041 bis 044 sind weggelassen; stört
    es, wird es eine eigene Etappe.
- **`firstbattle` mit UB bleibt offen:** Seit dad206be1 bestand er 84 Läufe in Folge, der Grund der
  früheren seltenen Fehlschläge ist nicht erklärt (progress.md, „Etappe 5g“). Kommt er wieder, steht
  der Zustand im Spielprotokoll (`selftest-tmp` des Builds): Pause, Sperre mit Grund, Kampf,
  Vor-Kampf-Fenster und alle Gegnergruppen.
- **`EmptyDialogueQueue()` in den Selbsttests:** sieben Stellen, älter als 5g und gegen die Regel der
  Selbsttests (`BloodcatsBetty.cc` zweimal, `SelfTest.cc` zweimal, `LaptopQuest.cc`,
  `PowerPlant.cc`, `Tex.cc`). Durch `QuietFaces()` mit Frist auf der Spieluhr ersetzen; jede Stelle
  braucht eigene Läufe.
- **Bildbudgets:** `attack-edge`, `attack-saveload` und `complex` brauchen mit UB 80 bis 86 % ihrer
  Bilder. Ob die Budgets besser in Echtzeit gemessen würden, ist offen.
- **Etappe 6 (iOS)** (erledigt in 6): Das Hauptmenü von UB ist ein Bild von 640×480, zentriert über
  `STD_SCREEN_X/Y`. `ios-port` ordnet das Hauptmenü nicht eigens an; das iPad läuft mit der Auflösung
  aus `ja2.json` (Standard 640×480) im Vollbild, das Bild füllt sie wie das von JA2.
- **Bleiben mit Grund** (Entscheidung 15 des Plans):
  - **Kreaturen im Editor** bekommen mit UB UB-Waffen: Editor und eigene Karten gehören nicht zu UB,
    Kreaturen gibt es in UB nicht.
  - **Faustschläge mit `IC_NONE`:** Der Fork braucht es, weil `NOTHING` bei ihm `IC_NONE` ist; eine
    Änderung träfe JA2.
  - **Spruch ohne Gesicht** im Motor von JA2: UB ruft das nicht mehr auf, in JA2 nie gesehen.
- **Kleinigkeiten:** Den Weg hinauf nach K15-1, K15-2 und L15-2 geht kein Selbsttest, nur `world`
  und die Unit-Tests. Ob es in UB eine Gruppe Hicks gibt (Zitat bei Nacht), ist nicht geprüft.

Stand der älteren offenen Punkte nach 5g: Die Punkte, die 5g erledigt hat, tragen unten „erledigt in
5g“. Die Sichtprüfungen der Listen unten gehören zum Durchspielen (5h). Alle übrigen Punkte bleiben
mit dem Grund, der bei ihnen steht.

Offene Punkte aus 5f:

- **Frage an den Nutzer: Zeile 0 des JA2-Abspanns.** Der Fork überspringt in JA2 die erste Zeile von
  `credits.edt`, die Steuerzeile mit Farben, Abständen, Tempo und dem ersten Abschnitt. Mit UB liest
  der Abspann sie seit 5f wie das Original. Für JA2 zu beheben würde das Tempo und die Abstände des
  JA2-Abspanns sichtbar ändern (vermutlich so, wie Sir-Tech ihn gemeint hat). Beheben (eigener
  Commit, auch für `ios-port`) oder lassen?
- **Sichtprüfung** (siehe [README](README.md)): Ton und Untertitel der Abschiede, Gesichter beim
  Sprechen (auch der Söldner in anderen Sektoren), der Laptop mit Enricos Mail, der Text aus
  `NOLAPTOP.EDT`, Tempo, Farben und Abstände und der Wechsel zum gewöhnlichen Abspann, ESC und Tippen.
  Die Selbsttests laufen ohne Bild und Ton.
- **`hiring` mit UB** (erledigt in 5g) lief ab und zu in die Frist. Grund war ein Fehler des
  Tests, kein Fehler des Spiels: Die Phase der Ankunft ließ nur alle 30 Bilder eine Stunde vergehen
  (progress.md, „Etappe 5g“). Specks Besuche sind jetzt der Test `hiring-speck`.
- **Abspann:** Kommen ein Tippen und ESC (oder zwei ESC) im selben Bild während `NOLAPTOP.EDT`, endet
  der Abspann ganz (wie zwei ESC im Original). Ein Tippen auf ein Gesicht im Abspann prüft kein Test
  (nur die Priorität der Mausbereiche).
- **Ohne `nolaptop.edt`** kommt der gewöhnliche Abspann; das prüft kein Selbsttest, nur von Hand.
- **`IsEndingUnderway()`** bleibt nach dem Abspann bis zum nächsten neuen oder geladenen Spiel wahr
  (Zustand `ub.quest.ending`), im Hauptmenü ohne Folgen.
- **Touch am Ende:** Ein Tippen auf das Gesicht beendet einen Abschied erst nach 500 ms (wie mit der
  Maus und im Original); LEERTASTE und ESC tun während der Abschiede nichts.
- **Indirekte Touch-Geräte** (etwa ein Trackpad unter macOS) schicken SDL-Fingerereignisse mit einer
  eigenen touchID und zählen im ganzen Fork als Tippen, nicht nur im Abspann. Falls das stört, in
  `Input.cc` Geräte überspringen, deren `SDL_GetTouchDeviceType` nicht DIRECT ist (Frage für den
  ganzen Fork, nicht für UB).

Offene Punkte aus 5e:

- **Sichtprüfung** (siehe [README](README.md)): Ton und Untertitel der Zitate, der Alarm in J13,
  Morris' Gespräch, die vorgelesene Notiz, das Fenster „jemand im Sektor“ nur bei Manuel.
- **Spruch ohne Gesicht** (Motor von JA2, bleibt): Ein Spruch für einen Söldner ohne Gesicht sperrt die
  Pause, `ExecuteCharacterDialogue` gibt sie dann nicht frei. Mit UB ruft das niemand mehr auf, in JA2
  nie gesehen.
- **flashitems** muss der letzte Test bleiben, falls Selbsttests je in einem Prozess hintereinander
  laufen.
- **Neue Waffe beim Anheuern im Laptop:** Ein so angeheuerter Söldner kommentiert eine neue Waffe
  seiner Ausrüstung nie (sie zählt als kommentiert, wie im Original).
- **Morris:** Verlässt der Trupp L15-3 nach dem Gruß, bevor die Söldner antworten (etwa ein Bild),
  wird sein feindlicher Eintrag 2 nicht ausgelöst.
- **Handelsschutz ohne UB:** Für `EnterShopKeeperInterfaceScreen()` während einer Warnung gibt es keinen
  Selbsttest mit reinem JA2 (`trade-before-battle` braucht den Angriff von UB um 7:10).
- **Migration:** Neue Waffen in Sektoren des Spielers und Rauls verkaufte Barrett zählen in alten
  Spielständen nicht als kommentiert, nur die im Gepäck des Teams.

Offene Punkte aus 5d:

- **Sichtprüfung** (siehe [README](README.md)): Tex' Spülung und Gang zu Betty, sein getarntes
  Gesicht, Biggens' Frage und das Fenster „zu wenig Geld“ auf Deutsch und Englisch, die Explosion und
  der eingestürzte Eingang in I13 und I13-1, Manuel in H10 oder I9.
- **5e** (erledigt): PATCH194 (c5401c2b, neue Söldnerzitate). Jerry verlässt H7 beim Verlassen,
  „Jemand ist noch im Sektor“ gilt nur noch in Manuels Sektor.
- **Biggens' Eintrag 15 in Spielständen von 5a bis 5c:** Die Bomben gingen nie hoch, die Ausgänge in
  I13 bleiben gesperrt, solange Biggens nicht im Team ist (progress.md, „Etappe 5d“, Grenzen). Falls
  ein Spieler das trifft: nicht beim nächsten Betreten nachholen, eine nachgeholte Sprengung träfe
  einen Trupp, der aus I13-1 heraufkommt. Es fehlen nur Schutt und der Ausgang nach oben (progress.md).
- **Biggens' Gebühr:** Der Weg über Eintrag 12 nach 9 und Aktion 211 mit UB hat keinen Selbsttest.
- **Handeln vor einem Gefecht** (Schutz seit 5d, progress.md unter „Fehler von JA2, hier behoben“):
  Ein Gang zu einer Figur, der während der Warnung endet, ist seit 5e geprüft (erledigt, 90a20c472);
  die Bedingung `fDisableMapInterfaceDueToBattle` kann hängen bleiben, wenn die Warnung wegfällt
  (Fehler von JA2).
- **Laden mitten im Absprung des Hubschraubers** (JA2): Ein Spielstand, der mit Strg+L geladen wird,
  während der Hubschrauber von JA2 noch Söldner absetzt, könnte auf einen veralteten `gpHeli`
  treffen (in `recruit` beim Verlassen des Sektors gesehen, im Spiel nicht geprüft, Fehler von JA2).

Offene Punkte aus 5c:

- **Sichtprüfung** (siehe [README](README.md)): Absender „Miguel Cordona“ in Liste, Kopf und
  Sortierung, Enricos „Verstanden“, Specks zweite Begrüßung, Bettys Blutkatzen, Rauls Muskete und
  seine Explosion.
- **5d** (erledigt): Texs Vorstellung bei Betty (Sprüche 35 bis 37) gehört zu Tex. Berichtigt: Es
  sind Einträge ihres Skripts, kein Handelsbildschirm.
- **Tex und die Blutkatzen** (erledigt in 5d): `bloodcats-betty` wirbt Tex an und prüft, dass er den
  Spruch über die toten Katzen nicht sagt.
- **Quest-Nummer 25** teilt sich weiter `QUEST_GET_RID_BLOODCATS_AT_BETTYS` und JA2s
  `QUEST_KILL_DEIDRANNA`. Mit UB liest nichts die JA2-Quest, ihr Ende ist harmlos (Test
  `bloodcats-betty`). Trennen erst, wenn Lua oder C++ die Quest von JA2 abfragt.
- **Granate von Raul:** Dass Raul selbst der Werfer ist, prüft kein Test, nur der Code.
- **Raul überlebt die Granate:** Dass er später ohne Beute und ohne Fallen stirbt, prüft kein Test, nur der Code.

Offene Punkte aus 5b:

- **Sichtprüfung des Spielbeginns** (siehe [README](README.md)): Jerry auf der Karte, Video,
  Absturz, Aufstehen, Jerry wacht auf, Antenne, kaputter Laptop, Bettys Sender. Dabei den deutschen
  Wortlaut der drei eigenen Fenster prüfen (Antenne, Sender, alle tot).
- **5c** (erledigt): Die Folgen von Quest 24 hängen an `UB::OnLaptopFixed`, der Schritt auf
  Zustand 13 holt sie für Spielstände mit repariertem Laptop nach.
- **Alle tot:** Die Meldung ist nur mit Lebenspunkten 0 und dem Aufruf der Prüfung getestet, nicht
  über einen echten verlorenen Kampf.
- **Sender am Boden:** Die Migration zählt nur einen Sender, den ein Söldner trägt.

Offene Punkte aus 5a:

- **5b** (erledigt): `DQ_JERRY_BROKE_TRANSMITTER` ist eingeplant, „Brr, ist das kalt“ ist im Test
  `crashscene` geprüft.
- **Verzögerungen:** `DQ_SHOW_RADIO_LOCATOR` und `DQ_FADE_OUT_TO_END_GAME_CINEMATIC` schreiben nur ins
  Protokoll, weil 3c beides ohne dieses Ereignis tut. In 5e beantwortet: Die 3 Sekunden des Zeigers
  hat `UB::OnMorrisNoteRead` aus 3c schon. In 5f beantwortet: Beide 2-s-Wartezeiten des Endes
  laufen auf der Spieluhr (`UB::ENDING_DELAY_MS`, `UB::GOODBYES_DELAY_MS`), beide Ereignisse werden
  nie eingeplant (progress.md, „Etappe 5f“, Entscheidung 1).
- **5d bis 5f** (erledigt) benutzen die Hilfsfunktionen in `UB_Mercs.h` für die neuen Söldner, statt die Listen
  neu zu bauen.
- **Kennzeichen 413** bleibt gesetzt, bis ein passender Söldner im Sektor ist (Korrektur eines Fehlers
  des Originals).
- **Raul** (erledigt in 5c): Nach Aktion 306 (`ub.raul.blown_up`) kommt beim Verlassen kein Spruch über ihn.
- **Migrationsschritte für Einrichtungen außerhalb von `ub.*`** (Regel 2 in progress.md): Ein
  Spielstand von 5a ist schon gelandet und hat einen funktionierenden Laptop. Jeder Teil, der so etwas
  beim neuen Spiel oder an einem einmaligen Auslöser einrichtet, braucht einen Schritt, der aus dem
  geladenen Spiel entscheidet:
  - **5b** (erledigt): Quest 24 (Laptop reparieren) und der Zustand von Laptop und Absturz für
    Spielstände nach der Landung, Jerrys Platz für Spielstände davor.
  - **5c** (erledigt): die Folgen von Quest 24 und Fakt 420 für Bettys tote Blutkatzen.
  - **5d** (erledigt): Tex' Sektor im Profil und Manuels Platz beim ersten Betreten von H10 oder
    I9, Bettys Eintrag 11 ohne Tex, Fakt 421 für einen schon angeworbenen Biggens (Zustand 14).
  - **5e** (erledigt): Jerrys Platz in H7, die Merker der Zitate für Orte, die der Spielstand hinter
    sich hat, Morris' Gruß und die neuen Waffen im Gepäck (Zustand 15).
  - **5f:** kein Schritt nötig, alles Neue des Endes ist flüchtig und ab dem Schalter lässt sich
    nicht speichern (Zustand bleibt 15).
  - **5g:** kein Schritt nötig, Ton, Platzierungen und Regeln ergeben sich bei jedem Laden neu
    (Zustand bleibt 15).

### Gesammelte Punkte

Alles, was in Etappe 4 für Etappe 5 liegen blieb (Teil in Klammern, wo schon zugeordnet):

**Figuren und Gespräche**

- **Anwerben** (erledigt in 5d): Biggens und Tex, die UB-Regeln in `RecruitRPC` (Tex getarnt,
  Sprüche, Aktion 309), Biggens' einmalige Zahlung über sein Gespräch und seine Bomben. John Kulba
  entfällt (kein Import).
- **Raul** (erledigt in 5c): Sprengfallen und Selbstmord, seine Sprüche und der Fakt „Bestand seit
  dem letzten Besuch verändert“. **Betty** (erledigt in 5c): Sprüche, Texs Vorstellung seit 5d.
- **Gesprächsaktionen** von JA2 mit JA2-Figuren und die UB-Aktionen 301 bis 310 (Verteiler, 304
  und 310 seit 5a, die übrigen in 5b bis 5d); Spruchtabellen ab
  Profil 75 (`QArray.cc` prüft die Größe nicht; nur ändern, falls je eine Figur ab 75 dorthin gelangt).
- **Maria:** UB streicht ihr kleines Porträt, die Mod behält es (harmlos).
- Morris' Zitate und die H8-Warnung (erledigt in 5e; John Kulba entfällt, kein Import).
- **Abgang von Söldnern** (PATCH154, erledigt in 5g): Mit UB kommt beim Abgang kein Fenster, die
  Ausrüstung bleibt im Sektor. Die Fragen nach Omerta und Drassen kommen ohnehin nie, die Meldung für
  Söldner ohne Profil bleibt (jeder UB-Söldner hat eins).
- **Fakt 423** (erledigt in 5d): Biggens im Trupp, wenn der Ventilator anhält.

**Quests und Händler**

- Erledigt in 5c: **Quest 24** `QUEST_FIX_LAPTOP` (seit 5b: Start beim Absturz, Ende beim Kauf von
  Bettys Sender; die Folgen seit 5c), **25**
  `QUEST_GET_RID_BLOODCATS_AT_BETTYS` (in `HandleBloodCatDeaths`, dazu `RestockUBDealersInstantly`) und
  **26** (Rauls Muskete, Start und Ende im Handelsbildschirm). Die Quest-Nummer 25 teilt sich der
  Fork mit JA2s `QUEST_KILL_DEIDRANNA`: beim Trennen der Quests klären.
- **Bettys Ware nach Quests** (erledigt in 5c, Quest 24 und Fakt 420). Der **Laptop-Sender** ist seit 5b
  kein gewöhnlicher Gegenstand mehr, solange Quest 24 läuft.
- **Handelsbildschirm** (erledigt in 5c): Preis der Tex-Videos (der des Gegenstands selbst), halber Preis der Barrett
  nach der Muskete.
- **Gaben nach der Laptop-Quest** (erledigt in 5c: Messer, Feldflasche, Uhr) und die Mails dazu (drei Beförderungsmails),
  Specks zweite Einführung (88 bis 93).

**Mails zu Quests:** Pilot vermisst, „Kontakt aufnehmen“ (lässt „Verstanden“ folgen), Manuel, Miguel
(mit dem Absender „Miguel Cordona“), Miguel entschuldigt sich, „Verstanden“ und Pilot gefunden sind
seit 5c da (Konstanten in `UB_EMail.h`), die Prüfung `QUEST_FIX_LAPTOP` bei den Antworten von A.I.M.
und der Erinnerung von I.M.P. seit 5b. Die Glückwünsche des Endes (sechs Fassungen) sind seit 5f da (erledigt).

**Söldner-Zitate**

- Erledigt in 5e: Zitate für neue Waffen (PATCH168), Sektorzitate (PATCH185), die Hinweise der
  Söldner an Ventilator, Tor und Tür, der Spruch eines Söldners, der ab Spalte 14 nicht geht, Morris'
  Zitate und die vorgelesene Notiz. Das Zitat beim Anwerben (PATCH194, 59c7c187) kam in 5d,
  `DelayedMercQuote` (PATCH169) seit 5a mit Ereignis 80.
- Laptop und Abschiedszitate am Ende (erledigt in 5f).

**Reste der Priorität 2 und Technik**

- Tabelle in [progress.md](progress.md) (erledigt in 5g: keine Zeile mehr „offen“), darunter
  PATCH163 (Tarnung mit UB 3 pro Stunde), PATCH139 (Moral der KI) und PATCH160 (Zivilisten werfen
  Steine).
- **`quietweek`** (erledigt in 5g): hält die Angriffe von UB nur während der acht Tage zurück und
  prüft die Gegnergruppen jede Stunde.

**Offene technische Punkte aus Etappe 4** (kein Teil von Etappe 5, aber zu klären):

- **„Jemand ist noch im Sektor“ nach Kämpfen in H7** (erledigt in 5e): Mit UB gilt die Regel des
  Originals, nur Manuels Sektor.
- `firstbattle` mit UB scheitert selten an „time passes at normal speed“ (bleibt offen, siehe
  „Offene Punkte aus 5g“).
- **Tileset-Rückfall** für I13-1 und J13-1 (erledigt in 5g): Der Fork nimmt mit UB wie das Original
  Tileset 0.
- **Kreaturen im Editor** bekommen mit UB UB-Waffen (bleibt: Editor gehört nicht zu UB).
- **VAL:** Der Vorteil „leise“ fehlt im Beschreibungstext (in 5g weggelassen, PATCH060).
- **Faustschläge:** Die Sicherheitsprüfung lässt im Fork auch leere Hände zu, ältere Abweichung
  (bleibt, eine Änderung träfe JA2).
- **Test-Aufräumen** (erledigt in 5g): gemeinsame Hilfen in `SelfTest_Helpers`, `hiring` geteilt.

## Etappe 6: iPad

Die iPad-Version des UB-Branchs enthält JA2 und UB in einer App
([Plan](../superpowers/plans/2026-12-24-unfinished-business-stage-6.md), e5f5241e4..6ed95f5b3 und
die zwei Commits der Abnahme danach). Mit `Data-UB` neben `Data` fragt sie beim Start, welches Spiel
laufen soll; die Selbsttests prüfen die UB-eigenen Bildschirme allein per Tipp (`SELFTEST_TOUCH=1`)
und den Neustart mit Spielständen beider Spiele in einem Ordner (`restart`). Was entschieden wurde und
welche Grenzen bleiben, steht in [progress.md](progress.md) unter „Etappe 6: iPad“. Abgenommen ist
die Etappe unter Linux ohne Fenster. Auf dem iPad selbst lief sie noch nie.

**Prüfung auf dem iPad durch den Nutzer** (mit 5h; Anleitung im [README](README.md), „Auf dem iPad“):

- [ ] IPA aus dem Lauf des Workflows `iOS` auf `feature/unfinished-business` holen, signieren,
  installieren
- [ ] Start ohne `Data-UB`: keine Frage, JA2 wie bisher
- [ ] `Data-UB` mit den umgewandelten Videos (`intro/intro.mpg`, `intro/missileending.mpg`) neben
  `Data` kopieren
- [ ] erster Start mit `Data-UB`: die Frage kommt (Texte, Reihenfolge der Knöpfe), „Unfinished
  Business“ wählen
- [ ] neues Spiel bis H7 mit dem Absturzvideo, speichern, App beenden
- [ ] neu starten: keine Frage, UB startet; den Spielstand laden, weiterspielen
- [ ] Einstellungen-App: „JA2 Stracciatella“ → „Spiel“ zeigt „Unfinished Business“ (auf einem
  englischen iPad „Game“; die Texte des Eintrags in beiden Sprachen)
- [ ] die Videos ansehen und anhören (Absturz, am Ende die Raketen)
- [ ] die Bildschirme aus der Tabelle im README („Bedienung“) mit dem Finger
- [ ] dort „Jagged Alliance 2“ wählen, die App im App-Umschalter beenden, neu starten: JA2 ohne
  Frage, einen JA2-Spielstand laden; der Spielstand von UB wird abgelehnt
- [ ] dort „Beim nächsten Start fragen“ wählen, App beenden, neu starten: die Frage kommt wieder
  (einmal)
- [ ] `Data-UB` umbenennen, starten: JA2 ohne Frage; zurück umbenennen: wieder das gemerkte Spiel
- [ ] einmal mit leerem oder falschem `Data-UB` UB wählen: die zweisprachige Meldung kommt, die App
  endet (mit einem Absturzbericht, siehe unten); weil UB gemerkt ist, kommt sie bei jedem Start
  wieder, bis man in der Einstellungen-App „Jagged Alliance 2“ wählt. Das ist zugleich die erste
  Prüfung des Fehlerfensters von `ios-port` auf dem Gerät: Kommt gar kein Fenster, liegt der Fehler
  bei `ios-port`, nicht bei UB

**CI:** Der Workflow `iOS` baut die IPA nur von Hand (Actions → iOS → „Run workflow“) oder für ein Tag `ios-*`, mit ccache und Cargo-Cache; Artefakte bleiben 7 Tage. Seit dem
23. Dezember 2026 hat GitHub keine macOS-Runner frei; zwei Läufe von Hand am 24. Dezember wurden nach
15 Minuten nicht angenommen. Offen: der erste Lauf mit Runner (Exit-Code, clang für
pl_mpeg und `MpegVideo`, `mods/unfinished-business` in der IPA). Schlägt clang fehl, wird UB-Code
hier behoben, JA2-Code auf `ios-port`.

**Fragen an den Nutzer:**

- **Spielstände nach Spiel kennzeichnen?** Die Liste im Ladebildschirm zeigt die Spielstände beider
  Spiele ohne Kennzeichen. Der Ladebildschirm wählt beim Öffnen den neuesten vor, das kann einer des
  anderen Spiels sein; Laden bringt dann die Ablehnung.
- **`Ja2.set` teilen?** JA2 und UB teilen sich Optionen und Lautstärken (`Ja2.set`). Nichts davon
  stört ein Spiel; soll es so bleiben?
- **Gesicht über der Touch-Leiste** (Fehler von JA2, betrifft auch reines JA2 auf dem iPad, nicht
  behoben): Das Gesicht eines sprechenden Söldners in der Taktikansicht (`gFacePopupMouseRegion`,
  10,20 bis 109,118, höchste Priorität) liegt über dem Knopf „Load“ der Touch-Leiste (0,36 bis 36,72)
  und zum Teil über „Save“ (0,0 bis 36,36). Solange jemand spricht, fängt das Gesicht den Tipp ab (er
  kürzt den Spruch), „Load“ reagiert nicht. Beheben (zuerst auf `ios-port`, etwa die Leiste woanders
  hin oder über das Gesicht) oder lassen?
- Die älteren Fragen bleiben: **Zeile 0 des JA2-Abspanns** und der **Pull Request für
  `MakeCivHostile`** (der Nutzer: „nicht jetzt“), siehe „Etappe 5“.

**Offene Punkte aus 6:**

- **Absturzbericht bei falschem `Data-UB`:** Wählt der Spieler UB bei leerem oder falschem Ordner,
  endet die App nach der Meldung mit `std::abort`, nicht mit `EXIT_FAILURE` wie bei fehlenden
  JA2-Daten. Das ist der Weg jedes schweren Fehlers von JA2 (`TerminationHandler`), auch auf
  `ios-port`. Ein eigener Weg nur für diesen Fall hätte die Fehlerbehandlung von JA2 auf iOS
  geändert; falls der Absturzbericht stört, wäre das eine Änderung auf `ios-port`.
- **Die Startfrage lief nie wirklich** (kein Gerät, kein Fenster unter Linux): Knopfreihenfolge
  (`SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT`), Texte und der Eintrag „The player chose …“ im Protokoll (`Stracciatella/ja2.log` im Ordner der App)
  sind auf dem iPad abzunehmen.
- **Gemerkte Wahl nie gebaut** (Nachtrag vom 25. Dezember 2026, siehe progress.md, „Wahl merken“):
  `UB_Startup_ios.cc` (CoreFoundation) und `Settings.bundle` sind nur unter Linux geprüft (Unit-Tests
  der Entscheidung, Syntax gegen nachgebaute Deklarationen, plist mit Python). Offen: der Bau im
  Workflow `iOS` (Link mit CoreFoundation, `plutil -lint`), ob die Einstellungen-App den Eintrag und
  die deutschen Texte zeigt, und ob `CFPreferencesCopyAppValue` den dort gewählten Wert liest.
- **Annahmen der iPad-Anleitung:** Ordner der App „JA2 Stracciatella“ in der Dateien-App, Videos in
  `Data-UB/intro`. Ob eine Neuinstallation Einstellungen und Spielstände behält, hängt vom
  Signierwerkzeug ab.
- **Nicht per Tipp geprüft:** das Schließen des Gesprächsmenüs (der Test ruft `DeleteTalkingMenu()`),
  der Weg zu Laptop und Karte (`SetPendingNewScreen`), der Start der Reise bei kaputtem Video oder mehr
  als sechs Söldnern, dass ein Tipp auf einen Knopf einer Box nicht auf das Sichtfeld durchgeht, und
  dass Speichern und Laden der Touch-Leiste in einem neuen Spiel nach dem Ende wieder gehen (die
  Sperre endet mit `IsEndingUnderway()` beim nächsten neuen oder geladenen Spiel).
- **Hilfebildschirme nach einem Neustart** (reines JA2): Findet ein Start ein `Ja2.set` ohne „alle
  ausblenden“, zeigt jeder Bildschirm seine Hilfe beim ersten Mal wieder. Ein Tipp schließt sie.
- **`restart` dauert etwa 2¼ Minuten**, weil der Hubschrauber in JA2 mit acht Söldnern etwa 70 s
  braucht; so lange tut Speichern der Touch-Leiste nichts (reines JA2).

## Etappe 7: alle Plattformen

Ziel des Nutzers: die ganze Kampagne auf allen Plattformen spielen
([Plan](../superpowers/plans/2026-12-24-unfinished-business-stage-7.md), c60db8161..4d1a4029d, der
Merge von `ios-port` und der Commit der Abnahme). Umgesetzt und, so weit es ohne Gerät geht, geprüft.
Was entschieden wurde und welche Grenzen bleiben, steht in [progress.md](progress.md) unter
„Etappe 7: alle Plattformen“, die Anleitungen im [README](README.md) unter „Plattformen“.

| Plattform | Stand |
|---|---|
| Linux | vollständig bis auf die Bedienung des Launchers (nur `-help` geprüft); Unit-, Rust- und Selbsttests mit den Originaldaten ohne Fenster grün; Launcher mit „Game:“ und UB-Ordner |
| Windows | ZIP aus der CI (mingw64); `ja2.exe -unittests` 363/363 und `cargo test` grün unter wine; auf echtem Windows nicht gespielt, MSVC nicht gebaut |
| Android | Debug-APK aus der CI, JUnit-Tests des Launchers grün, Wahl JA2/UB im Launcher; die Oberfläche lief auf keinem Gerät |
| macOS | vorbereitet (Job `mac` mit Prüfung des Bundles), nie gelaufen: GitHub gibt dem Fork seit dem 23. Dezember 2026 keinen macOS-Runner |
| iOS | Etappe 6 fertig, nie auf einem Gerät; die IPA wartet auf denselben Runner |

**Entscheidungen des Nutzers vom 24. Dezember 2026:** kein lokales mingw-w64 und wine (Windows nur in
der CI); auf Android genügt die Wahl im Launcher, das Spiel fragt dort nicht; kein Umwandler der
Videos für Windows (WSL, Git Bash oder ein anderer Rechner); kein signiertes Release-APK, die CI baut
ein Debug-APK.

**JA2-Fehler aus Etappe 7, auf `ios-port` übertragen** (ohne UB-Bezug, danach `ios-port` in den
UB-Branch gemergt): VFS-Tests unter Windows (5281f7585, eef8e13be), der Android-Launcher behält beim
Speichern Schlüssel von `ja2.json`, die er nicht kennt, liest sie wieder und zeigt Fehler des Spiels
in einem Dialog (88523f154, 46bff8cca), und er liest `ja2.json` mit Kommentaren (77066136c).

**Prüfung durch den Nutzer** (mit dem Durchspielen in 5h, etwa fünf Stunden):

- [ ] **Linux:** Launcher bedienen: Reiter „Play“ mit „Game:“, Reiter „Data“ mit dem UB-Ordner,
  Wechsel JA2 ↔ UB bei weiteren Mods (die Liste im Reiter „Mods“ folgt, die Reihenfolge bleibt),
  Warnung „Continue“/„Stop“ ohne UB-Ordner oder ohne `MAPS.SLF`, Dateiauswahl des UB-Ordners
- [ ] **Windows:** Prüfliste im README am Ende von „Unter Windows“ (ZIP, Launcher, Warnung, neues
  Spiel bis H7 mit Video, Speichern und Laden, zurück zu JA2)
- [ ] **Android:** Prüfliste im README am Ende von „Auf Android“ (`adb install`, Abschnitt
  „Unfinished Business“ ohne und mit `Data-UB`, „Use Data-UB“, Warnung, neues Spiel bis H7, Touch-Leiste,
  JA2-Spielstand)
- [ ] **macOS** (sobald ein Runner frei ist): UB CI von Hand mit „Build macOS too“ starten; dann die
  Prüfliste im README am Ende von „Unter macOS“
- [ ] **iPad** (sobald ein Runner frei ist): die Liste unter „Etappe 6: iPad“ oben

**macOS und iOS wiederholen, wenn Runner frei sind.** Der Nutzer wartet den Januar ab; kein Lauf
startet von selbst neu. Dann: `gh workflow run ub-ci.yml --ref feature/unfinished-business -f
macos=true -f mac_runner=macos-15` und den Workflow `iOS` von Hand. Zu prüfen: der Exit-Code (nicht
nur „completed“), dass „Check bundle“ durchläuft (Pfad `Contents/Resources`, Name des `.dmg`, Bash 3.2
mit `check-package.sh`), seine Warnungen (Startskript ohne Ausführrecht, Bibliotheken außerhalb der
App wie FLTK aus Homebrew), der Bau mit Apple-clang (pl_mpeg, `MpegVideo`), `mods/unfinished-business`
in der IPA. Schlägt Apple-clang fehl, wird UB-Code hier behoben, JA2-Code auf `ios-port`. Läuft nach
15 Minuten kein Runner, den Lauf mit `gh run cancel` abbrechen.

**Fragen an den Nutzer** (neu aus Etappe 7, keine davon blockiert):

- **Android-Launcher ohne UB:** Der Abschnitt „Unfinished Business“ (UB-Ordner) erscheint, sobald ein
  Spielordner gesetzt ist, auch für reines JA2 (Abweichung vom Plan, Entscheidung 6). Soll er nur mit
  gefundenen UB-Daten oder gesetzter Mod erscheinen? Ein UB-Ordner außerhalb des Spielordners wäre dann
  nicht mehr wählbar.
- **Push während eines macOS-Laufs:** Ein Push auf den Branch bricht einen laufenden, von Hand gestarteten
  UB-CI-Lauf nicht mehr ab (eigene Gruppe pro Anlass).

- **`rust-version = "1.85.1"` in den `Cargo.toml`?** Clippy neuerer Rust-Versionen schlägt dann keine
  let-chains mehr vor, die 1.85.1 der CI nicht kann. Eine JA2-Änderung, also zuerst `ios-port` (oder
  Upstream).
- **Launcher-Build mit `LOCAL_FLTK_LIB` reparieren?** Er linkt mit neuer CMake erst mit zusätzlichen
  X11-Bibliotheken (siehe progress.md, „Desktop-Launcher“). Auch eine JA2-Änderung für `ios-port`.

Die älteren Fragen bleiben offen: **Wahl JA2/UB auf dem iPad merken?**, **Spielstände nach Spiel
kennzeichnen?**, **`Ja2.set` teilen?**, **Gesicht über dem Knopf „Load“ der Touch-Leiste** (siehe
„Etappe 6: iPad“), **Zeile 0 des JA2-Abspanns** und der **Pull Request für `MakeCivHostile`** (der
Nutzer: „nicht jetzt“, siehe „Etappe 5“).

**Offene Punkte aus 7:**

- Kein Gerät außer Linux hat die UB-Version gestartet; jede Prüfliste oben ist offen.
- Windows ist nur mit mingw64 gebaut und nur unter wine getestet; MSVC baut der Fork nicht
  (`appveyor.yml` läuft dort nicht). Ob echtes Windows mit POSIX-Löschsemantik (ab Windows 10 1903)
  vom Fehler der VFS-Tests betroffen war, ist offen; die Korrektur ist überall richtig.
- Rust-Code unter `#[cfg(windows)]` prüft clippy nicht (`lint` läuft nur für Linux).
- Android: kein Android Lint in der CI; das Layout hat niemand gesehen.
- macOS: „Check bundle“ ist nur mit nachgebildetem `hdiutil`/`otool` unter Linux geprüft.

## Zurückgestellt, nicht dringend

- Selbsttest `world` prüft nur „passierbar/gesperrt“, nicht die Geländeart, und Blutkatzen nur auf
  leicht.
- ~~`quietweek` prüft Gegnergruppen nur am Ende und hält die Angriffe von UB zurück.~~ Erledigt in
  5g: Er hält sie nur während der acht Tage zurück und prüft jede Stunde.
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
