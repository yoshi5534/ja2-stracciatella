# Unfinished Business: Fortschritt

Stand: Etappe 7 (alle Plattformen), Dezember 2026. Die Etappen 3 und 4 und die Teile 5a bis 5g sind
abgeschlossen, jede Zeile der Patch-Tabelle ist erledigt oder mit Grund weggelassen. Etappe 6 (iPad)
und Etappe 7 (alle Plattformen) sind umgesetzt und unter Linux und in der CI abgenommen. Als Nächstes
spielt der Nutzer durch (5h) und prüft die anderen Plattformen auf den Geräten. Anleitung:
[README.md](README.md).

## Bekannte Grenzen

**Strategie und Sektoren**
- Seit Etappe 3b greifen die Gegner auch im Untergrund an (K15-1, K15-2, L15-2). Was dort anders
  ist als im Original, steht unter „Etappe 3b“.
- Die Warnung in H8 (ein Söldner rät, nicht zu lange zu bleiben) kommt seit 5e. John Kulba fehlt
  ganz: er kommt im Original nur mit dem Import eines JA2-Spielstands, den es hier nicht gibt
  (Nutzerentscheidung vom 20. Dezember 2026).
- Ob Söldner in automatisch berechneten Gefechten gefangen genommen werden können, prüft kein Test.
- Die Werte der Gegner werden auch für Miliz und Blutkatzen angepasst, die auf der Karte stehen,
  wie im Original. Nur Zivilisten bleiben, wie sie sind.
- Angreifer, die einen leeren Sektor eingenommen haben, zählen danach als Gegner des Sektors.
  Betritt der Trupp ihn, entstehen sie aus den Plätzen der Karte und werden dabei angepasst, wie im
  Original. Angreifer, die gegen den Trupp kämpfen, bleiben unverändert.
- Fällt ein Angriff vom Zielfeld auf den Rand zurück, weil das Feld nicht begehbar ist, bleibt der
  Rückzug im Vorkampf-Bildschirm trotzdem verboten, wie im Original.
- Tunnel und Komplex (J14, K14, K15, L15): Der Trupp kommt von J13 durch den Ventilator nach
  J14-1 (Etappe 3a) und von dort durch das Tor und den Komplex bis L15-3 (Etappe 3b). Dort steht
  Morris mit seiner Notiz, der Raketenschalter beendet das Spiel (Etappe 3c). Das Video der
  Raketen spielt am Ende, sobald es umgewandelt ist (Etappe 3d).
- K16 lässt sich auf der Karte nicht auswählen. Das Spiel betritt den Sektor nur am Ende, sonst
  nur die Selbsttests `sectors` und `sectors-hard`.
- Die Karte L15_B3 hat nur 27 Plätze für Gegner. UB setzt dort auf allen drei Schwierigkeiten 28 ein,
  einer davon erscheint in der taktischen Ansicht nicht.
- Ein neues Spiel legt jetzt eine leere Historie-Datei an, statt sie zu löschen (`History.cc`). Das
  gilt auch für JA2 und ist dort harmlos.
- UB hat für K16 kein Radarbild: `RADARMAPS.SLF` enthält kein `K16.STI`, und `K16.DAT` enthält
  kein eingebettetes Bild. Das Radar bleibt dort leer. Früher brach das Laden des Radarbilds mit
  einer Ausnahme ab, das Bild aus Arulco erschien nie.
- Was der Spieler über Gegner im Untergrund weiß, liest das Spiel noch aus den Merkern des
  Sektors an der Oberfläche.
- Verschiebt man die Landezone in einen Sektor, der dem Spieler nicht gehört, erscheint noch die
  Meldung von JA2, der Luftraum sei nicht gesichert.
- `QUEST_DESTROY_MISSLES` läuft ab Spielstart und endet am Raketenschalter in L15-3. Was am Ende
  noch fehlt, steht unter „Etappe 3c“. Den Ausgang des Ventilators erklären seit 5e die Söldner
  mit den Sprüchen von UB, siehe „Etappe 5e“.
- `I10A.DAT` wird im Spiel nie geladen. Nur der Selbsttest prüft die Karte.

**Laptop**
- Bobby Ray's und die Versicherung zeigen die vorhandene Seite „nicht gefunden“. Die Werbung der
  Versicherung auf der AIM-Seite führt ebenfalls dorthin.
- Seit 4f liest der Laptop die E-Mails aus `EMAIL25.EDT`: Enricos Hilferuf, das Angebot von A.I.M.,
  die Einführung von I.M.P., die Antworten von A.I.M. und die Erstattungen. Speck spricht seine Sprüche
  von UB, siehe „Etappe 4f“. Die Mails zu Quests und die Gaben nach der Laptop-Quest kamen in
  5c, siehe „Etappe 5c“. Anheuern bei A.I.M. und M.E.R.C. folgt seit 4c den Regeln von UB, siehe „Etappe 4c“.

**Spielstart**
- Seit 5b laufen Jerrys Gespräch auf der Karte, der Absturz mit Liegen und Aufstehen, Jerrys
  Gespräch in H7 und der kaputte Laptop wie im ausgelieferten UB, siehe „Etappe 5b“. Später
  angeheuerte Söldner kommen ohne Hubschrauber am Nordrand der Landezone an.

**Söldner und Gegenstände**
- Seit Etappe 4b hat UB alle Gegenstände des Originals mit Werten, Namen aus `ITMDSC25.EDT` und
  Bildern, siehe „Etappe 4b“. Seit Etappe 4a kommen die Figurendaten aus `JA25PROF.DAT`, und die
  Figuren tragen ihre UB-Namen und -Rollen, siehe „Etappe 4a“. Seit 4c gelten die Regeln fürs
  Anheuern von UB, siehe „Etappe 4c“. I.M.P. erstellt Söldner nach UB-Regeln, siehe „Etappe 4d“. Die Händler von UB handeln seit 4e, siehe „Etappe 4e“, mit ihren Quests und
  Sprüchen seit 5c, siehe „Etappe 5c“. Die
  E-Mails und Specks Sprüche kamen in 4f, die Gespräche folgen in Etappe 5.
- Einen nicht definierten Gegenstand auf einer UB-Karte lässt das Spiel nicht mehr mit einer
  Warnung weg, die Karte lädt dann wie bei JA2 nicht. Der Selbsttest `maps` prüft, dass es keinen
  gibt.

**Spielstände**
- Die Meldungen beim Verwechseln von UB- und JA2-Spielständen gibt es nur auf Englisch.
- UB und JA2 haben getrennte Schnell- und Autospeicherstände (`UBQuickSave`, `UBAuto01` …). Im
  selben Konfigurationsordner teilen sie sich aber `Error` und den Ordner für selbst benannte
  Spielstände.
- UB-Schnellspeicherstände von vor Commit 1a8ff28d2 heißen `QuickSave`. Schnellladen findet sie
  nicht mehr, der Ladebildschirm zeigt sie noch an.
- UB-Spielstände aus Etappe 1 und aus anderen Versionen der Mod lehnt das Spiel mit einer Meldung
  ab (7474e2d43). Seit Etappe 4c hat die Mod die Version 0.9.0 und den Zustand 9. Spielstände der
  Etappen 1 bis 3 (bis Mod 0.7.0, Zustand 7) laden nicht mehr, sie hätten die Profile und
  Gegenstände von JA2. Auch die der Etappen 4a und 4b (Mod 0.8.0, Zustand 8) laden nicht mehr,
  ihnen fehlt das Konto bei M.E.R.C.
- Dead is Dead mit UB ist nur im Code geprüft, nie gespielt.

**iPad** (siehe „Etappe 6: iPad“)
- Die Startfrage lief nie auf einem Gerät, nur ihre Entscheidung ist unter Linux geprüft. Der
  UB-Ordner wird nur auf Vorhandensein geprüft; ob UB darin liegt, merkt erst das VFS. Wählt der
  Spieler UB bei falschem Ordner, endet die App nach der Meldung mit einem Absturzbericht
  (`std::abort`, wie jeder schwere Fehler von JA2).
- JA2 und UB teilen den Ordner der Spielstände und `Ja2.set`. Die Liste kennzeichnet die Spielstände
  nicht nach Spiel.
- Mit UB sperrt die Touch-Leiste „Save“ und „Load“, solange das Ende läuft (UB-Änderung an JA2-Code,
  nur im UB-Branch).

**Plattformen** (siehe „Etappe 7: alle Plattformen“)
- Selbsttests mit Originaldaten laufen nur unter Linux. Windows, macOS und Android haben keine.
- Windows: nur mingw64 gebaut, MSVC nicht (`appveyor.yml` läuft im Fork nicht). Getestet nur unter
  wine in der CI (Unit- und Rust-Tests), auf echtem Windows nie gespielt.
- macOS: Job `mac` und „Check bundle“ sind vorbereitet, aber nie gelaufen; GitHub gibt dem Fork seit
  dem 23. Dezember 2026 keinen macOS-Runner. Ob Bau, Bundle und Start gehen, ist offen.
- Android: nur ein Debug-APK (kein signiertes Release-APK); die Oberfläche des Launchers lief auf
  keinem Gerät, Android Lint läuft in der CI nicht.
- iOS: wie in Etappe 6 nie auf einem Gerät und ohne Lauf der CI (derselbe Runner fehlt).
- Rust-Code unter `#[cfg(windows)]` prüft clippy nicht (`lint` läuft nur für Linux).

**Offene Frage**
- Kehrt der Trupp in UB nach H9 zurück, ersetzt das Spiel regelmäßig einen der 20 Elitesoldaten
  durch einen neuen. JA2 bringt alle 20 zurück. Gesehen nur mit UB, im Selbsttest `strength`.
  Etappe 2b verursacht das nicht, der Grund ist noch nicht untersucht.

**Selbsttests**
- `firstbattle` mit UB scheiterte selten bei der Landung an der Prüfung „time passes at normal
  speed“ (das Spiel ist pausiert oder im Zeitraffer). Seit dad206be1 bestand er 84 Läufe in Folge.
  Der Grund ist nicht erklärt, der Punkt bleibt offen. Stand und Diagnose stehen unter „Etappe 5g“.

**Fehler, die JA2 auch ohne UB hat**
- Auf dem iPad liegt das Gesicht eines sprechenden Söldners in der Taktikansicht über dem Knopf
  „Load“ der Touch-Leiste und zum Teil über „Save“. Solange jemand spricht, kürzt ein Tipp dort den
  Spruch, statt zu laden. Gefunden in Etappe 6, nicht behoben (Frage an den Nutzer).
- Findet ein Start ein `Ja2.set` ohne „alle Hilfen ausblenden“, zeigt jeder Bildschirm seine Hilfe
  beim ersten Mal wieder, bei jedem Neustart. Ein Tipp schließt sie.
- Schnellladen tut nichts, bis einmal ein Ladebildschirm offen war, und auch nicht nach dem
  Benutzen des Speicherbildschirms.
- In der ersten Sekunde nach dem Programmstart läuft die Spieluhr der taktischen Ansicht mit
  einer Sekunde je Bild statt in Echtzeit (`UpdateClock()` rechnet dann mit einem Unterlauf). Ein
  Spieler kommt nie so schnell in die taktische Ansicht, die Selbsttests warten deshalb vor dem
  ersten Zeitraffer diese Sekunde ab.

**Fehler von JA2, hier behoben (auch ohne UB)**
- Miliz und Zivilisten, die feindlich werden, wechseln wieder die Seite (`MakeCivHostile`, seit 5g,
  7585df63a, auch in `ios-port` als a03db7fab). Seit 47c9cb927 im Original-Projekt blieb Miliz, die
  der Spieler angreift, auf seiner Seite, und die Rebellen wurden nur gegen den Spieler feindlich.
  Im Original-Projekt noch offen. Siehe „Etappe 5g“. Test: `p2rules` mit `-`.
- Den Abspann verlässt seit 5f auch ein Tippen wie ESC (5f80b7b98, auch in `ios-port`); vorher ging
  das auf dem iPad gar nicht. Siehe „Etappe 5f“. Test: `ending` mit `-`.
- Absturz durch blinkende Gegenstände (seit 5e, 17a7ff471 und 127e83217, auch in `ios-port`): Wurde
  ein Haufen, der noch blinkte, erneut sichtbar, belegte er einen zweiten Platz der Zeiger, den das
  Aufräumen nicht freigab. Das Spiel las danach freigegebenen Speicher (`RenderTopmostFlashingItems`,
  Assert in `GetWorldItem`), auch einen Sektor später. Jetzt ein Platz je Haufen, sein Rückruf bleibt.
  Test: `flashitems`.
- VFS-Tests unter Windows (seit Etappe 7, e3335ac92 und acc30320b, nur Testcode, in `ios-port` als
  5281f7585 und eef8e13be): `tests/test_vfs.rs` löschte den Temp-Ordner, während der `Vfs` und eine daraus
  geöffnete Datei die SLFs darin offen hielten. Unter wine scheiterten so 8 von 9 Tests mit
  „Directory is not empty“. Jetzt schließen die Tests erst VFS und Datei. Test: `cargo test` unter
  wine in `ub-ci.yml`.
- Der Android-Launcher verlor beim Speichern jeden Schlüssel von `ja2.json`, den er nicht kennt
  (etwa `mods`, `fullscreen`, `brightness`), und zeigte einen Fehler des Spiels nur kurz als `Toast`
  (seit Etappe 7, cf6a2c6ef, in `ios-port` als 88523f154): Jetzt ergänzt er die vorhandene Datei
  (`Ja2JsonFile.merge`) und zeigt den Fehler in einem Dialog. Dazu liest er `ja2.json` mit
  unbekannten Schlüsseln (d57d18669, in `ios-port` als 46bff8cca); vorher fiel er bei einer solchen
  Datei, auch einer von Hand oder vom Spiel geschriebenen, auf seine Standardwerte zurück und vergaß
  den Spielordner. Und er liest Kommentare (`//`, `#`, `/* */`, wie das Spiel mit json_comments;
  9dc8b1692, in `ios-port` als 77066136c), sonst verlor das Ergänzen bei einer Datei mit Kommentaren
  alle fremden Schlüssel. Nur in der CI geprüft (`Ja2JsonFileTest`, kein Android-SDK lokal).
- Absturz beim Handeln vor einem Gefecht: Kommen Gegner in den geladenen Sektor, warnt ein Söldner,
  danach erscheint die Gefechtsvorschau. Das Spiel ist dann pausiert, die Söldner bewegen sich aber
  weiter. Hat der Spieler gerade einem Händler etwas zum Geben gereicht, öffnete sich das
  Handelsfenster, während der Söldner noch sprach. Am Ende des Zitats kam die Gefechtsvorschau aus
  dem Handelsfenster und das Spiel stürzte ab (`RenderMapScreenInterfaceBottom`). Jetzt öffnet sich
  das Handelsfenster dann nicht (`SoldierGiveItemFromAnimation`, Bedingung
  `fDisableMapInterfaceDueToBattle`). Das gilt nur für die beiden Wege dorthin: den Eintrag des
  Händlers zu Kaufen/Verkaufen und das Handelsfenster selbst. Nimmt der Händler den Gegenstand als
  Geschenk an (Quest, Geld), läuft das Geben wie bisher. Der Söldner behält den Gegenstand, ein
  Gegenstand ohne Platz im Gepäck kommt auf den Boden. Söldner und Händler sind danach frei, sonst
  stünde der Händler im folgenden Gefecht bis zur Sperre von 15 Sekunden still. Sonst ändert sich in
  JA2 nichts. Über ein offenes Gesprächsmenü ging es nicht, denn ein Gespräch hält die Uhr an.
  Test: `trade-before-battle`. Offene Stellen:
  - Endet das Geben im selben Bild, in dem die Gegner ankommen, öffnet sich das Fenster vor der
    Warnung. Das ist bisher nicht beobachtet.
  - Geht ein Söldner während der Warnung zu einer Figur, um mit ihr zu reden, öffnet sich das
    Gesprächsmenü noch während der Warnung und schließt mit der Gefechtsvorschau (seit 5e geprüft).
    Kaufen/Verkaufen öffnet dann kein Handelsfenster: Seit 5e prüft `EnterShopKeeperInterfaceScreen()`
    selbst `fDisableMapInterfaceDueToBattle` (90a20c472), für alle Wege dorthin. Geprüft nur für einen
    späteren Besuch und nur mit UB.
  - Die Bedingung kann hängen bleiben (Fehler von JA2, hier nicht behoben): Spielt der Söldner beim
    Ausführen der Warnung gerade einen Kampfsound, fällt die Warnung weg (`MayExecute()`,
    `Strategic_Movement.cc` um Zeile 580, `Dialogue_Control.cc` um Zeile 484). Die Gefechtsvorschau
    kommt dann nicht, und `fDisableMapInterfaceDueToBattle` bleibt gesetzt bis zur nächsten
    Gefechtsvorschau, die das Spiel deswegen ablehnt. Bis dahin öffnet auch das Geben an einen
    Händler kein Handelsfenster mehr. Kaufen und Verkaufen im Gesprächsmenü geht weiter.

## Etappe 4a: Figuren

Figurendaten ([Plan](../superpowers/plans/2026-12-20-unfinished-business-stage-4a.md), 99213a317,
d2acab19e..75241568e und die Commits der Abnahme danach). Mit UB liest das Spiel die Profile aus
`JA25PROF.DAT` statt aus `PROF.DAT`. Die Figuren mit den Nummern 57 bis 65 und 73 bis 77 tragen ihre
UB-Namen, Arten, Sektoren und Ausrüstung, und keine Sonderregel von JA2 für eine dieser Nummern
trifft die UB-Figur. Ohne UB bleibt JA2 unverändert, auch die Zufallsfolge.

| Nr. | in JA2 | in UB | Sektor in UB |
|---|---|---|---|
| 57 | Miguel | siebter I.M.P.-Platz | – |
| 58 | Carlos | Gaston (M.E.R.C.) | – |
| 59 | Ira | Stogie (M.E.R.C.) | – |
| 60 | Dimitri | Manuel | I9 |
| 61 | Devin | Biggens | I13 |
| 62 | Roboter | John Kulba | keiner |
| 63 | Hamous | Roboter, unbenutzt | – |
| 64 | Slay | Tex | – |
| 65 | unbenutzt | Slay, unbenutzt | – |
| 73 | Darrel | Betty, Händlerin | I10 |
| 74 | Perko | Raul, Händler | I11 |
| 75 | Deidranna | Morris | L15-3 |
| 76 | Auntie | Jerry Melo | H7 |
| 77 | Enrico | Rudy | J13 |

Die internen Namen und die gepatchten JSON-Dateien stehen in [figuren.md](figuren.md).

Sonderregeln von JA2, die mit UB für die Figur derselben Nummer abgeschaltet sind:

| Nummer | Regel von JA2 | Stellen im Code |
|---|---|---|
| 61 Devin → Biggens | beim Spielstart zum Umherziehen eingerichtet; verlässt den Trupp, wenn er gelernt hat, jemanden zu hassen | `Game_Init.cc`, `Strategic_Merc_Handler.cc` |
| 64 Slay → Tex | Vertrag über eine Woche beim Anwerben, Restzeit in Karte und Laptop, verschwindet am letzten Tag; spricht beim Angriff, statt feindlich zu werden; zieht im Kampf nicht als Erster | `Soldier_Profile.cc` (`RecruitRPC`, `IsSlay`), `StrategicMap.cc`, `MapScreen.cc`, `Personnel.cc`, `Overhead.cc`, `TeamTurns.cc` |
| 62 Roboter → John Kulba | Fakten beim Tod und beim Betreten eines Sektors (mit UB ein Absturz, weil Madlab keinen Sektor hat), Fernsteuerung, nur die Hand im Laptop-Inventar, kein Gesprächsskript | `Overhead.cc`, `StrategicMap.cc`, `Soldier_Control.cc`, `Personnel.cc`, `NPC.cc` |
| 75 Deidranna → Morris | Gegenstände nach dem Tod sofort sichtbar, KI zur Treppe in Meduna, Lügenprobe gegen ihre Werte | `Rotting_Corpses.cc`, `DecideAction.cc`, `AIMain.cc`, `SkillCheck.cc` |
| 59 Ira → Stogie, 60 Dimitri → Manuel, 57 Miguel → I.M.P. | Ausnahmen bei Sprüchen, Ira beim Anwerben, Weigerung und Spruch beim Ansprechen | `Dialogue_Control.cc`, `Handle_UI.cc`, `Soldier_Profile.cc` |
| 59, 60, 64, 74, 75 und 57 | Fakten zu Ira, Dimitri, Slay, Perko, der Königin und Miguel: mit UB gilt der gespeicherte Wert, im Spiel dasselbe Ergebnis wie im Original (siehe unten) | `Quests.cc` |
| 57 bis 64 | Werte pro Profil in den Spruchtabellen (Kopfschuss, Geschlecht, Waffe, „mag nicht“): mit UB die Werte des Originals | `QArray.cc` |

Andere Stellen mit diesen Nummern sind mit UB harmlos (sie brauchen JA2-Figuren wie Carmen oder
Madlab, Meduna oder einen alten Spielstand) oder waren schon abgeschaltet (Zwischenszenen,
Ereignisse in Arulco, Terroristen, Loyalität). Eine kurze Fassung steht in
[figuren.md](figuren.md).

Entscheidungen:

1. **Dateiwechsel im C++-Code:** `UB::DataFile` ersetzt mit aktiver Mod `binarydata/prof.dat` durch
   `binarydata/ja25prof.dat`, kein Umleiten im Dateisystem. JA2 liest nie eine UB-Datei.
2. **Namen und Arten** der Figuren setzt die Mod in `mercs-profile-info.json`. Jede JSON-Datei, die
   Figuren über den alten Namen anspricht, wird mitgepatcht (kleine Porträts, Umherzieh-Sektoren,
   Zwischenszenen, Händler).
3. **Fest verdrahtete Nummern** bekommen eine UB-Weiche, wo die JA2-Regel mit UB falsch wäre (Tabelle
   oben).
4. **Morris:** Die Notlösung aus Etappe 3c, die Profil 75 beim Spielstart nach L15-3 setzte, ist
   entfallen. Sein UB-Profil stellt ihn dorthin, mit Barrett und Notiz. Das Spiel gibt ihm die
   Notiz nur noch, wenn er sie nicht schon trägt, also nie eine zweite.
5. **Spielstände:** Zustand 8, Mod 0.8.0. Spielstände der Etappen 1 bis 3 lehnt das Spiel ab.

Bei der Umsetzung entschieden:

- **Händler-Platzhalter:** `dealers.json` braucht 19 Einträge. Händler 5 (bisher Devin) ist Betty,
  Händler 16 (bisher Perko) ist Raul, beide vorerst ohne Ware. Ihre Ware kam in 4e.
- **Morris' Gegenstände** sind nach seinem Tod wie im Original erst sichtbar, wenn ein Söldner das
  Feld sieht. Bisher machte das die Regel für Deidranna sofort. Die Selbsttests `morris` und
  `controlpanel` stellen den Schützen deshalb neben ihn.
- **Fakten von JA2-Figuren** (Ira, Dimitri, Slay, Perko, Miguel, Königin) liefert `CheckFact` mit UB
  aus dem gespeicherten Wert, statt sie aus den Figuren zu berechnen. Das Original hat die meisten
  dieser Fälle auskommentiert. Die beiden Fakten zu Slay berechnet es aus seinem Slay, Profil 65.
  Der steht ohne den Import aus JA2-Spielständen nie auf einer Karte und wird nie angeheuert, also
  sind beide Fakten dort wie hier falsch. Im Spiel ist das Ergebnis dasselbe, der Weg ein anderer.

Bekannte Grenzen:

- **Gesprächsaktionen:** Aktionen der JA2-Skripte, die JA2-Figuren nennen (Slay aus dem Rollstuhl,
  der Roboter bei Madlab, Darrels Ziel, das mit UB Bettys Einträge änderte), bleiben bis Etappe 5.
  Die UB-Skripte der Figuren rufen keine davon auf. Ihre eigenen Aktionen 301 bis 310 kennt der
  Fork seit 5a (siehe „Etappe 5a“).
- **Anwerben von Tex und anderen:** Das Original hat in `RecruitRPC` eigene Regeln (Tex wird
  getarnt, Vertragsbeginn, Spruch beim Anheuern, Aktion 309). Den Vertragsbeginn setzt seit 4c
  jedes Anwerben, der Rest kommt in Etappe 5.
- **Händlercode von Devin:** Für Händler 5 gelten im Code noch Regeln, die für Devin geschrieben
  sind. Solange Betty keine Ware hatte, wirkten sie nicht. 4e hat sie angepasst.
- **Kleines Porträt von Maria:** UB streicht es, die Mod behält den Eintrag von JA2. Maria kommt in
  UB nicht vor.
- **John Kulba** hat keinen Sektor. Er käme nur über den Import von Söldnern aus JA2-Spielständen,
  den es nicht gibt (Entscheidung des Nutzers).
- **Profil 63** (Roboter von UB) bekommt anders als im Original ein Gesprächsskript, falls es eins
  gäbe. Es taucht nie auf.
- **Gesichter für Gespräche ohne Figur:** Das Original setzt Jerry (76) in die Liste der Gesichter,
  die es beim Start für Gespräche ohne Figur auf der Karte lädt (`uiExternalFaceProfileIds`). Der
  Fork hat diese Liste im C++-Code (`preloadedExternalNPCFaces` in `Dialogue_Control.cc`) und lädt
  fehlende Gesichter bei Bedarf. Jerry kommt mit seinen Gesprächen in Etappe 5 dazu.
- **Spruchtabellen ab Profil 75:** Die Zugriffe in `QArray.cc` prüfen die Profilnummer nicht gegen
  die Größe der Tabellen, wie im Original und im Fork ohne UB. Sie bekommen nur Söldner des Trupps,
  deren Nummern unter 75 liegen.
- **`firstbattle` mit UB** scheiterte bisher in zwei Läufen der Etappen 4a und 4b an der Prüfung
  „time passes at normal speed“ bei der Landung (in 4b einmal in zehn Läufen). In der Abnahme von 4a
  bestand er zehn von zehn Läufen und den Gesamtlauf, in der Endabnahme 30 von 30. Der Grund ist
  nicht bekannt. Seit der Nachbesserung nennt die Prüfung den Zustand der Pause (Sperre und ihr
  Grund, Pause durch den Spieler, Zeitraffer, Bildschirm, Meldungsfenster), und `tools/selftest.sh`
  behält bei einem Fehler das Spielprotokoll. Ein Verdacht: die Meldung „jemand im Sektor“ für
  Jerry in H7, die im selben Bild aufgehen könnte, in dem der Test prüft. Stand seit 5g: siehe
  „Etappe 5g“, Selbsttests.

## Etappe 4b: Abweichungen und Grenzen

Gegenstände ([Plan](../superpowers/plans/2026-12-20-unfinished-business-stage-4b.md),
ecdcd10b6..2c539c2cd und der Dokumentationscommit danach). Mit UB gibt es alle Gegenstände des
Originals mit seinen Nummern, Werten, Namen und Bildern. Die elf Nummern, die UB anders belegt als
JA2, verhalten sich wie in UB: keine Kreaturenangriffe, kein Flammenwerfer. Ohne UB bleibt JA2
unverändert, auch die Zufallsfolge.

| Nummern | in JA2 | in UB |
|---|---|---|
| 43 bis 48 | Klauen, Tentakel und Spucke der Kreaturen | Barrett, Calico 960, PSG1, L85, TAR21, VAL |
| 57 | Spucke der Kleinkreatur | Micro Uzi |
| 63 | Flammenwerfer | Hand Cannon |
| 115 | Magazin des Flammenwerfers | Kanonenkugel |
| 154 | Kreaturen-Cocktail | Leuchtgranate für den Granatwerfer (GL_FLARE) |
| 331 | M14COPY (nur im Fork) | Laptop-Sender |
| 66 bis 70 | leer | Calico 950, Calico 900, Hartford, Messer von Sam Garver, M.E.R.C.-Schirm |
| 116 bis 120 | leer | Magazine für Barrett, Calico (drei Sorten) und VAL |
| 328 bis 335 | leer | drei Filme von Tex, Laptop-Sender (331), Feldflasche von Che Guevara, M.E.R.C.-Uhr, altes Messer und alter Schirm |
| 336 | leer | Morris' Notiz (seit Etappe 3c) |

Die Tabelle beschreibt die Gegenstände mit eigenen Worten. Im Spiel stehen die Namen aus
`ITMDSC25.EDT`.

Was aus den Patches dazukam:

- **PATCH006** (neue Töne): Barrett, VAL und Hand Cannon schießen mit ihren Tönen aus den UB-Daten
  (`50cal.wav`, `valsilent.wav`, `handcannon.wav`). Die anderen neuen Waffen klingen wie ihr
  Kaliber, wie im Original.
- **PATCH031** (kein großes Kreaturengas): Im Fork entsteht das Gas nur aus den Daten der
  Königinnenspucke (48). Mit UB ist 48 die VAL ohne Gas, also entsteht es nie. Kein Code nötig.
- **PATCH033** (Ton des Knicklichts): Knicklicht, Leuchtgranate und Stolperleuchte zischen beim
  Zünden wie im Original. Der Ton steht als Wert der Lichtwirkung in den Daten der Mod.
- **PATCH060** (neue Gegenstände): alle Gegenstände der Tabelle. Die Feldflasche von Che Guevara
  wirkt wie eine Feldflasche. Die Leuchtgranate passt in beide Granatwerfer. Unter den Vorteilen der
  VAL fehlt in der Beschreibung, dass sie leise ist, siehe unten.
- **PATCH159** (KI und Leuchtgranate): Die KI bewertet die Leuchtgranate wie ein Knicklicht.
- **PATCH161** (Hand Cannon): Nachladen dauert doppelt so lange, die Kugel geht öfter durch (40
  mehr), und eine gestoppte Kugel fällt meistens auf das Feld des Ziels.
- **PATCH174:** Die KI nimmt keinen Unterlauf-Granatwerfer.
- **PATCH177:** Die VAL ist ohne Schalldämpfer leise. Wie laut sie ist, hängt wie im Original von
  ihrem Zustand ab. Wie im Original gilt diese Formel mit UB auch für jeden Schalldämpfer.
- **PATCH178** (kein Flammenwerfer): 63 schießt gewöhnliche Kugeln. Der Cheat für den
  Flammenwerfer ist mit UB aus.
- **PATCH179:** Vom Spiel ausgerüstete Gegner (und Miliz, wie im Original) bekommen weder Messer
  noch Kleinteile.

Entscheidungen des Plans:

1. **Namen und Beschreibungen** aller Gegenstände kommen mit UB aus `ITMDSC25.EDT`, auch die der
   JA2-Gegenstände, die UB umbenannt hat. `UB::DataFile` leitet dafür `itemdesc.edt` um.
2. **Bodenbilder wie im Original:** Das Original rechnet „Bildnummer + 1“ in der Bildgruppe des
   Gegenstands. Ist die Zahl größer als die Plätze der Gruppe (60 für Waffen, 149 für P1ITEMS),
   zählt es in der nächsten Gruppe weiter. Ein Platz ohne Bild zeigt das erste Bild der Gruppe. Der
   Fork rechnet genauso. Die UB-Karten nehmen die Gegenstandsbilder aus Tileset 50. Es hat 66
   Waffen- und 145 P1ITEMS-Bilder: Die neuen Waffen 43 bis 48, 57, 63, 66 und 67, die neuen Magazine
   und die Leuchtgranate haben dort echte Bilder. Alles mit den Waffenbildern 60 bis 69 (Hartford,
   Messer und Schirm, Kanonenkugel, Filme, Laptop-Sender, Feldflasche, Uhr) zeigt eins der ersten
   zehn Bilder von P1ITEMS, wie im Original. Tileset 50 hat nur 37 P2ITEMS-Bilder, deshalb zeigen
   dort auch fünf JA2-Gegenstände (325, 327, 197, 198, 217) das erste Bild der Gruppe, ebenfalls wie
   im Original.
3. **Kaliber:** Kanonenkugel, .50 und 9 mm VAL kommen als 17 bis 19 dazu. Die Bezeichnungen sind
   eigene: „Kanonenkugel“, „.50“ und „9mm VAL“ auf Deutsch, „Cannon ball“, „.50“ und „9mm VAL“
   auf Englisch. Die übrigen Sprachen bekommen die englischen.
4. **Waffentöne** über die vorhandenen Töne pro Waffe (PATCH006).
5. **Regeln** der Patches wie oben. Die Armee nimmt auf Stufe 10 die PSG1.

Bei der Umsetzung entschieden:

- **Kein sicherer Treffer gegen Sterbende:** UB hat die Regel von JA2, dass ein Nahkampfangriff
  auf einen sterbenden oder erschöpften Gegner immer trifft, ganz entfernt. Mit UB gilt die normale
  Rechnung, für Spieler und KI.
- **Schalldämpfer der VAL:** Der Fork prüft die Waffe in der feuernden Hand, das Original die in
  der Haupthand. Die VAL ist zweihändig, also ist das dasselbe. Bei zwei Pistolen gilt im Fork der
  Schalldämpfer der Pistole, die gerade feuert.
- **Kupferdraht und M.E.R.C.-Uhr** ergeben wie im Original einen Zünder. Die Tabellen dafür sind
  im Fork Code, nicht Daten, deshalb eine UB-Abfrage in `ValidAttachment` und eine eigene Tabelle.
- **Morris' Notiz** liegt jetzt als P1ITEMS 145 auf dem Boden statt als P2ITEMS 7 (Korrektur zu
  Etappe 3c, Entscheidung 2).
- **Nicht definierte Gegenstände** auf UB-Karten werden nicht mehr weggelassen, siehe oben
  (3e5012cd2).

Bekannte Grenzen:

- **Vorteile der VAL:** Dass sie leise ist, steht nicht unter den Vorteilen in der Beschreibung.
  Der Text steht im Original im Programm, nicht in den UB-Daten, und der Fork hat keine
  Datenstelle dafür. In 5g weggelassen (PATCH060 06150414): Es bräuchte einen neuen Text in allen
  Sprachen, und die Waffe ist leise.
- **Calico 950:** Das Original gibt ihr einen Abzug für Feuerstöße von 4. Die Pistolen des Forks
  haben dafür kein Feld. Feuerstöße kann sie ohnehin nicht.
- **Editor:** Setzt man mit UB im Editor eine Kreatur, bekommt sie die Waffen der Nummern 43 bis 48
  und 57, also UB-Waffen. Der Cheat für den Körpertyp ist mit UB abgefangen.
- **Faustschläge:** Die Sicherheitsprüfung in `CalcChanceHTH` lässt im Fork auch leere Hände zu
  (`IC_NONE | IC_PUNCH`), das Original nur `IC_PUNCH`. Das ist eine ältere Abweichung des Forks,
  auch ohne UB.
- **Tileset 1** (erledigt in 5g, siehe „Etappe 5g“, Regel 11: der Fork nimmt jetzt wie das
  Original Tileset 0; der Rest dieses Punkts beschreibt den Stand davor): Zwei UB-Karten (I13-1 und
  J13-1) benutzen das JA2-Tileset 1. Für alles, was es
  nicht selbst hat, nimmt das Original Tileset 0, der Fork mit UB-Daten Tileset 50. Dort zeigen
  deshalb Gegenstände mit den Waffenbildern 50 bis 59 und den P1ITEMS-Bildern 138 bis 144 ihr echtes
  Bild auf dem Boden, im Original das erste Bild ihrer Gruppe. Bei P2ITEMS ist es umgekehrt (Tileset
  0 hat 43 Bilder, Tileset 50 nur 37). Auch andere Bildgruppen können sich auf diesen zwei Karten
  unterscheiden. Das ist eine ältere Eigenheit des Forks (`GetDefaultTileset`), nicht geprüft.
- **Händler und Bobby Ray:** Die neuen Gegenstände tragen die Kaufbarkeit des Originals. Die
  Händler von UB kamen in 4e.
- **Hand Cannon:** Dass die gestoppte Kugel auf das Feld des Ziels fällt, und die Bewertung der
  Leuchtgranate durch die KI (PATCH159) prüft kein Test, nur das Lesen des Codes.

## Etappe 7: alle Plattformen

Ziel des Nutzers: die ganze Kampagne auf allen Plattformen spielen
([Plan](../superpowers/plans/2026-12-24-unfinished-business-stage-7.md), c60db8161..4d1a4029d, der
Merge von `ios-port` 8f2638375 und der Commit mit diesem Absatz). Auf dem Desktop wählt der Spieler im
Launcher „Unfinished Business“ und den UB-Ordner, auf Android im Android-Launcher; `ja2.json` muss
niemand mehr von Hand ändern. Der Spielcode bekam keine Plattformweiche: VFS, Videos aus dem Speicher
(`pl_mpeg`), Touch-Code und die Mod in `assets/mods` waren schon plattformneutral. Kein neuer
Schlüssel, kein neuer Zustand: `UB::STATE_VERSION` bleibt 15, die Mod 0.15.0 (`git diff 304eb1266 --
src/game` zeigt keinen neuen Schlüssel unter `ub.`, `migration` ist grün).

**Stand je Plattform** (Prüfstufen aus dem Plan, erreichter Stand):

| Plattform | Lokal | CI (`ub-ci.yml`) | Nur auf dem Gerät (Nutzer) |
|---|---|---|---|
| Linux | Build mit gcc 16 und clang 22, Unit-, Rust- und Selbsttests mit und ohne UB, Touch-Läufe, Launcher-Build (`LOCAL_FLTK_LIB`) mit `-help`: alles grün | ubuntu-22.04 (gcc 10, Rust 1.85.1): Build, Unit-Tests, `cargo test`, `ja2-launcher -help`, AppImage geprüft; `lint` mit `fmt` und `clippy`: grün | Launcher bedienen (offen), Kampagne spielen (5h) |
| Windows | nichts (kein mingw, kein wine, Entscheidung des Nutzers) | mingw64-Build, `ja2.exe -unittests` 363/363 und `cargo test` unter wine, ZIP geprüft: grün | alles offen: ZIP, Launcher, UB wählen, spielen, Videos |
| macOS | clang-22-Syntaxprüfung der geänderten Dateien: ohne Befund | Job `mac` mit „Check bundle“ vorbereitet, nie gelaufen (kein Runner) | alles offen |
| Android | nichts (kein SDK/NDK) | Debug-APK (4 ABIs), JUnit-Tests des Launchers, APK geprüft: grün | alles offen: `adb install`, Daten, UB wählen, Touch |
| iOS | wie Etappe 6 | `ios.yml` von Hand, kein Runner | wie Etappe 6, offen |

Selbsttests mit den Originaldaten laufen nur unter Linux. Die Prüflisten für die Geräte stehen im
README am Ende von „Unter Windows“, „Unter macOS“ und „Auf Android“.

**Desktop-Launcher** (91b74b198, 11621e537; Entscheidungen 3 und 4 des Plans). Die Liste der Mods
bleibt die einzige Quelle für `mods` in `ja2.json`. Neu sind auf dem Reiter „Play“ die Auswahl
„Game:“ (Jagged Alliance 2 / Unfinished Business) und auf dem Reiter „Data“ der UB-Ordner mit
Dateiauswahl (leer: `Data-UB` neben `Data`). Die Regeln sind reine Funktionen in
`UB_Launcher.{h,cc}` (`UB::CampaignOfMods`, `UB::ModsForCampaign`, `UB::FindUBDataProblem`), die der
Spielbau mit Unit-Tests (`UBLauncher.*`, 11) und der Launcher übersetzen. „Unfinished Business“ setzt
die Mod an den Anfang der Liste (niedrigste Priorität), wenn sie fehlt, und lässt die Liste sonst,
wie sie ist; „Jagged Alliance 2“ entfernt jedes Vorkommen, andere Mods behalten ihre Reihenfolge.
Ändert der Spieler die Mod-Liste, folgt „Game:“. Fehlt bei gewähltem UB der Ordner oder darin
`MAPS.SLF`, warnt der Launcher vor dem Start und nennt den Ordner: „Continue | Stop“, „Stop“ ist der
Eingabe-Knopf, Enter, Esc und Schließen brechen ab, nur „Continue“ startet (Abweichung von den
Knopf-Indizes des Plans, FLTK `fl_choice`). Dieselbe Prüfung gilt beim Start des Karteneditors mit
UB. Der Wert heißt `UBDataProblem::NoProblem` statt `None` (X11-Makro). Nicht vorhandene Mods (rot in
der Liste) werden beim Wechsel mitgeführt. Das Spiel selbst fragt auf dem Desktop nie, ohne Launcher
entscheidet `ja2.json` wie bisher.

`unfinished_business_dir` steht in `ja2.json` nur noch, wenn es gesetzt ist (`skip_serializing_if`);
vorher schrieb jedes Speichern des Launchers `"unfinished_business_dir": ""` auch in die `ja2.json` von
reinem JA2. Grenze von JA2, nicht geändert: Der Desktop-Launcher schreibt nur Schlüssel, die
`EngineOptions` kennt; alle bekannten (auch `mods`, `debug`, `save_game_dir`,
`unfinished_business_dir`) überstehen das Speichern, `brightness` setzt er wie immer auf -1. Test
`UBLauncher.LauncherSettingsRoundTrip`. `ja2 -unittests` nimmt den Filter nur über `GTEST_FILTER`,
nicht als `--gtest_filter` (der Plan schrieb das falsch).

Lokaler Launcher-Build mit `LOCAL_FLTK_LIB=ON` linkt erst mit
`-DCMAKE_CXX_STANDARD_LIBRARIES="-lSM -lICE -lX11 -lXext -lfontconfig -lm"`:
`dependencies/lib-fltk/CMakeLists.txt` liest `IMPORTED_LINK_INTERFACE_LIBRARIES_RELWITHDEBINFO`, das
der FLTK-Export mit neuer CMake nicht mehr setzt. Betrifft JA2 genauso, nur mit `LOCAL_FLTK_LIB`; die
CI nimmt `libfltk1.3-dev`. Nicht geändert, Kandidat für `ios-port`.

**Windows** (c635bc5d5, ee50a6a01, 1b1641602; Entscheidung 5). Job `Linux mingw64` installiert nach
dem Build `wine` und `wine64` (ubuntu-24.04, wine 9), setzt `WINEPATH` auf `SDL3.dll` aus
`dependencies/lib-SDL3-*-mingw` und die mingw-Laufzeit (nichts kopiert), `WINEDEBUG=-all`,
`WINEDLLOVERRIDES=mscoree,mshtml=` (keine Nachfrage nach Mono/Gecko), ohne Xvfb. Unter wine laufen
`ja2.exe -unittests` (363/363, keiner übersprungen, darunter 170 `UB*`) und `cargo test --workspace
--target x86_64-pc-windows-gnu` (stracciatella 92 und 1 ignoriert wie unter Linux, test_unicode 8,
test_vfs 9, stracciatella_c_api 18; Doc-Tests laufen beim Cross-Target nicht). Ausnahmen unter wine,
mit Grund: `ja2-launcher.exe -help` läuft nicht (nicht verlangt, der Launcher ist in der Linux-CI
geprüft); keine Selbsttests (keine Originaldaten in der CI). Keine Plattformweiche nötig: keine
Fehler in Pfaden, Schreibung, Dateinamen der UB-Daten oder `pl_mpeg`. Neuer Test
`unfinished_business_dir_windows_path_is_found` (`#[cfg(windows)]`, Backslash-Pfad mit Leerzeichen
aus `ja2.json`, dazu `dAtA-uB` neben dem Spielordner). Der UB-Test `ub_data_dir_ignores_case` erwartete
die Schreibung auf der Platte; NTFS findet `Data-UB` wie geschrieben und behält diese Schreibung. Das
Spiel fand den Ordner, nur der Test war Linux-eigen und vergleicht unter Windows jetzt ohne
Groß-/Kleinschreibung (ee50a6a01). Das ZIP heißt `…_win-mingw64-cross.zip` und enthält `ja2.exe`,
`ja2-launcher.exe`, `SDL3.dll`, `libstdc++-6.dll`, `libgcc_s_seh-1.dll` und `mods` (keine
`libwinpthread-1.dll`, Thread-Modell win32). `ja2.log` liegt unter Windows in `%TEMP%`, nicht im
Ordner `JA2` wie im Plan vermutet (`Logger::get_log_file_path` nimmt `std::env::temp_dir()` außer auf
iOS und Android); `ja2.json` und `SavedGames` liegen in `%APPDATA%\JA2`. Das Videoskript bleibt ein
Bash-Skript (Entscheidung des Nutzers: kein Umwandler für Windows); das README nennt WSL, Git Bash
(nicht ausprobiert, `python3` gibt es dort erst mit einem kleinen Starter) und einen anderen Rechner.

**Android** (54a0d5626, 28aab1ac6, d0e0e0fc7; Entscheidung 6). Der Android-Launcher entscheidet, das
Spiel fragt auf Android nicht (Entscheidung des Nutzers). Dieselben Regeln wie auf dem Desktop
stehen in `UnfinishedBusiness.kt` (`campaignOf`, `modsFor`, `dataDir`, `hasMapsSlf`, `showChoice`;
Mod-ID ohne Groß-/Kleinschreibung) mit JUnit-Tests (`UnfinishedBusinessTest`). Der Reiter „Data“ hat
unter dem Spielordner den Abschnitt „Unfinished Business“: den UB-Ordner (sobald ein Spielordner
gesetzt ist, auch ohne UB-Daten), „Choose“ und „Use Data-UB“ (schreibt `""`, das das Spiel als nicht
gesetzt liest). Die Auswahl des Spiels erscheint, wenn ein UB-Ordner gefunden wird oder die Mod beim
Laden in `ja2.json` stand, und bleibt sichtbar, solange UB gewählt ist; so führt immer ein Weg zurück
zu JA2. Fehlt bei gewähltem UB der Ordner oder `MAPS.SLF`, warnt der Launcher mit dem geprüften
Ordner („Cancel“ als positiver Knopf, „Continue“ startet, wie `checkForDataDir`). Abweichung vom Plan
(Entscheidung 6): Der Abschnitt mit dem UB-Ordner erscheint, sobald ein Spielordner gesetzt ist, auch
für reines JA2 (Frage an den Nutzer in naechste-schritte.md). Abweichung vom
Plan: Ist `unfinished_business_dir` gesetzt, aber kein Ordner, gilt der UB-Ordner als nicht gefunden
und `Data-UB` wird nicht versucht, wie im Spiel (`EngineOptions::unfinished_business_data_dir`); sonst
sagte der Launcher „gefunden“, und das Spiel bräche ab. Test `dataDirOptionThatIsNoFolderIsMissing`.
`mods` bleibt leer (`null`), solange `ja2.json` keine Mods hat und kein Spiel gewählt wurde: Der
Launcher von reinem JA2 schreibt dann kein `"mods": []` dazu. Touch, Videos und Mod brauchen keinen
Android-Code (die Mod liegt als `assets/mods/unfinished-business` im APK). Das APK ist ein Debug-APK
(Entscheidung des Nutzers: kein signiertes Release-APK). Android Lint läuft in der CI nicht, nur
`assembleDebug` und `testDebugUnitTest`. Die Fehlerprüfung nach dem Start fängt wie bisher nur den
direkten Weg zum Spiel, nicht die Wege über die Knöpfe „Continue“ der Dialoge (JA2, unverändert).
Lokal gibt es weder SDK noch Emulator: Das Layout hat niemand gesehen.

**macOS und clang** (4d1a4029d; Entscheidung 7). Kein mac-eigener Code: derselbe Launcher (FLTK aus
Homebrew), das Bundle enthält `mods`. Job `mac` (nur von Hand mit `macos` an) hängt nach dem Build
das `.dmg` ein (`hdiutil attach -nobrowse -readonly`, Aushängen per `trap`), prüft `JA2
Stracciatella.app`, das Startskript `Contents/MacOS/JA2 Stracciatella`, `ja2` und `ja2-launcher` unter
`Contents/Resources` und diesen Ordner mit `tools/check-package.sh`. Seit Etappe 7 (Abnahme) warnt er
nur, wenn das Startskript kein Ausführrecht hat (`ja2-startup.sh` ist in git `100644`; ob CPack `+x`
setzt, ist ungeprüft), und scheitert nur, wenn es fehlt. `otool -L` von `ja2` und `ja2-launcher` warnt
bei jeder Bibliothek außerhalb von `/usr/lib` und `/System`, die nicht als Datei in der App liegt:
`@executable_path/` und `@loader_path/` werden zum Ordner des Programms aufgelöst, `@rpath/` über die
`LC_RPATH`-Einträge aus `otool -l` (etwa `@executable_path/../Frameworks`); ein Eintrag außerhalb
der App (etwa `/opt/homebrew/lib`) zählt nicht. FLTK aus Homebrew führt zu dieser Warnung; dann
startet der Launcher nur auf einem Mac mit `brew install fltk@1.3`. Reines JA2 linkt genauso, daher
nur eine Warnung. Geprüft nur unter Linux mit nachgebildetem `hdiutil` und `otool` (gutes Bundle,
Startskript ohne Ausführrecht, fehlendes Startskript, `@rpath` innerhalb, außerhalb und ohne
`LC_RPATH`, Homebrew-Pfad), auf macOS nie gelaufen. Ungeprüft auf dem Runner: der Bau mit
Apple-clang, der Pfad `Contents/Resources`, der Name des `.dmg` (`…_arm64.dmg` bzw. `…_x86_64.dmg`),
die Bash 3.2 von macOS mit `check-package.sh`, der Start der App (Gatekeeper, FLTK). `.ci/ci-setup.sh`
installiert für `mac` auch `google-cloud-sdk`, obwohl `ub-ci` nichts hochlädt (kostet Minuten, die
`.ci`-Skripte bleiben unverändert).

clang-22 (lokal, `-fsyntax-only -Werror=narrowing -Wshorten-64-to-32`, Befehle aus
`compile_commands.json`, Header mit den Flags ihrer `.cc`) über die 7 seit 304eb1266 geänderten
Dateien (`UB_Launcher.{h,cc}`, `UB_Launcher_unittest.cc`, `src/launcher/{Launcher,StracciatellaLauncher}.{h,cc}`):
ohne Befund. Über alle 315 `.cc`/`.h`, die der UB-Branch gegenüber `ios-port` ändert: kein
Narrowing-Fehler, 42 Warnungen `-Wshorten-64-to-32` in 17 Dateien. 4 davon in UB-Zeilen, behoben
(`static_cast`: `SDL_GetTicks()` ist in SDL3 `Uint64` in `SelfTest_EndGame.cc` und `SelfTest_Game.cc`,
`std::count_if` gibt `ptrdiff_t` in `SelfTest_PowerPlant.cc` und `UB_MainQuest.cc`). Die übrigen 38
sind JA2-Code (`Strategic_AI.cc` 24, `Cinematics.cc` 3, `SaveLoadScreen.cc`, `Strategic_Mines.cc`,
`Interface_Dialogue.cc` je 2, `DefaultContentManager.cc`, `GameInitOptionsScreen.cc`,
`Creature_Spreading.cc`, `Message.cc`, `sgp/Timer.h` je 1), nur Warnungen, `-Wshorten-64-to-32` ist
auf keiner Plattform an; nicht geändert, nichts für `ios-port`. `pl_mpeg.c` mit `clang-22 -Wall -Wextra
-Wshorten-64-to-32` ohne Fehler, 2 Warnungen in `pl_mpeg.h` (Fremdcode), `MpegVideo.cc` und sein Test
ohne Befund. Damit ist die Grenze „iOS: pl_mpeg mit clang“ aus Etappe 3d für clang unter Linux
erledigt; mit dem iOS-SDK (Apple-clang, `-target arm64-apple-ios`) bleibt nur die CI. Ein Linux-Build
mit clang 22 baut ohne Warnung in JA2- oder UB-Code (nur zwei in Fremdcode: lua `lundump.c`
`-Wstring-plus-int`, gtest `-Wcharacter-conversion`).

**CI** (c60db8161, b715ebf23, 22bb08bda, caf4b6c54, 3330469f7). Eigener Workflow
`.github/workflows/ub-ci.yml`, nur auf dem UB-Branch; `github-ci.yml` und die `.ci`-Skripte bleiben
unverändert, so gibt es beim Merge von `ios-port` keine Konflikte. Jobs und Auslöser stehen im README
unter „CI“. Abweichungen von `github-ci.yml`, jede wegen eines Fehlschlags:

- setup-sdl cacht den SDL-Build nur nach OS und Architektur; der Cache von `master` stammt von
  ubuntu-24.04 (glibc 2.39) und linkt auf ubuntu-22.04 nicht. Behoben mit `discriminator:
  ub-<runner>`. Upstream hat das mit Linux auf ubuntu-24.04 gelöst (PR #2598); `github-ci.yml` auf
  `ios-port` bekommt die Lösung mit dem nächsten Merge von `master`.
- Die Adoptium-API (Temurin) war am 24. Dezember 2026 offline (Sicherheitsvorfall); Android nimmt
  JDK 18 von Zulu. `github-ci.yml` hat dasselbe Problem, solange die API offline ist.
- sccache 0.5.4: Ohne Cache brachen die ersten Compiler des Android-Builds beim gemeinsamen Start des
  Servers ab; der Server startet jetzt vorher (`SCCACHE_IDLE_TIMEOUT=0`).
- Linux baut wie `github-ci.yml` mit gcc 10 (`TARGET_GCC_MAJOR_VERSION: 10`), nicht gcc 11 wie im
  Plan vermutet.

`lint` prüft mit Rust 1.85.1 (`min-rust-version`). Lokal gibt es nur Rust 1.100: `cargo fmt` ist dort
grün, `cargo clippy` meldet 14 Fehler fast nur in JA2-Code (`collapsible_if` mit let-chains, die
1.85.1 nicht kann, `cmp_owned`, `needless_borrow`, `question_mark`, `identity_op`), mit 1.85.1 in der
CI grün. Ein `rust-version = "1.85.1"` in den `Cargo.toml` schaltete die let-chain-Vorschläge ab, wäre
aber eine JA2-Änderung (Vorschlag für `ios-port` oder Upstream). clippy 1.85.1 fand einen Fehler in
UB-Testcode (`field_reassign_with_default` in `ja2_json.rs`, b715ebf23). Grenze: Rust-Code unter
`#[cfg(windows)]` (der Test `unfinished_business_dir_windows_path_is_found`) prüft clippy nicht, weil
`lint` nur für Linux läuft; unter wine wird er übersetzt und ausgeführt, aber nicht gelintet.

**Paketprüfung** (Entscheidung 8, `tools/check-package.sh`, Test `check-package` in
`tools/selftest.sh`, im Job `lint`). Die Prüfung scheitert ohne `mods/unfinished-business/manifest.json`,
bei einer Datei in der Mod, die nicht auf `.json` oder `.lua` endet, und bei Originaldaten: `.bik`,
`.smk`, `intro.mpg`, `missileending.mpg`, alles in einem Ordner `Data-UB`, eine `.slf` außer
`editor.slf` (bauen Release-Builds) und `empty.slf` (Testdaten). Namen ohne Groß-/Kleinschreibung.
Läuft mit der Bash 3.2 von macOS (nur gelesen, keine Bash 3.2 lokal). Seit der Abnahme entfernt sie
die Leerzeichen, mit denen `wc` von BSD (macOS) die Zahl der Dateien auffüllt. AppImage, ZIP und APK
der CI sind in Ordnung, das Bundle von macOS ist ungeprüft (kein Lauf).

**Behebungen im UB-Code:** `ub_data_dir_ignores_case` unter Windows (ee50a6a01), clippy in
`ja2_json.rs` (b715ebf23), 4 Warnungen `-Wshorten-64-to-32` in UB-Zeilen (4d1a4029d). JA2-Fehler unter
„Fehler von JA2, hier behoben“ (oben in den Grenzen).

**Abnahme** (466f0420e und der Commit mit diesem Absatz). Lokal unter Linux: voller Build mit gcc 16
ohne neue Warnung (die eine in `Quest_Debug_System.cc` ist älter), `ja2 -unittests` 363/363,
`cargo test --workspace` 128 bestanden und 1 ignoriert, `cargo fmt --check` grün. Jede seit 304eb1266
geänderte `.cc` (8) übersetzt mit gcc und mit clang 22 mit `-fsyntax-only -Werror=narrowing` ohne
Befund (die Launcher-Dateien mit den Befehlen des Launcher-Builds). `ja2-launcher -help` (Build mit
`LOCAL_FLTK_LIB`) endet mit 0. Alle Selbsttests aus der Liste im README: 76 mit UB (darunter
`restart`, `ub-data-missing`, `ending-missing`, `helicrash`, `migration`), 49 mit `-` (darunter `load`
mit einem vorhandenen JA2-Spielstand, `ub-data-missing` und `check-package`) und die 13 Touch-Läufe
(darunter `restart`), alle bestanden ohne Wiederholung, auch `firstbattle` mit und ohne UB. In der
CI: UB CI 51717132861 auf 466f0420e grün: `Linux` (363 Unit-Tests, `cargo test`, AppImage in Ordnung),
`Linux mingw64` (unter wine 363/363 und `cargo test`, ZIP in Ordnung), `Android` (JUnit 21/21:
`UnfinishedBusinessTest` 13, `Ja2JsonFileTest` 8; APK in Ordnung), `lint` (`check-package`, `fmt`,
`clippy` mit 1.85.1). `mac` übersprungen und `ios.yml` nicht gestartet: Nach Task 5 wurde kein
Versuch gemacht, weil der Fork seit dem 23. Dezember 2026 keine macOS-Runner bekommt (Entscheidung
des Nutzers: auf Januar warten, kein Lauf von selbst).

## Etappe 6: iPad

Die iPad-Version des UB-Branchs enthält JA2 und UB in einer App
([Plan](../superpowers/plans/2026-12-24-unfinished-business-stage-6.md), e5f5241e4..6ed95f5b3, der
Commit 1721dba85 für die Startfrage und der Commit mit diesem Absatz). Vorher wurde `ios-port` in den
UB-Branch gemergt (25ecae1a6, Entscheidung des Nutzers vom 22. Dezember 2026). `ios-port` selbst
bleibt ohne UB. Abgenommen ist die Etappe unter Linux ohne Fenster; die Prüfung auf dem iPad macht
der Nutzer (siehe [naechste-schritte.md](naechste-schritte.md)).

**Startfrage** (e5f5241e4, nachgeschärft in 1721dba85). Das iPad hat keinen Launcher
und keinen Weg, `ja2.json` zu bearbeiten. Deshalb fragt die App beim Start, welches Spiel laufen soll:

1. **Wann:** `UB::ChooseStart(Ordner da, Mod in ja2.json)`. Ist der UB-Ordner da und die Mod nicht in
   `ja2.json`, fragt die App. Steht die Mod in `ja2.json`, startet UB ohne Frage, wie auf dem Desktop.
   Ohne Ordner und ohne Mod startet JA2 ohne Frage, und nichts ändert sich. Gefragt wird bei jedem
   Start. Die Wahl wird nicht gespeichert, `ja2.json` wird nie geschrieben; die Mod gilt nur für
   diesen Lauf (`EngineOptions_pushMod` vor dem Bau des Content-Managers, in
   `UB::ApplyStartChoice`).
2. **Ordner:** `unfinished_business_dir` aus `ja2.json`, sonst `Data-UB` im Spielordner (auf dem iPad
   im Ordner der App), Groß- und Kleinschreibung egal. Geprüft wird nur, dass es ein Ordner ist. Ob
   darin UB liegt, prüft wie bisher erst das VFS. Wählt der Spieler UB bei falschem oder leerem
   Ordner, kommt die zweisprachige Meldung „Unfinished Business data not found … / Keine Daten von
   Unfinished Business …“ mit dem geprüften Ordner im Fehlerdialog. Seit die Wahl gemerkt wird (siehe unten), kommt die
   Meldung bei jedem Start, bis der Spieler in der Einstellungen-App JA2 wählt oder `Data-UB` umbenennt. Fehlt der Ordner, steht der geprüfte Pfad im Protokoll („No Unfinished Business data
   folder at …“).
3. **Die Frage:** `SDL_ShowMessageBox` vor `SDL_Init`, Titel „JA2 Stracciatella“, Text „Which game do
   you want to play? / Welches Spiel möchtest du spielen?“ (beide Sprachen, wie die Meldung zu
   fehlenden Daten), Knöpfe „Jagged Alliance 2“ (Standard für Return und Escape) und „Unfinished
   Business“. Jede andere Antwort, auch ein Fehler von `SDL_ShowMessageBox`, ist JA2. Die Wahl steht
   im Protokoll („The player chose …“).

Die Entscheidung ist gewöhnlicher Code auf allen Plattformen (`UB_Startup`, Unit-Tests `UBStartup.*`,
auch mit `unfinished_business_dir` auf einen fehlenden und einen vorhandenen Ordner). Nur der Aufruf
in `SGP.cc` und dessen `#include` stehen unter `SDL_PLATFORM_IOS`.

**Wahl merken** (nach Etappe 7, Entscheidung des Nutzers vom 25. Dezember 2026). Die App fragt nur
noch beim ersten Start und merkt sich die Antwort; Punkt 1 und 3 oben gelten so nicht mehr ganz:

- `UB::ChooseStart(Ordner da, Mod in ja2.json, gemerkte Wahl)`: Die Mod in `ja2.json` gewinnt (UB),
  ohne Ordner startet JA2, sonst die gemerkte Wahl, und ohne gemerkte Wahl („ask“) kommt die Frage.
  Ist UB gemerkt, aber `Data-UB` weg, startet JA2 ohne Frage und die gemerkte Wahl bleibt; sie gilt
  wieder, sobald der Ordner zurück ist (so verhält sich die App wie vor der Wahl, ohne dass ein
  umbenannter Ordner die Wahl löscht).
- Nach der Frage merkt `UB::ApplyStartChoice` die Antwort. Lässt sich die Frage nicht stellen
  (Fehler von `SDL_ShowMessageBox`) oder kommt ein unbekannter Knopf zurück, startet JA2, und nichts
  wird gemerkt, die Frage kommt beim nächsten Start wieder.
- Gemerkt wird in den Einstellungen der App (`NSUserDefaults`, Schlüssel `ub_campaign`, Werte `ask`,
  `ja2`, `ub`) über CoreFoundation (`CFPreferencesCopyAppValue`/`CFPreferencesSetAppValue`/
  `CFPreferencesAppSynchronize`) in `UB_Startup_ios.cc`, das nur für iOS gebaut wird. Lesen und
  Schreiben der Werte (`UB::StoredChoiceFromValue`, `UB::SettingsValueOf`) und die ganze Entscheidung
  sind gewöhnlicher Code mit Unit-Tests; unbekannte Werte gelten als „ask“. `ja2.json` wird weiter
  nie geschrieben.
- Die Einstellungen-App zeigt den Eintrag „JA2 Stracciatella“ → „Spiel“/„Game“ aus
  `cmake/ios/Settings.bundle` (Auswahl „Beim nächsten Start fragen“, „Jagged Alliance 2“,
  „Unfinished Business“, deutsch und englisch). Ein Wechsel gilt ab dem nächsten Start der App. Der
  Workflow `iOS` prüft die Dateien mit `plutil -lint`. Auf einem Gerät und mit einem Lauf der CI
  noch nie geprüft (kein macOS-Runner).

**Rust:** `EngineOptions::unfinished_business_data_dir()` ist die eine Stelle, die den UB-Ordner
bestimmt. Das VFS (`add_unfinished_business_layers`) und die C-API
(`EngineOptions_hasUnfinishedBusinessDir`, `EngineOptions_getUnfinishedBusinessDataDir`) benutzen
sie, beide sind sich also über den Ordner einig. `EngineOptions_setUnfinishedBusinessDir` braucht
nur der Unit-Test. Die Mod-Kennung steht als `UB::MOD_ID` in `UnfinishedBusiness.h`.

**Spielstände:** JA2 und UB teilen auf dem iPad den Ordner `Stracciatella/SavedGames`. Schnell- und
Autospeicher sind seit Etappe 1 getrennt (`UBQuickSave`, `UBAuto01` …), die gewöhnlichen Plätze teilen
sich beide Spiele. Das jeweils andere Spiel lehnt einen Spielstand mit der vorhandenen Meldung ab
(`GetLoadRefusal`, im Ladebildschirm ein Fenster mit OK). Die Liste kennzeichnet die Spielstände
nicht nach Spiel (Frage an den Nutzer). Der Ladebildschirm wählt beim Öffnen den neuesten Spielstand
vor; das kann einer des anderen Spiels sein, „Laden“ bringt dann die Ablehnung. Kein neuer Schlüssel,
kein neuer Zustand: `UB::STATE_VERSION` bleibt 15, die Mod 0.15.0 (`git diff 25ecae1a6 -- src/game`
zeigt keinen neuen Schlüssel unter `ub.`, `migration` ist grün).

**Optionen:** `Ja2.set` (Optionen, Lautstärken, Merker der Zwischenszenen, letzter Speicherplatz, der
Schalter „alle Hilfen ausblenden“) teilen sich JA2 und UB im selben Ordner, auf dem iPad also auch.
Eine in UB geänderte Option gilt in JA2 und umgekehrt. Alles darin ist JA2-eigen, UB hat keine eigene
Option, nichts davon stört ein Spiel. Ob geteilte Optionen gewollt sind, ist eine Frage an den
Nutzer. Welche Hilfebildschirme gesehen sind, steht nicht in `Ja2.set`, sondern im Spielstand.

**Touch-Modus der Selbsttests** (49b5908fc, 1b1545b77). `SELFTEST_TOUCH=1 tools/selftest.sh …` setzt
`JA2_SELFTEST_TOUCH=1`. Dann ist jede Eingabe an den geprüften Stellen ein Fingertipp
(`FingerDown`/`FingerUp`) in die Mitte des Knopfs oder der Fläche, statt einer Taste, eines direkten
Rückrufs oder einer gesetzten Antwort des Meldungsfensters, und eine Taste lässt den Test scheitern
(„touch only: the test pressed key …“). Ohne `SELFTEST_TOUCH` laufen alle Tests wie vorher. Sprüche
werden auch im Touch-Modus übersprungen (`QuietFaces()`). Die UB-eigenen Bildschirme, ihr Weg per
Tipp und das Ergebnis im Abnahmelauf:

| Bildschirm | Test | Per Tipp | Ergebnis |
|---|---|---|---|
| Hauptmenü von UB | `mainmenu` | „New Game“ | grün, die Optionen eines neuen Spiels erscheinen |
| Absturzvideo | `helicrash` | Intro-Bildschirm nach 700 ms | grün, das Video endet (auch der MPEG-Weg: `SmkCloseFlic` schließt ihn) |
| Absturz, Aufstehen | `crashscene` | Sichtfeld, Speichern und Laden der Touch-Leiste, solange jemand liegt; nach dem Aufstehen Laden | grün: keine Meldung, kein anderer Bildschirm, kein `UBQuickSave`; danach fragt Laden, „Nein“ lässt die Taktikansicht |
| Jerrys Meldung (Antenne) | `crashscene`, `Land()` | OK | grün, die Meldung schließt, Jerrys Gespräch folgt |
| Jerry auf der Karte | `jerrymap` | Laptop über den Ausschalter verlassen | grün; Speichern und Laden mit dem, was Alt+S/Alt+L aufrufen (nicht Gegenstand der Prüfung) |
| Kaputter Laptop, Sender bei Betty | `laptopquest` | OK auf Karte und Handelsbildschirm, Ware und „Fertig“ im Handelsbildschirm, Ausschalter | grün |
| Gebühr, „kann nicht zahlen“ (Biggens) | `recruit` | Ja/Nein/OK, Gesprächsmenü, Untertitel | grün, die Boxen kommen nacheinander, Antworten wie ohne Touch |
| Tex, Manuel | `tex`, `recruit` | Gesprächsmenü | grün |
| „Jemand anderes im Sektor“ | `quotes` | OK, Handelsbildschirm | grün |
| Morris' Notiz | `controlpanel` | OK | grün, das Schaltpult ist offen (`morris` selbst hat keine Eingabe) |
| Schaltpult, Raketenschalter | `controlpanel`, `missileswitch` | Ja | grün, das Ende beginnt |
| Abschied, Laptop am Ende, Abspann | `ending` | Gesicht, Mail-Hinweis, Ausschalter, „Credits“ im Hauptmenü, Abspann; Sichtfeld, Speichern und Laden der Touch-Leiste während des Endes | grün, keine Meldung, kein Lade- oder Speicherbildschirm, kein Schnellspeicher während des Endes |
| Ablehnung eines fremden Spielstands | `restart` | „Load Game“, Platz, Laden, OK der Meldung | grün, die Meldung schließt, der Ladebildschirm bleibt |
| Ladebilder der Treppen | `complexwalk` | keine Eingabe | nur Anzeige, nicht im Touch-Lauf |

Im Touch-Modus nicht geprüft, weil es nur Tasten betrifft: in `ending` Strg+L in der Wartezeit und in
der ersten Abschiedszeile, LEERTASTE, ESC und RÜCKTASTE in der ersten Zeile, LEERTASTE und ESC auf dem
Intro-Bildschirm; in `crashscene` M, Alt+S, Alt+L und O. An ihrer Stelle tippt der Test auf die
Touch-Leiste. Als Vorbereitung, nicht als geprüfte Eingabe, bleiben direkte Aufrufe: `DeleteTalkingMenu()`
schließt das Gesprächsmenü (das Schließen per Tipp ist ungeprüft), `SetPendingNewScreen` öffnet Laptop
und Karte, und `Land()` startet die Reise ohne Eingabe, wenn das Video kaputt ist oder mehr als sechs
Söldner dabei sind; sonst mit einem Tipp auf „Zeitraffer schneller“ der Karte. `tex` wartet im
Touch-Modus, bis die Einträge des Gesprächsmenüs freigeschaltet sind (`RenderTalkingMenu` schaltet sie
erst beim Zeichnen nach der Eingabe frei; ein Spieler sieht sie bis dahin schattiert, kein Spielfehler).
Dass ein Tipp auf einen Knopf einer Box nicht auf das Sichtfeld durchgeht, prüft kein Test eigens; die
Abläufe danach (nächste Box, Antwort) kommen wie ohne Touch-Modus.

**Neustart** (686a50311, 382aee512). Der Fall `restart` in `tools/selftest.sh` startet vier Prozesse
mit einem `HOME`, wie das iPad mit einem Spiel- und einem Speicherordner: JA2 `restart-save`, UB
`restart-save`, JA2 `restart-load`, UB `restart-load`. Auch die JA2-Läufe tragen
`unfinished_business_dir` in `ja2.json` (wie ein `Data-UB` neben `Data`). Kein Spielfehler: JA2 lädt
keinen UB-Spielstand, UB keinen von JA2; Speichern der Touch-Leiste schreibt nur den eigenen
Schnellspeicher (der des anderen Spiels behält Zeit und Größe), Laden der Touch-Leiste findet nur den
eigenen. Ohne Touch-Modus lädt `restart-load` direkt, mit Touch-Modus über das Hauptmenü, den Platz
und den Knopf zum Laden. Was der Test dafür braucht:

- **JA2 mit acht Söldnern:** Der Hubschrauber braucht etwa 70 s Echtzeit, bis alle abgesetzt sind und
  er fort ist; so lange ist die Oberfläche gesperrt, und Speichern der Touch-Leiste tut nichts (reines
  JA2). `restart-save` wartet darauf, `restart` dauert so etwa 2¼ Minuten. JA2 wird danach mit einer
  eigenen Prüfung geprüft (Sektor A9, acht Söldner, keine Mod, kein Zustand von UB), weil
  `CheckArrival()` den Einsetzcode des Hubschraubers erwartet.
- **Eine Spielstunde nach dem Laden in UB:** Der Angriff auf die Absturzstelle um 7:10 wird vorher aus
  der Ereignisliste genommen, sonst käme der Vorkampfbildschirm.
- **Uhr:** Ein geladener Spielstand setzt `GetJA2Clock()` auf den Wert beim Speichern (anderer
  Prozess, auch vorwärts). Fristen über ein Laden hinweg laufen deshalb auf `SDL_GetTicks()`.
- **Hilfebildschirme:** Findet ein Start ein `Ja2.set` ohne „alle ausblenden“, zeigt jeder Bildschirm
  seine Hilfe beim ersten Mal wieder, bei jedem Neustart, auch in reinem JA2. Ein Tipp schließt sie.
  Nur der Weg des Tests zur Landung (`Land()`) tippt sie nicht weg; `restart` überspringt sie deshalb.
  (Der Commit-Text von 686a50311 nennt als Grund „Ja2.set is shared“, das ist ungenau.)
- **Plätze im Ladebildschirm:** Ihre Lage steht im Test als Kopie der Konstanten aus
  `SaveLoadScreen.cc`; die Reihenfolge rechnet der Test nach (neueste zuerst) und scheitert bei
  gleicher Zeit zweier Spielstände.
- **Ablehnung ohne Touch-Modus:** Dann prüft `restart-load` die Ablehnung nur über die Ausnahme von
  `LoadSavedGame` im Hauptmenü (wie `CheckRefused`); die Meldung im Ladebildschirm (Text aus
  `GetLoadRefusal`, nur OK) prüft der Touch-Modus. Der Ladebildschirm per Taste ist in `saveload`
  geprüft.
- `saveload` und `migration` mit `-` scheitern wie bisher an „Unfinished Business is active“ (nur mit
  UB), `restart` mit `-` endet mit 77.

**UB-Änderung an JA2-Code** (b7e0dbc66, nur im UB-Branch, `ios-port` bleibt ohne): Die Touch-Leiste
schaltet „Save“ und „Load“ ab, solange mit UB das Ende läuft (`UB::IsActive() &&
UB::IsEndingUnderway()`): schattiert in `update()` und gesperrt in beiden Rückrufen, weil `update()`
erst nach der Eingabe des Bildes läuft. Vorher öffnete ein Tipp auf „Save“ im ersten Bild nach den
Abschieden die Meldung „kann jetzt nicht speichern“. Ohne UB ändert sich nichts.

**Behebungen:** Kein UB-Bildschirm und keine Stelle von JA2 brauchte für den Touch-Weg eine Behebung
im Spielcode, nichts kam auf `ios-port`. Neue Fehler von JA2 gibt es keine behobenen; einer ist offen
(Gesicht über der Touch-Leiste, siehe Grenzen).

**CI** (6ed95f5b3). Nur die Kopie von `.github/workflows/ios.yml` im UB-Branch baut zusätzlich bei
Pushes auf `feature/unfinished-business`; `ios-port` bekommt diese Zeile nicht. Das Artefakt heißt wie
auf `ios-port` (`JA2-Stracciatella-iOS`), die Läufe unterscheidet der Branch. Die IPA enthält außer dem
Spiel nur freie Dateien von Stracciatella und des Forks (`externalized`, `mods` samt der Mod
`unfinished-business` aus JSON und Lua, `unittests`), keine Daten von JA2 oder UB. An Binärdateien
liegen in `assets/unittests` nur `data/empty.slf` und die I.M.P.-Profile der Tests des
Original-Projekts und der eigene Testclip `video/testclip.mpg`. CMake musste dafür
nicht geändert werden: `copy_assets_dir_to_ja2_binary_after_build("mods")` gilt auch auf iOS. Ein
iOS-Configure ließ sich lokal nicht ausführen (kein Xcode), die Paketierung ist durch Lesen geprüft.
Stand am 24. Dezember 2026: GitHub hat seit dem 23. Dezember keine macOS-Runner frei. Zwei Läufe von
Hand auf dem Stand des Branchs auf GitHub (ff8486476, noch ohne Etappe 6), 51592505121 mit
`macos-15-intel` und 51595505964 mit `macos-15`, endeten nach 15 Minuten mit „The job was not
acquired by Runner“, wie alle Läufe auf `ios-port` seit dem 23. Dezember. Eine IPA mit UB gibt es
noch nicht. Der Bau startet mit dem Push des Branchs, sobald ein Runner frei ist; danach prüfen, dass
er durchläuft (Exit-Code, nicht nur „completed“) und dass `ls "$APP"` im Schritt „Package IPA“ den
Ordner `mods` mit `unfinished-business` zeigt. Bis dahin bleibt die Grenze „iOS: pl_mpeg mit clang“
aus Etappe 3d offen; geprüft ist hier nur gcc mit `-Werror=narrowing`.

**Hauptmenü auf iOS** (offener Punkt aus 5g, geschlossen): `ios-port` ordnet das Hauptmenü nicht
eigens an. Das iPad läuft mit der Auflösung aus `ja2.json` (Standard 640×480) im Vollbild, das Bild von
UB füllt sie wie das von JA2. Bei größerer Auflösung sitzt es wie das JA2-Bild zentriert. Kein Code.

**Abnahme unter Linux:** Voller Build ohne neue Warnung (die eine Warnung in `Quest_Debug_System.cc` ist
älter). Jede seit 25ecae1a6 geänderte C++-Datei (18) übersetzt mit `-Werror=narrowing`, `SGP.cc`
zusätzlich mit `-DSDL_PLATFORM_IOS`. `cargo test --workspace` grün, 352 Unit-Tests grün. Alle
Selbsttests aus der Liste im README: 76 mit UB (darunter `ending-missing`, `helicrash`, `restart`,
`ub-data-missing`), 48 mit `-` (darunter `load` mit einem vorhandenen JA2-Spielstand und
`ub-data-missing`) und die 13 Touch-Läufe (darunter `restart`), alle bestanden, ohne Fehlschlag und
ohne Wiederholung; auch `firstbattle` bestand mit und ohne UB.

**Grenzen.**

- **Die Startfrage lief nie wirklich:** Kein iOS-Gerät und keine iOS-Werkzeuge lokal, und unter Linux
  öffnet kein Test ein Fenster. Geprüft sind die reine Entscheidung (`UBStartup.*`) und dass `SGP.cc`
  mit `-DSDL_PLATFORM_IOS -Werror=narrowing` übersetzt (gcc, nicht clang). Auf dem iPad abzunehmen:
  Reihenfolge der Knöpfe (`SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT` ignoriert iOS vielleicht), Texte, die
  Wahl im Protokoll.
- **Falscher `Data-UB` auf dem iPad:** Wählt der Spieler UB bei leerem oder falschem Ordner, zeigt die
  App die Meldung im Fehlerdialog und endet danach mit `std::abort` (ein Absturzbericht), nicht mit
  `EXIT_FAILURE` wie bei fehlenden JA2-Daten. Das ist der Weg jedes schweren Fehlers in JA2
  (`TerminationHandler`), auch auf `ios-port`; ein eigener Weg nur für diesen Fall hätte die
  Fehlerbehandlung von JA2 auf iOS geändert und bleibt deshalb. `ub-data-missing` prüft den Weg unter
  Linux (Code 134 oder „Game has been terminated“ im Protokoll, beide Hälften der Meldung); dass der
  Dialog auf dem iPad erscheint, hängt am vorhandenen `ShowFatalErrorDialog` und ist dort abzunehmen.
- **Die Frage kommt vor `-help` und `-unittests`** (direkt nach dem Lesen der Einstellungen). Auf dem
  iPad ohne Bedeutung.
- **Ein Merken der Wahl** hätte seinen Platz in `UB::ApplyStartChoice` (ein zusätzlicher Parameter
  dort), `ChooseStart` bliebe. Frage an den Nutzer.
- **Annahmen der iPad-Anleitung**, auf dem Gerät zu bestätigen: Der Ordner der App heißt in der
  Dateien-App „JA2 Stracciatella“ (`CFBundleDisplayName`), die Videos werden in `Data-UB/intro`
  gefunden, bei falschem `Data-UB` endet die App nach der Meldung. Ob eine Neuinstallation Einstellungen
  und Spielstände behält, hängt vom Signierwerkzeug ab und steht nicht in der Anleitung.
- **Touch-Leiste nach dem Ende:** Dass Speichern und Laden der Leiste in einem neuen Spiel nach dem Ende
  wieder gehen, prüft kein Test (`IsEndingUnderway()` endet mit dem nächsten neuen oder geladenen
  Spiel, `ResetEnding()`).

## Etappe 5g: Reste der Priorität 2 und Aufräumen

Die letzten Spielregeln von UB gelten, und die Selbsttests laufen stabiler
([Plan](../superpowers/plans/2026-12-24-unfinished-business-stage-5g.md), e3d493094..76b4c99fc und
der Commit mit diesem Absatz). Neu ist das Modul `UB_Rules` mit reinen Funktionen für Zahlen und
Tabellen (Moral, Tarnung, Steine, Zivilisten, Zitate, Ventilator-Ton) und den Unit-Tests
`UBRules.*`. Die JA2-Dateien rufen es nur hinter `UB::IsActive()` auf. Ohne UB bleibt JA2
unverändert. Einzige Ausnahme ist `MakeCivHostile` (siehe „Fehler von JA2, hier behoben“). Damit
steht jede Zeile der Patch-Tabelle auf „erledigt“, „schon vorhanden“ oder „weggelassen“.

**Regeln.**

1. **Moral (PATCH016):** Mit UB kostet ein getöteter Zivilist −1 Moral (strategisches Ereignis,
   `Morale.c:44`), ohne UB weiter −5. *Berichtigt:* Die alte Zeile der Tabelle („Abzug ist −5 statt
   −1“) beschrieb den Fork vor 5g, nicht UB.
2. **Tarnung (PATCH163):** Mit UB nimmt die Tarnung um 3 je Stunde ab. Bei 3 oder weniger fällt sie
   auf 0, mit Meldung (`Strategic Merc Handler.c:1082`, Vergleichscommit 42c9279a). Ohne UB bleibt es
   bei 2. Getarnte Söldner (Tex, `CAMOUFLAGED`) sind wie bisher ausgenommen. *Berichtigt:* Die alte
   Zeile („2 statt 3“) und die Forschungsnotiz beschrieben den Fork.
3. **Moral der KI (PATCH139):** Mit UB ändert `CalcMorale` die Moral nach den Befehlen so:
   - nicht unter Feuer +1, Schock −1, dann der Atem wie in JA2
   - Leben über 75: +1
   - sonst unter 40: −1, unter 28: noch einmal −1 und höchstens `MORALE_WORRIED`

   Das „nicht unter Feuer +1“ von JA2 am Ende entfällt, die Begrenzung bleibt. In
   `DecideActionRed` versteckt sich ein hoffnungsloser Soldat mit +2 statt +1. Ein besorgter sucht
   mit −2 statt −1 und versteckt sich mit +2 statt +1. Den auskommentierten Block „verletzt/unter
   Feuer“ des Originals gibt es nicht, wie ausgeliefert.
4. **Steine (PATCH160):** Mit UB gilt für Steine (`ROCK`, `ROCK2`):
   - kein Sicherheitsabstand
   - die Sparregel für Würfe gilt nicht
   - Schaden nur auf dem Zielfeld
   - `EstimateThrowDamage` für Zivilisten: 10 unter 5 Feldern Abstand, sonst 100

   Ein Zivilist ohne Werfer und Granate nimmt einen Stein, aber nur, wenn sein Körper werfen und
   lobben kann (REGMALE, BIGMALE, STOCKYMALE, REGFEMALE; siehe „Fehler des Originals“). Folge:
   Zufällige Zivilisten von UB (Regel 5) werfen nie. Werfen können nur Zivilisten mit dem Körper
   eines Soldaten aus den Platzierungen der Karten. Eine Probe über alle 24 Karten fand 24 solche
   Zivilisten ohne Profil (in H11, I10 und I11); 6 in I10 und 5 in I11 tragen einen Stein, die anderen
   ein Kampfmesser. Feindlich gewordene Bürger von I10 und I11 können also werfen. Ein Soldat des
   Feindes nimmt nie einen Stein, wie in JA2.
5. **Zivilisten (PATCH144):** Ein Zivilist mit zufälligem Körper wird mit UB zu 20 % FATCIV, zu 40 %
   MANCIV und zu je 20 % MINICIV und DRESSCIV, nie zum Kind. Ohne UB gibt es weiter Kinder.
   *Weggelassen:* Die Umbenennung der Zivilgruppen 15 bis 18 ist nur ein Name im Quelltext. Das
   Ereignis „Meinung der Städte“ gibt es im Fork nicht.
6. **Zitate der Zivilisten (PATCH150):** Ein Zivilist, der kein Soldat des Feindes ist, sagt mit UB
   nur Zitate aus 40 bis 43. Je 14 Einträge stehen in `civ40.edt` bis `civ43.edt` der UB-Daten.
   - 43: neutral
   - 40: feindlich, mit dem Körper eines Soldaten (REGMALE, REGFEMALE, BIGMALE)
   - 42: sonst verletzt
   - 41: sonst feindlich

   Es gibt keine Hinweise, keine Sektordateien, kein Kauern und keine Bettler. Soldaten des Feindes
   (Drohung, verletzt, Elite, Verwaltung) und JA2 ohne UB bleiben bei ihrer Tabelle. Wie im Original
   sagt auch Miliz oder eine Figur mit Profil eins der Zitate 40 bis 43, falls sie je
   `StartCivQuote` erreicht. Das Textfenster blockiert die übrige Eingabe nicht, auch auf Touch
   nicht.
7. **JA2-Figuren in UB-Plätzen (PATCH107 de653828, PATCH019):** Neu hinter `!UB::IsActive()` sind nur
   zwei Stellen:
   - `MakeCivHostile`: Stogie, Manuel, PGMALE4 und Gaston (in JA2 Ira, Dimitri, Miguel, Carlos)
     werden wie jeder Zivilist gegen den Spieler feindlich, nicht gegen beide Seiten.
   - `NPC_ACTION_BOOST_TOWN_LOYALTY`: UB hat keine Loyalität. Das Original bricht dort für jede
     Figur ab (`Assert(0)`).

   Alle anderen Stellen waren schon abgesichert oder wirken in UB nie, siehe die Tabelle unten. Den
   Abschnitt PATCH107 672d4983 deckt diese Prüfung mit ab. PATCH019 ist seit 4a erledigt.
8. **Abgang (PATCH154):** Geht ein Söldner, kommt mit UB kein Fenster, wie ausgeliefert
   (`Merc Contract.c:1195-1230`). Seine Ausrüstung bleibt in seinem Sektor
   (`MercDepartEquipmentBoxCallBack(MSG_BOX_RETURN_OK)`), danach sind Pause und Sperre frei. Damit
   entfällt auch der Knopf „Vertrag verlängern“ dieses Fensters. Die Fragen nach Omerta und Drassen
   kommen ohnehin nie, denn `equipment_shipment` ist aus. Die Rückfallmeldung für Söldner ohne
   Profil bleibt, denn jeder Söldner von UB hat ein Profil.
9. **Ventilator-Ton (PATCH006, Rest):** `sounds/powergenfan.wav` spielt wie im Original als
   ortsfestes Positionsgeräusch:
   - in J13 auf Feld 10979, nur bei laufendem Ventilator; beim Anhalten verstummt er, beim Anlaufen
     ist er wieder da
   - in J14-1 auf 19749, bei laufendem *und* angehaltenem Ventilator
     (`HandleFirstPartOfTunnelFanSound`); der Ventilator läuft wieder an, sobald niemand in J13 ist
   - nach dem Sprengen nirgends

   Ortsfeste Geräusche haben mindestens Lautstärke 5 (`Sound Control.c:1094-1101`), damit der
   Ventilator immer zu hören ist. JA2 kennt diese Art nicht, seine eigenen Geräusche behalten ihre
   Lautstärke. `Sound_Control` hat dafür neu Positionsgeräusche aus einer Datei
   (`NewPositionSndFromFile`), ohne Soldat. JA2 benutzt sie nicht. `UB::UpdateFanSound()` läuft
   nach jedem Wechsel des Zustands, nach dem Laden jeder Karte und in `TrashWorld`, auch vor dem
   Laden eines Spielstands. So ist der Ton nie im Spielstand und spielt nie doppelt.
   *Berichtigt gegenüber dem Plan:* Entscheidung 9 hielt den Ton bei angehaltenem Ventilator in J14-1
   für einen Fehler des Originals. Das Review von Task 3 zeigte, dass er gewollt ist (afd96538f).
10. **Detail-Platzierungen (PATCH127, Rest):** Mit UB nimmt `PrepareEnemyForSectorBattle` ganz am
    Anfang jedem Platz des Feindteams seine Detail-Platzierung, wenn der Sektor je befreit war
    (`UB::WasSectorLiberated`), auch im Untergrund (`Ja25 Strategic Ai.c:2609-2642`). Kehren Gegner
    zurück, kommen sie als gewöhnliche Soldaten. Das betrifft nur die geladene Liste, nichts
    Gespeichertes. Die JA2-Regel `StripEnemyDetailedPlacementsIfSectorWasPlayerLiberated` bleibt
    daneben unverändert. Erledigt damit Entscheidung 7 von 3b.
11. **Tileset (offener Punkt aus 4a und 4b):** Wie im Original (`worlddef.c:454-475`) nimmt mit
    UB-Tilesets eine Karte mit JA2-Tileset (unter 50) fehlende Bilder aus Tileset 0 und nur
    `SPECIALTILES` aus 50 (`UB::FallbackTileset`). Alle anderen Karten nehmen weiter 50. Das betrifft
    I13-1 und J13-1. Dort zeigen Gegenstände mit den Waffenbildern 50 bis 59 und den P1ITEMS-Bildern
    138 bis 144 jetzt wie im Original das erste Bild ihrer Gruppe, und P2ITEMS hat 43 Bilder.
    Ersetzt die Grenze „Tileset 1“ unter „Etappe 4b“.
12. **Automatische Berechnung (PATCH108):** Den Vorteil von 21 gibt es seit 442078037 nicht mehr,
    `UB::IsAutoResolveForbidden` seit 06e60d977. Neu ist der Fall „die angreifende Gruppe ist die des
    Spielers“ (`gpBattleGroup->fPlayer`). Im Spiel sieht man ihn nicht: Mit UB bekommt ein Angriff
    des Spielers schon `ENTERING_ENEMY_SECTOR_CODE`, und das sperrt die Berechnung bereits. Er ist nur
    eine Absicherung wie im Original. `fForceRetreatButtonToBeDisabled` benutzt auch das Original
    nicht.

**Nur geprüft, dann erledigt** (Task 5):

- **PATCH061** (umbenannte Dateien): Jede Datei mit eigenem Namen von UB (`*25*`, `JA25*`,
  `NOLAPTOP.EDT`) wird gelesen, siehe die Zeile der Tabelle. Neu in 5g:
  - `RIS25.EDT`: Enricos Akte im Programm „Dateien“ des Laptops hat mit UB 39 Absätze, die Karte
    `traconamap.sti` und keine Familienbilder (`Laptop/files.c`). Vorher las der Fork `RIS.EDT` von
    JA2. Der Name kommt aus `UB::DataFile` (6f75d9fee, 5183a0229); das gehört zu PATCH017 (4f585617),
    der nicht in der Tabelle steht.
  - Drei Bilder von UB ohne „25“ im Namen (76b4c99fc):
    - Das Hauptmenü zeigt mit UB nur `interface/mm24background.sti` (640×480, bei
      `STD_SCREEN_X/Y`), ohne Hintergrund und Logo von JA2. Die Knöpfe bleiben.
    - Die Karte zeigt `interface/powergenicon.sti` in J13, sobald J13 einmal geladen war
      (`uiTimeCurrentSectorWasLastLoaded`), nur an der Oberfläche.
    - Der neue Ladebildschirm `UPSTAIRS` (`ls_upstairs.sti`) steht am Ende von
      `loading-screens.patch.json`. Hinauf nach K15-1, K15-2 oder L15-2 kommt die Treppe, hinab
      nach K15-1, K15-2 oder L15-3 der Keller (`ls_basement.sti`), sonst die Zuordnung der Mod
      (`Loading Screen.c:285-345`). Die Richtung merkt sich `AllMercsWalkedToExitGrid` bis zum
      Ladebildschirm, sie wird nicht gespeichert.

  Unbenutzt mit Grund bleiben `PROEDIT25.EXE` (ein Editor) und `JA25UPDATEBASE.STI` (nur im
  Bildschirm für den Import, der entfällt).
- **PATCH096:** UB hat nur die Quests 23 bis 26, die Ereignisse 79 bis 83 und die Fakten 400 bis
  424, alle da.
- **PATCH128 a9715356:** Mails beim Start, in den Sektoren, nach der Laptop-Quest samt
  Beförderungen und „Verstanden“, am Ende. Enricos Fortschrittsmails, `ENRICO_CONGRATS` und der
  Brief für den ersten Söldner liegen hinter `campaign_arulco_events`.
- **PATCH147:** Sperre ab Spalte 14 mit Spruch, A.I.M. ohne Vertrag, Vertragsbeginn, Entlassen
  unterwegs, Schirm, Gaben, keine Kosten für Ausrüstung. `StartSomeMercsOnAssignment` rechnet 3 statt
  5 je Stufe, und Gaston ist immer da.
- **PATCH169:** Jeder `DQ_*`-Fall hat seinen Ort in `UB::SayDelayedMercQuote` oder einen eigenen Weg:
  - Locator: Zeitgeber 3 s
  - die beiden Fälle des Endes: auf der Spieluhr, 5f
  - `MORRIS_NOTE_DISPLAY_NOTE_2`: nie eingeplant, 5e
  - John Kulbas Zitat beim Anheuern: nie, nur mit Import
- **Aktionscodes der NPC-Skripte:** Alle 158 `.NPC` in `NPCDATA.SLF` von UB sind dekodiert. Eigene
  Skripte hat UB nur für 059 bis 064 und 073 bis 077. Sie benutzen die JA2-Aktionen 1, 4, 21 bis 24,
  39, 51, 52 und 212 und die UB-Aktionen 301, 302 und 304 bis 310. Die Aktionen von JA2 für Keller,
  Fatimas Brief, Miguel, Roboter, Königin, Heirat und Slay stehen nur in Skripten von JA2, die UB nie
  lädt. `000.npc` hat 102 und 262 nur in Einträgen, die ein anderes Skript anstoßen müsste; keins
  von UB tut das. Keine Absicherung nötig.

**Weggelassen** (mit Grund in der Tabelle):

- **PATCH025, PATCH041, PATCH042, PATCH043, PATCH044** (Zeichenreihenfolge des Ventilators,
  `SOLDIER_Z`, `IsGridNoInRadiusOfSweetSpot` nur dafür): nur Darstellung. Das bräuchte einen eigenen
  Weg für den Z-Puffer im Zeichnen, den JA2 und `ios-port` teilen. Das Original nennt es selbst einen
  Behelf. Der Wechsel der Grafik ist da. In 5h ansehen; stört es, wird es eine eigene Etappe.
- **PATCH060 06150414** („leise“ unter den Vorteilen der VAL): Das Wort steht nur im Programm von UB,
  der Fork bräuchte einen neuen Text in allen Sprachen. Die Waffe ist leise (Ton und Schalldämpfer
  seit 4b).
- **PATCH118 426c6966 und 8490de54** (Kartenformat 27, eingebettetes Radarbild): Alle 24 Karten
  (Format 26) laden. Keine ausgelieferte Karte hat Format 27, eigene Karten gehören nicht zu UB.

**Fehler des Originals, hier behoben** (im Code vermerkt):

- **`ROCK2`:** `CalcBestThrow` schätzt im Original nur für `ROCK` den Schaden neben dem Zielfeld mit
  0, für `ROCK2` mit dem Abzug je Feld wie bei Granaten. An den beiden anderen Stellen
  (Sicherheitsabstand, Sparregel) prüft es beide. Hier gilt für beide Steine überall dasselbe.
- **Zivilisten ohne Wurfanimation:** Das Original lässt jeden Zivilisten den ersten Gegenstand der
  Klasse `IC_THROWN` werfen. Die Körper MANCIV, FATCIV, MINICIV und DRESSCIV haben aber keine
  Animation `THROW_ITEM`/`LOB_ITEM`. Der Wurf startet nie, und die KI hängt bis zum Brecher der
  Verklemmung. Hier nimmt nur ein Zivilist, dessen Körper werfen und lobben kann, einen Stein, und
  nur `ROCK` oder `ROCK2` (e5f11542b).
- **Zwischenspeicher der Tilesets:** `gbDefaultSurfaceUsed` merkt sich jetzt, aus welchem
  Rückfall-Tileset (0 oder 50) eine Bildgruppe geladen ist. Sonst behielte I13-1 nach einer Karte
  mit Tileset 50 deren Bilder. Das Original hat dieselbe Lücke. Ohne UB gibt es nur Tileset 0, also
  kein eigener Commit für JA2.

**Fehler von JA2, hier behoben (auch ohne UB):** `MakeCivHostile` setzt die Seite wieder
(7585df63a, in `ios-port` als a03db7fab). Seit „Convert Side into enum class“ (47c9cb927, im
Original-Projekt) rechnete die Funktion die neue Seite aus, wies sie aber nicht mehr zu. In JA2 blieb
so Miliz, die der Spieler angreift, auf seiner Seite. Dimitri, Miguel, Carlos, Ira, Madlab, Dynamo,
Shank, Maria und Angel und die Rebellen wurden nur gegen den Spieler feindlich, nicht gegen beide
Seiten. Im Original-Projekt (`upstream/master`) ist der Fehler noch offen: ein Kandidat für einen
Pull Request, aber nur, wenn der Nutzer es will. Test: `p2rules` mit und ohne UB.

**Abweichungen:**

- **Abgang:** Nach dem Abgang ohne Fenster ruft der Fork `UnLockPauseState()` und `UnPauseGame()`,
  wie das Fenster an seinem Ende, das Original nur `UnLockPauseState()`. So bleibt das Spiel nicht
  pausiert (`Merc_Contract.cc`).
- **Ventilator-Ton beim Verlassen:** Verlässt der Trupp einen Sektor, ohne dass eine neue Karte lädt,
  bleibt das Geräusch angelegt, bis die nächste Karte geladen wird (`TrashWorld`). Das Original
  nimmt es beim Verlassen weg (`strategicmap.c:4744`). Auf der Karte sind alle Positionsgeräusche
  stumm, man hört den Unterschied nicht.
- **Treppen:** Das Original speichert den Merker der Richtung im Spielstand. Hier ist er flüchtig,
  denn ein geladener Spielstand zeigt ohnehin den gespeicherten Ladebildschirm.

**JA2-Figuren in UB-Plätzen** (Bestandsaufnahme aus Task 2; Plätze 57 bis 65 und 73 bis 77: 57
MIGUEL → PGMALE4, 58 CARLOS → Gaston, 59 IRA → Stogie, 60 DIMITRI → Manuel, 61 DEVIN → Biggens, 62
ROBOT → John Kulba, 63 HAMOUS → Roboter, 64 SLAY → Tex, 65 RPC65 → Slay, 73 DARREL → Betty, 74 PERKO
→ Raul, 75 QUEEN → Morris, 76 AUNTIE → Jerry, 77 ENRICO → Rudy):

| Stelle im Fork | JA2-Profil | in UB | Absicherung | Folge |
|---|---|---|---|---|
| `Overhead.cc` `MakeCivHostile` | IRA, DIMITRI, MIGUEL, CARLOS | Stogie, Manuel, PGMALE4, Gaston | **neu** `!UB::IsActive()` (79ab9278b) | wie jeder Zivilist gegen den Spieler (Original aus) |
| `Interface_Dialogue.cc` `NPC_ACTION_BOOST_TOWN_LOYALTY` | MIGUEL, AUNTIE | PGMALE4, Jerry | **neu** `!UB::IsActive()` (79ab9278b) | keine Loyalität (Original `Assert(0)` für jede Figur) |
| `StrategicMap.cc` `HandleRPCDescriptionOfSector`, `Tactical_Turns.cc` `HandleRPCDescription` | 57 bis 60 | PGMALE4, Gaston, Stogie, Manuel | `campaign_arulco_events` | Sektorbeschreibung startet nie |
| `Dialogue_Control.cc` `SayQuoteFromAnyBodyInSector` | IRA, MIGUEL, DIMITRI | | `UB::IsActive()` | gut |
| `Handle_UI.cc` Gespräch mit eigenem Söldner | DIMITRI, IRA | | `UB::IsActive()` | gut |
| `Soldier_Profile.cc` Rekrutierung von Ira, Slay am letzten Tag | IRA, SLAY | Stogie, Tex | `UB::IsActive()` | gut |
| `Quests.cc` Fakten zu Dimitri, Ira, Slay, Königin, Perko | | | `IsFactOfReplacedCharacter` | gut |
| `Strategic_Event_Handler.cc` Morgenereignisse | DEVIN, HAMOUS | Biggens, Roboter | `campaign_arulco_events` | gut |
| `Strategic_Event_Handler.cc` `NPC_ACTION_READY_ROBOT` | ROBOT | John Kulba | keine | nur über das Skript von Madlab (JA2) |
| `Strategic_Merc_Handler.cc` `UpdateBuddyAndHatedCounters` | DEVIN, SLAY | | `UB::IsActive()` (61, 64) | bleibt, gleiches Verhalten wie das Original |
| `StrategicMap.cc` `HandleSlayDailyEvent`, `Hourly_Update.cc` `HourlyCheckIfSlayAloneSoHeCanLeave` | SLAY | Tex | `UB::IsActive()` bzw. `campaign_arulco_events` | gut (PATCH019, 4a) |
| `StrategicMap.cc` Roboter bei Madlab, `Overhead.cc` Tod des Roboters | ROBOT | John Kulba | `UB::IsActive()` | gut |
| `Overhead.cc` Tod von Roboter oder Slay als Zivilist | ROBOT, SLAY | | `campaign_arulco_events` | gut |
| `Overhead.cc` Tod von Slay im Team, Carmen | SLAY | Tex | keine | Carmen ist in UB nie auf der Karte |
| `Overhead.cc` Angriff auf Slay (`IsSlay`), Carmen angegriffen | SLAY | Tex | `IsSlay` / Carmen fehlt | gut |
| `Overhead.cc` Tod der Königin | QUEEN | Morris | `campaign_arulco_events` / `UB::IsActive()` | gut |
| `AIMain.cc`, `DecideAction.cc`, `Rotting_Corpses.cc` | QUEEN | Morris | `UB::IsActive()` | gut |
| `SkillCheck.cc` `LIE_TO_QUEEN_CHECK` | QUEEN | Morris | `UB::IsActive()` | gut |
| `Soldier_Control.cc`, `Personnel.cc`, `NPC.cc` | ROBOT | John Kulba | `UB::IsActive()` | gut |
| `Rotting_Corpses.cc` Kopf `HEAD_4` | SLAY | Tex | keine | Original prüft 64 ebenso |
| `AIUtils.cc`, `Attacks.cc`, `FindLocations.cc`, `OppList.cc` `ATTACKSLAYONLY` | SLAY | Tex | keine | Original prüft 64 ebenso, nur mit Carmen |
| `World_Items.cc` Besitz der Terroristen, der Königin | SLAY, QUEEN | Tex, Morris | keine / Sektor P3-1 | Original prüft 64 ebenso, P3-1 gibt es in UB nicht |
| `Soldier_Profile.cc` Terroristen, `Files.cc` Akte von Slay | SLAY | Tex | keine | nur über die Quest der Terroristen, nie in UB |
| `Soldier_Init_List.cc` Eiswagen, Palast | HAMOUS, QUEEN | | Eiswagen nie im Team / Sektor P3 | bleibt |
| `Intro.cc` Endvideo | MIGUEL | | `UB::IsActive()` | gut |
| `Meanwhile.cc`, `Queen_Command.cc`, `Strategic_AI.cc`, `NPC.cc` (`LoadQuoteFile`) | QUEEN | Morris | `campaign_meanwhiles` / Spielstand < 24 | nie in UB |
| `NPC.cc` `RefreshNPCScriptRecord(AUNTIE, 8)` | AUNTIE | Jerry | Spielstand < 92 | nie |
| `NPC.cc` Spruch 64, `Interface_Dialogue.cc` Aktionen für Keller, Fatima, Miguel, Roboter, Königin, Heirat, Slay | 57 bis 60, 62, 64, 73, 75 | | keine | nur über Aktionscodes von JA2-Skripten, die UB nie lädt (Task 5) |
| `Strategic_Town_Loyalty.cc` übrige Fälle | AUNTIE | Jerry | über die neue Sperre | gut |
| `SaveLoadGame.cc` Rüstung des Roboters | ROBOT | John Kulba | Spielstand ≤ 87 | nie |
| `Turn_Based_Input.cc` Taste 7 | ROBOT | John Kulba | nur Testtasten | bleibt |

**Selbsttests** (Task 4):

- **Zustand beim Fehlschlag:** Jeder Fehlschlag schreibt vorher den Zustand des Spiels ins
  Spielprotokoll (`SelfTest::DescribeState`), auch der Ablauf der Bildfrist und jede Frist mit
  `CheckInTime`. Das Protokoll enthält: Spielzeit, Bildschirm, Phase und ihre Dauer, Pause, Sperre
  mit Grund, Zeitraffer, Länge der Dialogwarteschlange, sprechendes Gesicht, Gespräch,
  Meldungsfenster und UI-Modus. Jede Phase meldet sich mit Bild und Spielzeit (`SELFTEST_PHASE`).
  `DialogueQueueLength()` und `IsDialogueQueuePaused()` lesen nur, sie ändern JA2 nicht.
- **`hiring`** lief ab und zu in seine Frist. Das war ein Fehler des Tests, kein Fehler des Spiels:
  Die Phase, in der Stogie und ein Söldner von A.I.M. ankommen, ließ nur alle 30 Bilder eine Stunde
  vergehen. Jetzt wartet sie einmal, bis die Taktik steht, und lässt dann jedes Bild eine Stunde
  vergehen. Specks Besuche sind jetzt der eigene Test `hiring-speck` (Besuch an Tag 42 wie früher,
  Speck empfiehlt Biff beim Anheuern von Stogie). Biggens' Begrüßungen überspringt `hiring` wie ein
  Spieler, statt die Warteschlange zu leeren.
- **`quietweek`** hält die Angriffe von UB nur während der acht Tage zurück und stellt sie danach
  her. Der Angriff von H8 kommt am nächsten Morgen um 7:10, genau eine Gruppe bricht auf.
- **`attack-k15-1`** lief einmal in seine Frist. Das Ende des Kampfes wartet jetzt mit einer Frist
  von 10 s auf der Spieluhr (sechs Tests), `attack-k15-1` hat 6000 Bilder.
- **`missileswitch`** misst die Zeit bis zum Ende zwischen dem letzten und dem jetzigen Bild auf der
  Spieluhr, statt mit 500 ms Spielraum.
- **Gemeinsame Hilfen** stehen in `SelfTest_Helpers` (Zitate, Gegner töten, Kampfende, Explosion,
  Mails zählen, Speichern, Laden, Gesichter überspringen, Phase und Zustand).
- **`firstbattle` bleibt offen:** Seit dad206be1 gab es keinen Fehlschlag in 84 Läufen mit UB (48 +
  32 + 4) und 2 ohne UB. Alle drei gesehenen Fehlschläge (20. und zweimal 21. Dezember) liegen
  zwischen 12c2de161 (Angriff von H8 auf die Absturzstelle um 7:10) und dad206be1, der diesen Angriff
  vor den zehn Minuten nach der Landung löscht. Ohne das Löschen scheitert der Test heute mit
  derselben Meldung (pausiert, Sperre 11, `LOCK_PAUSE_PREBATTLE_CURRENT_SQUAD`), aber in jedem Lauf.
  Warum es damals nur selten scheiterte, ist nicht erklärt. Kommt der Fehler wieder, steht der
  Zustand im Spielprotokoll: Spielzeit, Phase, Pause und Sperre mit Grund, Kampf, Gegner im Sektor,
  Vor-Kampf-Fenster mit Begegnungscode und alle Gegnergruppen mit Sektor.

**Spielstände.** `UB::STATE_VERSION` bleibt 15, die Mod 0.15.0. Nach Regel 2 ist kein Schritt nötig.
Es gibt keine neuen Schlüssel unter `ub.`, nichts Neues außerhalb von `ub.*` beim neuen Spiel oder
an einem einmaligen Auslöser und keine Änderung an den Skripten. Ton, Platzierungen,
Ladebildschirm der Treppe, Symbol des Kraftwerks und die Regeln ergeben sich bei jedem Laden neu. Der
neue Ladebildschirm `UPSTAIRS` steht am Ende der Liste, die vorhandenen behalten ihre Nummern.
`migration` liest weiter die Versionen 11 bis 15.

**Grenzen.**

- Nur headless geprüft, nicht im Bild oder mit Ton: der Ventilator-Ton (Selbsttests laufen ohne Ton,
  die Untergrenze 5 prüft kein Test), die Zitate der Zivilisten im Textfenster, ein Steinwurf im
  Kampf, das Hauptmenü, das Symbol des Kraftwerks und die Ladebildschirme der Treppen (siehe README,
  Sichtprüfung).
- **Steinwurf:** `p2rules` wirft einen Stein über `HandleItem` bis zum Ende, die Entscheidung der KI
  im Kampf (`DecideActionBlack`) läuft nicht im Test. Im Test fand `CalcBestThrow` aus 6 Feldern ein
  Ziel, verwarf es aber mit der Regel des Originals am Ende (Trefferchance unter 70 % auf leicht).
  Aus 3 Feldern war der Wurf möglich. In 5h ansehen, ob feindliche Bürger von I10 und I11 werfen.
- **Ohne UB** kennt `EstimateThrowDamage` keine Steine. JA2 fragt es dafür nie, weil
  `CheckIfTossPossible` dort nur Granaten und Werfer nimmt. Kein erreichbarer Fehler.
- **Hinterwäldler:** Das Zitat der Gruppe Hicks (`OppList.cc`) bleibt unverändert. UB hat auf den
  Karten keine solche Gruppe (nicht geprüft).
- Den Weg hinauf nach K15-1, K15-2 und L15-2 geht kein Selbsttest, nur `world` und die Unit-Tests
  `UBWorld.*`. Das Hauptmenü von UB (640×480) füllt größere Bildschirme nicht; das für `ios-port` in
  Etappe 6 prüfen.
- Knappe Bildbudgets der Selbsttests mit UB (Bilder/Budget): `attack-edge` 2582/3000,
  `attack-saveload` 2470/3000, `complex` 2394/3000. Jeder Test schreibt „Self test passed after N of
  M frames“ ins Protokoll. Ob die Budgets besser in Echtzeit gemessen würden, ist offen.
- `EmptyDialogueQueue()` steht noch an sieben Stellen der Selbsttests (`BloodcatsBetty.cc`,
  `SelfTest.cc`, `LaptopQuest.cc`, `PowerPlant.cc`, `Tex.cc`), älter als 5g und gegen die Regel der
  Selbsttests. Nach 5g durch `QuietFaces()` mit Frist ersetzen.
- Die großen Dateien der Selbsttests (`SelfTest.cc`, `SelfTest_Attacks.cc`, `SelfTest_Complex.cc`,
  `SelfTest_Ending.cc`) bleiben groß.
- `p2rules` prüft die Zitate im Landesektor statt in I10: Die Regel von UB hängt nicht vom Sektor
  ab, und ohne UB ist der Landesektor Omerta. Für den Test sind `UpdateSoldierMorale` und
  `EstimateThrowDamage` nicht mehr `static`, sonst unverändert.
- Andere Bildzähler in den Tests (30 ruhige Bilder bei Bildschirmwechseln) sind keine Wartezeiten in
  Echtzeit und bleiben. Der Name der Phase ist einer für alle Hilfsklassen eines Tests; gleiche Namen
  werden nicht neu gemeldet.

Prüfung: Unit-Tests `UBRules.*`, `UBWorld.*`, `UBStrategicAI.*` und `UnfinishedBusiness.*`; die
Selbsttests `p2rules`, `mercleaves`, `fan`, `fanblast`, `items`, `autoresolve-retreat`, `world`,
`files`, `mainmenu`, `hiring`, `hiring-speck` und `quietweek` mit UB und mit `-`,
`detailplacements` und `complexwalk` nur mit UB (README). Dazu die Sichtprüfung im README.

## Etappe 5f: Abschied und Laptop am Ende

Das Ende spielt wie ausgeliefert
([Plan](../superpowers/plans/2026-12-23-unfinished-business-stage-5f.md), a0124d4d6..d4097a384 und
der Commit mit diesem Absatz). Neues Modul `UB_EndGame` (Abschiedszeilen, Sprecher, Wahl der Mail,
Merker für den Abspann ohne Laptop); `End_Game.cc`, `Laptop.cc`, `Credits.cc` und `Faces.cc`
bekommen nur Zweige hinter `UB::IsActive()`. Ohne UB bleibt JA2 unverändert: Ende der Königin, der
Laptop führt zur Karte, der Abspann liest 248 Zeilen ab Zeile 1. Einzige Ausnahme ist das Tippen
im Abspann (siehe „Fehler von JA2, hier behoben“). Keine neuen Strings.

**Ablauf.**

1. **Schalter bis K16** wie seit 3c und 3d: Nach dem Schalter 2 s Wartezeit
   (`UB::ENDING_DELAY_MS`), Ausblenden, Video, K16 blendet ein, die Oberfläche ist gesperrt.
2. **Abschiede:** 2 s nach dem Einblenden (`UB::GOODBYES_DELAY_MS`) ruft `End_Game.cc`
   `UB::SayGoodbyes()` (statt gleich den Abspann). Erst sagt jeder Sprecher mit den Sprüchen von UB
   `QUOTE_RENEWING_CAUSE_BUDDY_2_ON_TEAM`, dann jeder Sprecher `QUOTE_END_GAME_COMMENT`, beide in
   Teamreihenfolge, auch Söldner in anderen Sektoren. Ein Dialogereignis am Ende der Warteschlange
   ruft `UB::OnGoodbyesDone()`.
3. **Sprecher** (`UB::GoodbyeSpeakers()`): `bLife >= OKLIFE`, mit Gesicht, kein Begleiter, kein
   Fahrzeug, kein Roboter, nicht `IN_TRANSIT`, `ASSIGNMENT_POW` oder `ASSIGNMENT_DEAD`. Was
   `TacticalCharacterDialogue` selbst ablehnt (vergast, eben derselbe Spruch), fällt still weg; das
   Ereignis danach kommt trotzdem.
4. **Nach den Abschieden:** Die Oberfläche wird frei. Ist der Laptop noch kaputt
   (`UB::IsLaptopBroken()`, Quest 24 läuft), setzt `OnGoodbyesDone()` den flüchtigen Merker
   `UB::NoteLaptopBrokenAtEnd()` und blendet zum Abspann aus (`FadeOutToUBCredits()`). Sonst blendet
   es zum Laptop aus (`FadeOutToUBEndLaptop()`: `InternalLeaveTacticalScreen(LAPTOP_SCREEN)`, dann
   `UB::AddEndGameMail()`), direkt aus der Taktikansicht, nie über die Karte.
5. **Glückwunsch-Mails** (`UB::EndGameMail()`, wie `HandleAddingTheEndGameEmails`): Absender Enrico,
   Zeit `GetWorldTotalMin()`, sechs Fassungen in `email25.edt` (`MAIL_CONGRATS…` in `UB_EMail.h`,
   Anfang 44, 48, 53, 59, 65, 70, Längen 4, 5, 6, 6, 5, 5, lückenlos von `MAIL_PILOT_FOUND` bis
   `MAIL_AIM_DISCOUNT`). Eingaben: Miguel lebt (Fakt 414 falsch, ohne Import immer), Manuel lebt,
   Manuel angeworben.
6. **Laptop am Ende:** ganz benutzbar (Mails lesen, Seiten ansehen). Jeder Ausgang
   (`LeaveLapTopScreen`: ESC, Netzschalter, auch per Tippen) führt, solange `UB::IsEndingUnderway()`,
   zum Abspann, vor der Sonderbehandlung von `gfNewGameLaptop` und ohne den Übergang zur Karte.
   `ExitLaptop` ruft danach `ReStartingGame()`. Speichern bleibt gesperrt (`CanGameBeSaved`, seit 3c).
7. **Abspann ohne Laptop:** Der Abspann nimmt den Merker beim Öffnen einmal
   (`UB::TakeNoLaptopCredits()`) und liest dann zuerst `binarydata/nolaptop.edt` (305 Zeilen zu 80
   Zeichen, `EDTFile::NOLAPTOP`, nur in den UB-Daten). Am Dateiende ohne Taste oder bei ESC oder
   Tippen geht er mit `credits.edt` ab Zeile 0 weiter, ohne die laufenden Zeilen zu löschen; ESC oder
   Tippen im gewöhnlichen Teil beendet ihn. Der Abspann nach dem Laptop am Ende und der aus dem
   Hauptmenü sind die gewöhnlichen. Fehlt `nolaptop.edt` in den Daten, kommt der gewöhnliche
   Abspann mit einer Warnung im Protokoll (vorher öffnete sich gar kein Abspann).
8. **Danach:** Hauptmenü. `UB::ResetEnding()` (Wartezeit nach dem Schalter, Abschiede, Merker
   NOLAPTOP) läuft in `InitNewGame` und nach dem Laden. `IsEndingUnderway()` bleibt im Hauptmenü nach
   dem Abspann wahr (Spielstandzustand `ub.quest.ending`), bis ein Spiel beginnt oder geladen wird;
   ohne Folgen.

**Entscheidungen.**

1. **Die 2 Sekunden** (offener Punkt aus 5a): Beide 2-s-Wartezeiten des Endes laufen auf der Spieluhr
   (`UB::ENDING_DELAY_MS` über `GetJA2Clock()`, `UB::GOODBYES_DELAY_MS`, vorher `CREDITS_DELAY_MS`,
   über `SetCustomizableTimerCallbackAndDelay`), weil die Weltuhr bei gesperrter Oberfläche steht.
   `DQ_START_EVERYONE_TALKING_AT_END_OF_GAME` und `DQ_FADE_OUT_TO_END_GAME_CINEMATIC` werden nie
   eingeplant (Zweig „not used“ in `UB::SayDelayedMercQuote`).
2. **Gesichter beim Sprechen:** Die Sonderbehandlung in `Faces.cc` (`fTalking && IN_ENDGAME_SEQUENCE`)
   gilt mit UB, solange die Abschiede laufen (`UB::AreGoodbyesUnderway()`: von `SayGoodbyes()` bis
   `OnGoodbyesDone()`). `IN_ENDGAME_SEQUENCE` selbst bleibt mit UB ungesetzt (3c).
3. **Zeile 0 der Abspanndateien:** Mit UB liest der Abspann jede Datei ab Zeile 0, der Steuerzeile
   (Farben, Abstände, Tempo, Abschnitt), wie das Original, auch den gewöhnlichen Abspann von UB. JA2
   liest weiter ab Zeile 1 (siehe „Grenzen“).
4. **Nicht übernommen:** `fPlayerFinishedTheGame` und der Code `Q` (Sprüche im Abspann), wie 3c
   Entscheidung 10; weder `credits.edt` noch `nolaptop.edt` von UB enthalten `Q`.

**Fehler des Originals, hier behoben** (im Code vermerkt):

- **Abschiede nur von Söldnern, die sprechen können:** Das Original stellt Abschiedszeilen für jeden
  lebenden Söldner ein, auch ohne Gesicht oder unterwegs. So eine Zeile spielt nie und hält die
  Warteschlange und damit das Ende für immer an (Ablauf 3).
- **Zeile 0 der Abspanndateien** mit UB (Entscheidung 3): Der Fork übersprang sie; in `nolaptop.edt`
  fehlten sonst Tempo und Beginn des Abschnitts, nach dem Wechsel in `credits.edt` dessen Abstände.

**Fehler von JA2, hier behoben (auch ohne UB):** Ein Tippen verlässt den Abspann (5f80b7b98, in
`ios-port` als 514f2b37d). Der Abspann ließ sich nur mit ESC verlassen, auf dem iPad also gar nicht
(bis zur letzten Zeile warten). Jetzt beendet ein Tippen ihn wie ESC (nur Finger,
`MSYS_CALLBACK_REASON_TFINGER_UP`; Mausklicks bleiben wirkungslos wie bisher; ein Tippen auf ein
Gesicht zeigt weiter den Namen). Das Tippen wird im Mausbereich nur vermerkt und mit den Tasten
behandelt, weil die Mausbereiche im Bild vor dem Bildschirm laufen und ein dortiges Verlassen den
Abspann sofort neu betreten würde. Nach `ios-port` übernommen ist nur `Credits.cc`. Die Nachricht von
514f2b37d nennt eine Änderung am Selbsttest `ending`, die der Commit nicht enthält (den Selbsttest
gibt es auf `ios-port` nicht); er ist schon gepusht und bleibt so.

**Wie ausgeliefert:**

- Das ganze Team spricht, auch Söldner in anderen Sektoren (im Selbsttest Grunty in H7).
- Ein nie angeworbener, getöteter Manuel bekommt die Mail für einen nie angeworbenen (12b, ohne
  Trauer um Manuel). Ohne Import (Fakt 414 immer falsch, Miguel lebt) kommen nur 12b, 12c und 12d vor;
  12a, 12e und 12f bleiben in der Tabelle.
- Der Laptop am Ende ist ganz benutzbar.
- ESC im Teil von `nolaptop.edt` wechselt nur zum gewöhnlichen Abspann, erst die zweite beendet ihn.
- Während der Abschiede ist die Oberfläche gesperrt: LEERTASTE und ESC tun nichts, RÜCKTASTE beendet
  den laufenden Spruch (die Warteschlange bleibt), ein Tippen auf das Gesicht (Popup) beendet ihn,
  sobald er 500 ms lief.

**Abweichungen:**

- Die 2 s laufen auf der Spieluhr statt auf der Weltuhr (Entscheidung 1).
- Gesichter: Im Original bleibt `IN_ENDGAME_SEQUENCE` bis zum Abspann gesetzt, auch im Laptop am Ende.
  Hier gilt die Sonderbehandlung nur während der Abschiede; im Laptop spricht kein Söldnergesicht
  (`EnterLaptop` ruft `StopAnyCurrentlyTalkingSpeech`), das hat also keine Folgen.
- Fehlt `nolaptop.edt`, kommt der gewöhnliche Abspann (Ablauf 7).

**Spielstände.** `UB::STATE_VERSION` bleibt 15, die Mod 0.15.0. Nach Regel 2 ist kein Schritt nötig:
keine neuen Schlüssel unter `ub.`, keine Einrichtung außerhalb von `ub.*` beim neuen Spiel oder an
einem einmaligen Auslöser, keine Änderung an `NPC.cc` oder den Skripten. Alles Neue ist flüchtig
(der Merker NOLAPTOP wie `gfPlayersLaptopWasntWorkingAtEndOfGame` des Originals, die Abschiede), denn
ab dem Schalter lässt sich nicht speichern: Der Selbsttest `ending` prüft das in K16 und im Laptop am
Ende. `migration` liest weiter die Versionen 11 bis 15.

**Grenzen.**

- **Zeile 0 des JA2-Abspanns:** Der Fork überspringt in JA2 die Zeile 0 von `credits.edt` (Farben,
  Abstände, Tempo, erster Abschnitt). Das zu beheben würde das Tempo des JA2-Abspanns sichtbar ändern;
  offen als Frage an den Nutzer ([naechste-schritte.md](naechste-schritte.md)).
- Nur headless geprüft, nicht im Bild: die Gesichter der Söldner in anderen Sektoren im Popup und
  der Wechsel von `nolaptop.edt` zu `credits.edt` (Farben, Abstände ab der Steuerzeile 0).
- Laden während des Endes: Der Fork behandelt Strg+L unter den Tasten „überall“, vor der Sperre der
  Oberfläche, die es im Original abfängt. Ein abgebrochener Ladebildschirm in K16 hätte den Zeitgeber
  der Abschiede verworfen und das Ende stehen lassen. Deshalb tut Strg+L in der Taktikansicht nichts,
  solange mit UB das Ende läuft (`UB::IsEndingUnderway()`); der Selbsttest `ending` drückt es in der
  Wartezeit in K16 und in der ersten Zeile der Abschiede. Die übrigen Wege zum Laden (Strg+L und O
  weiter unten, der Optionsknopf) liegen hinter der Sperre. *Berichtigt in Etappe 6:* Die Touch-Leiste
  hat sehr wohl „Save“ (Schnellspeichern) und „Load“ (Ja/Nein-Frage, dann Schnellladen), oben links
  im Sichtfeld; keiner öffnet den Ladebildschirm. Seit b7e0dbc66 sperrt die Leiste beide, solange mit
  UB das Ende läuft, siehe „Etappe 6: iPad“.
  `ResetEnding()` sichert ein Laden trotzdem ab, und der Selbsttest prüft das mit einem absichtlich
  stehen gelassenen Merker vor dem neuen Spiel und vor dem Laden.
- Kommen ein Tippen und ESC (oder zwei ESC) im selben Bild während `nolaptop.edt`, endet der Abspann
  ganz, wie zwei ESC im Original.
- Den Rückfall ohne `nolaptop.edt` prüft kein Selbsttest (alle bekannten UB-Daten haben die Datei);
  von Hand mit einem falschen Dateinamen geprüft.
- `hiring` mit UB läuft ab und zu in die Frist („not finished after 9000 frames“, auch in 5d gesehen),
  ohne Bezug zum Ende.
- `ending-video` gibt es nur mit UB; mit `-` überspringt das Skript ihn (Exit 77).

Prüfung: Unit-Tests `UBEndGame.*`; die Selbsttests `ending`, `ending-video`, `ending-missing` und
`missileswitch` mit UB und `ending`, `missileswitch` mit `-` (README) und die Sichtprüfung (Ton und
Untertitel der Abschiede, Gesichter beim Sprechen, Laptop mit Enricos Mail, NOLAPTOP-Text, Tempo und
Wechsel, ESC und Tippen).

## Etappe 5e: Söldner-Zitate und Morris

Die Sprüche der Söldner von UB und Morris
([Plan](../superpowers/plans/2026-12-23-unfinished-business-stage-5e.md), 5b7fc4cb3..617013243 und
der Commit mit diesem Absatz). Zwei neue Module, `UB_Quotes` und `UB_Morris`; die Dateien von JA2
bekommen nur Aufrufe hinter `UB::IsActive()`. Ohne UB bleibt JA2 unverändert:
`QUOTE_SEE_ENEMY_VARIATION`, Mike und Joey, Türmenü und Türen, die Zitate beim Aufheben, Entlassen,
das Fenster nach dem Gefecht, Profil 76 und die Aktionsgegenstände 27 bis 29. „Qualifiziert“ heißt
wie seit 5a: ein Söldner mit den Sprüchen von UB (`UB_Mercs.h`, Gaston, Stogie, Tex, Biggens, Manuel
und die eigenen Charaktere, je nach Spruch weniger). Keine neuen Strings.

**Ablauf.**

1. **Sektorzitate** (PATCH185): Beim Laden einer Taktikkarte, nicht eines Spielstands, sagt beim
   ersten Betreten ein qualifizierter Söldner im Sektor nach 2 s (Ereignis 80) den Spruch des Sektors:
   H9, I9 und H10 (ein Bit für beide), I10 (jeder qualifizierte, eine Sekunde nacheinander), J13
   (Manuel oder sonst Biggens erklären den Ventilator, dann Fakt 424) und J14-1 (nur nach dem
   Anhalten des Ventilators: ob alle durchgekommen sind). Ohne qualifizierten Söldner bleibt das Bit
   offen für einen späteren Trupp.
2. **Zitat 105** (PATCH194, c5401c2b): Der erste Feind in einem frischen Sektor in I9 oder H10 bringt
   einmal je Spiel statt `QUOTE_SEE_ENEMY_VARIATION` den Spruch eines Söldners der ersten Anwerbung.
3. **H8:** Nimmt der Spieler H8 ein, warnt 5 Stunden später (Ereignis 82, jedes Mal) Gaston, Stogie
   oder ein eigener Charakter in H8, nicht zu lange zu bleiben, außer H9 gehört dem Spieler, Gegner
   stehen in H8 oder niemand ist dort.
4. **Neue Waffen** (PATCH168, beide): Die zehn neuen Waffen von UB (`NEW_GUNS`) kommentiert ein
   qualifizierter Söldner einmal je Spiel, wenn er sie ins Gepäck nimmt, die Muskete mit eigenem
   Spruch. Außerhalb von Spiel- und Kartenansicht (Handel, Laptop) und ohne Gesicht zählt sie nur als
   kommentiert. Ein anderer Söldner sagt beim Aufheben vom Boden „etwas Besonderes“, wenn er den
   Spruch hat.
5. **Hinweise** (PATCH123, Zitat zu Aktion 27): am Ventilator in J13 (Aktionsgegenstand), der Alarm
   des stehenden Ventilators alle 4 s (`sounds/alarmfan.wav`) mit einem Spruch beim zweiten Läuten,
   der gesprengte Ventilator, das verschlossene Tor in K14-1 (Türmenü und Versuche, siehe unten), die
   befestigte Tür in K15-1 und ihr Schalter, und die geräumte K15.
6. **Morris** (PATCH059, PATCH140): Sieht ein Söldner Morris, während ein qualifizierter im Sektor ist,
   spricht Morris bei leerer Warteschlange den nächsten an (Spruch 0). Ist das Gesprächsmenü zu,
   antworten die qualifizierten Söldner, und Morris wird feindlich (Eintrag 2). Hat er einen Söldner
   verletzt, ohne ihn zu töten, droht er ihm am Beginn seines nächsten Zugs (Eintrag 6). Stirbt er,
   sagt ein qualifizierter Söldner etwas dazu.
7. **Notiz** (PATCH140): `ub.quest.note` hat vier Werte (0 nicht aufgehoben, 1 fertig, 2 ein anderer
   hat danach gefragt, 3 ein qualifizierter liest vor). Nimmt ein qualifizierter Söldner die Notiz,
   liest er sie nach 1 s vor, danach öffnet sich das Pult. Nimmt sie ein anderer, fragt ein
   qualifizierter danach, nach 10 s (im Rundenkampf 3 s) einmal erneut. Ohne qualifizierten Söldner
   kommt das Fenster von 3c.
8. **Entlassungssperre:** Ab Spalte 14 sagt der Söldner, warum er bleibt; kann er es nicht sagen,
   kommt die Meldung von bisher.
9. **„Jemand ist noch im Sektor“:** Mit UB nur in Manuels Sektor, solange er nicht angeworben ist,
   10 s nach dem gewonnenen Gefecht (Ereignis 81), sobald nichts anderes läuft.
10. **Jerry verlässt H7** mit dem Trupp (Profilsektor beim Verlassen geleert, wie im Original).

**Entscheidungen.**

1. Die Merker liegen in `ub.quest.flags` mit den Bits von `uiJa25GeneralFlags` des Originals und in
   neuen Schlüsseln `ub.quotes.*` und `ub.morris.*`, nicht in einem neuen Sektorkennzeichen.
2. Wo das Original `RandomSoldierIdFromNewMercsOnPlayerTeam` nimmt, nimmt der Fork
   `UB::RandomQualifiedMerc()`.
3. Die Hinweise kommen als Zitate. Das Notizfenster bleibt der Weg ohne qualifizierten Söldner (ein
   Fenster statt zwei, eigener Wortlaut wie 3c).
4. Der Ton des Alarms gehört zu 5e, das Geräusch des laufenden Ventilators (PATCH006) zu 5g.
5. `DQ_SHOW_RADIO_LOCATOR` und `DQ_MORRIS_NOTE_DISPLAY_NOTE_2` bleiben ohne Wirkung (offener Punkt
   aus 5a): Die 3 s des Originals bis zum zweiten Zeiger hat schon `UB::OnMorrisNoteRead` aus 3c.
6. Die neuen Waffen zählen nur für `OUR_TEAM`: Im Original läuft der Aufruf beim Aufheben für jedes
   Team, für einen Gegner läse es hinter dem Ende der Tabelle `QuoteExp_GotGunOrUsedGun`.

**Fehler des Originals, hier behoben** (im Code vermerkt):

- **Zitat 105:** Eine Klammer in `HandleSayingSeeEnemyQuote` prüfte Bit 0x01
  (`JA_GF__POWER_GEN_FAN_HAS_BEEN_STOPPED`) statt des Merkers von 105, das Zitat kam bis zum Anhalten
  des Ventilators immer wieder.
- **`UINT8` gegen -1** am Tor, in J14-1 und in `Get3RandomQualifiedMercs`: Ohne qualifizierten Söldner
  las das Original Soldat 255 (`Menptr[255]`) und brach den Versuch am Tor trotzdem ab. Jetzt kein
  Zitat und kein Abbruch.
- **Notiz:** `bNewMercProfileIDForSayingMorrisNote` mischte Soldaten- und Profilnummer, jetzt immer
  das Profil (`ub.morris.note_merc`).
- **H8:** ein festes Feld für drei Sprecher, jetzt eine Liste.
- **Ereignis 81** kam zum absoluten Zeitpunkt 10 statt „in 10 s“.
- **Morris' Treffer:** Das Original löscht den Merker nie und prüft `SOLDIER_QUOTE_SAID_THOUGHT_KILLED_YOU`,
  das nie gesetzt wird. Jetzt wird er nach Eintrag 6 gelöscht; der Eintrag ist ohnehin „einmal sagen“.
- **Manuels Zitat in J13** kam im Original auch, wenn er woanders im Team war, jetzt nur im Sektor.
- **Fakt 424** setzt J13 nur, wenn Manuel oder Biggens den Ventilator wirklich erklären. Im Original
  galt er immer, die Sprüche `…BIAS_WITH_MERC_1` des Alarms waren damit unerreichbar. Das ist die
  unsicherste Berichtigung.
- **Neue Waffen nur für `OUR_TEAM`** (Entscheidung 6).
- „Brr, ist das kalt“ ist seit 5a behoben (geprüft).

**Fehler von JA2, hier behoben (auch ohne UB)**, nach `ios-port` übernommen: Ein blinkender
Gegenstandshaufen, der noch einmal sichtbar wird, belegt nur noch einen Platz der Zeiger (17a7ff471)
und behält seinen Rückruf (127e83217); vorher las das Spiel nach dem Aufräumen eines Sektors
freigegebenen Speicher (Absturz in `RenderTopmostFlashingItems`). Kein Handelsfenster, solange ein
Gefecht naht (90a20c472), erweitert den Schutz von 5d auf Kaufen/Verkaufen im Gesprächsmenü, JA2s
Aktion zum Handeln und UB-Aktion 310 (siehe oben unter „Fehler von JA2, hier behoben“). Nur mit UB:
Ein auf der Karte angeheuerter Söldner kommentiert die neue Waffe seiner Ausrüstung nicht, er hat
noch kein Gesicht (aa1e8a351); vorher sperrte ein Spruch ohne Gesicht die Pause.

**Abweichungen und wie ausgeliefert:**

- **Tor:** Das Zitat mit `once = false` kommt bei jedem Fehlversuch (Schloss knacken, aufschließen,
  untersuchen, Abbrechen im Türmenü), bis Treten, Sprengen oder Brecheisen es einmal gezeigt und den
  Versuch abgebrochen haben, wie ausgeliefert. Der Abbruch kostet wie im Original. Der Fluch von JA2
  nach einem misslungenen Aufschließen bleibt an jeder Tür (das Original fluchte nur, wenn der Hinweis
  kam). Der Lärm beim Gewaltversuch bleibt vermerkt.
- **Aktionsgegenstände** (Ventilator, befestigte Tür) zählen nur für das Team des Spielers.
- **Joey** wird mit UB wie Mike übersprungen (wie 9f098ee0).
- **Entlassungssperre:** Kann der Söldner den Spruch nicht sagen (kein Gesicht, `CanSayQuote` falsch,
  derselbe Spruch gerade gesagt), kommt die Meldung `NS_MERC_WONT_LEAVE_THIS_FAR_EAST` (Abweichung, das
  Original schweigt).
- **„Jemand ist noch im Sektor“** wartet auf die ganze Warteschlange, nicht nur auf ein sprechendes
  Gesicht (strenger als das Original). Das Fenster kommt nur in Manuels Sektor, wie ausgeliefert.
- **Morris' Antworten** warten, bis das Gesprächsmenü zu ist.
- Kein `fCustomSector`: Die eigenen Karten des Editors des Originals gibt es hier nicht.
- **Verzögerte Zitate** (Sektor, Notiz, K15) warten im Rundenkampf, wie im Original: Die Weltuhr steht.
- **Eine statt zwei Notiz-Fenster** (wie 3c).
- Mit UB kommt nie ein Spruch für einen Söldner ohne Gesicht in die Warteschlange (Morris' Tod, Notiz,
  Antworten an Morris).

**Spielstände.** `UB::STATE_VERSION` ist 15, die Mod 0.15.0. Neue Schlüssel mit Standardwerten:
`ub.quotes.sectors` (0), `ub.quotes.guns` (0), `ub.quotes.someone_box` (false), `ub.morris.say_hi`
(false), `ub.morris.hurt` und `ub.morris.note_merc` (fehlt: `NO_PROFILE`); dazu die Bits 0x02, 0x08,
0x10, 0x400, 0x4000 und 0x8000 in `ub.quest.flags`. `ub.quest.note` braucht keinen Schritt (1 bleibt
„Pult offen“). Der Schritt von 14 auf 15 (`MigrateTo15`), nötig nach Regel 2, weil Jerrys Profilsektor
und Morris' Profilkennzeichen außerhalb von `ub.*` liegen und „noch nicht gesagt“ für Orte falsch ist,
die ein Spielstand schon hinter sich hat:

- **Jerry:** Steht er im Profil in H7, hat der Trupp H7 betreten und ist kein lebender Söldner des
  Spielers in H7 (nicht unterwegs), ist er fort. Ist der Trupp in H7, bleibt er und geht beim Verlassen.
- **Sektorzitate:** das Bit jedes betretenen Sektors der Tabelle (H9; I9 oder H10; I10; J13; J14-1).
- **Merker:** 105, wenn I9 oder H10 betreten ist; Biggens' Erklärung, wenn J13 betreten ist oder Fakt
  424 gilt; der Ventilator gesehen, wenn er nicht läuft, je angehalten wurde, der Trupp durch ist oder
  J13 dem Spieler gehört; das Tor, wenn K15-1 betreten ist oder dem Spieler gehört; die befestigte Tür
  ebenso oder wenn sie offen ist; K15 geräumt, wenn K15 je befreit ist oder dem Spieler gehört.
- **Morris:** tot, L15-3 betreten oder die Notiz aufgehoben → `PROFILE_MISC_FLAG2_SAID_FIRSTSEEN_QUOTE`.
- **Neue Waffen:** das Bit jeder neuen Waffe, die ein Söldner des Teams trägt (nur das Gepäck, ohne
  Waffen in Sektoren und Rauls verkaufte Barrett). Das Original setzte die Liste beim Laden nur zurück.

**Grenzen.**

- Die Warteschlange der Dialoge ist nicht gespeichert: Ein Spielstand nach
  `DQ_NEW_MERC_SAY_NOTE_QUOTES` öffnet das Pult beim Betreten (`NewMerc`), ohne dass die Notiz
  vorgelesen wird. Verzögerte Zitate (Ereignis 80), `ub.morris.hurt`, die Notiz in
  `OldMercSaidQuote` und ein ausstehendes Fenster „jemand im Sektor“ überstehen Speichern und Laden.
- **Gang zu einer Figur während der Warnung vor einem Gefecht** (offener Punkt aus 5d): Das
  Gesprächsmenü öffnet sich noch während der Warnung, nicht über der Gefechtsvorschau, und schließt mit
  ihr. Kaufen/Verkaufen öffnet seit 90a20c472 kein Handelsfenster. Geprüft nur für den späteren Besuch
  (Bettys Eintrag 14 schon gesagt) und nur mit UB (`trade-before-battle` braucht den Angriff um 7:10).
- Ein Spruch für einen Söldner ohne Gesicht sperrt in JA2 die Pause (Motor von JA2, mit UB ruft das
  niemand mehr auf).
- Ein auf dem Laptop angeheuerter Söldner kommentiert eine neue Waffe seiner Ausrüstung nie.
- **Morris:** Verlässt der Trupp L15-3 nach dem Gruß, bevor die Söldner antworten (etwa ein Bild nach
  dem Schließen des Menüs), wird Eintrag 2 nicht ausgelöst.
- Ein alter Spielstand, der in H7 mit dem Trupp geladen wird, behält Jerry bis zum Verlassen; ob der
  Trupp schon einmal fort war, lässt sich nicht sagen.
- `flashitems` muss der letzte Test bleiben, falls Selbsttests je in einem Prozess hintereinander laufen.

Prüfung: Unit-Tests `UBQuotes.*`, `UBMorris.*`, `UnfinishedBusiness.*`; die Selbsttests `quotes`,
`morris`, `controlpanel`, `fan`, `fanblast`, `gate`, `fortifieddoor`, `complexwalk`,
`trade-before-battle`, `flashitems`, `saveload-prelanding` und `migration` (README) und die
Sichtprüfung (Ton der Zitate und Untertitel, Alarm in J13, Morris' Gespräch, die vorgelesene Notiz, das
Fenster „jemand im Sektor“ nur bei Manuel).

## Etappe 5d: Manuel, Biggens, Tex

Die drei Begleiter von UB ([Plan](../superpowers/plans/2026-12-22-unfinished-business-stage-5d.md),
6e51b7057..6cf79d22c und der Commit mit diesem Absatz). Ohne UB bleibt JA2 unverändert: Dimitri,
Devin und Slay auf den Plätzen 60, 61 und 64 (Anwerben, Gesichter, Fähigkeiten), Devins Frage nach
dem Tagessatz (Aktionen 211 und 212), Ausgänge, Temp-Dateien der Karten, Aktionsgegenstände 25 und
26 und die Sprüche beim Anwerben. Der neue Kartentyp `SLM_REMOVE_EXIT_GRID` (22) wird nur mit UB
geschrieben.

**Ablauf.**

1. **Plätze beim ersten Betreten** (`UB_Companions`, `ShouldNpcBeAddedToSector` des Originals): Beim
   Laden einer Taktikkarte, nicht eines Spielstands, kommt Manuel nach H10 oder I9 an der Oberfläche,
   je nachdem, was der Trupp zuerst betritt, und Tex nach I10, solange Fakt 402 gilt (seit 5a beim
   neuen Spiel gesetzt). Merker `ub.npc.placed` (Bits wie `fNpcHasBeenAdded`: 1 Manuel, 2 Tex; 4,
   John Kulba, bleibt frei).
2. **Verlassen der Karte:** Verlässt der Trupp den Sektor von Manuel oder Tex, nachdem er mit ihm
   geredet, ihn aber nicht angeworben hat, verschwindet die Figur.
3. **Sprüche beim Anwerben** (PATCH194, 59c7c187): Am Ende von `RecruitRPC` sagen die Söldner mit den
   Sprüchen von UB im geladenen Sektor einen Spruch dazu (Manuel `QUOTE_PRECEDENT_TO_REPEATING_ONESELF`,
   Biggens `QUOTE_REFUSAL_TO_JOIN_LACK_OF_FUNDS`, Tex `QUOTE_DEATH_RATE_RENEWAL`): erst die übrigen in
   Teamreihenfolge, dann Gaston, zuletzt der Angeworbene.
4. **Tex** (PATCH143): Bettys Eintrag 11 (freundlich oder direkt angesprochen) sperrt die Oberfläche
   und ruft Tex. Er spült (Aktion 307, `sounds/toiletflush.wav` aus `SOUNDS.SLF`), kommt nach 13374,
   die beiden stellen ihn vor (Betty 35, Tex 13, Betty 36, Tex 14, Betty 37), das zählt als Gespräch
   (Aktion 308), danach ist die Oberfläche frei. Mit Fakt 404 (Kauf eines Tex-Videos) wirbt der Trupp
   ihn an: Aktion 309 setzt die Tarnung (100, Fähigkeit 2 `CAMOUFLAGED`, großes Gesicht `b64c.sti`,
   Augen 13/34, Mund 13/55), Eintrag 15 nimmt ihn auf. Auch ohne Aktion 309 kommt er getarnt.
   Verlässt er das Team für immer, bekommt er die Fähigkeit 2 von vorher zurück (`ub.tex.trait2`).
5. **Biggens' Gebühr** (PATCH142): Die Aktionen 211 und 212 fragen mit UB nach einer einmaligen
   Gebühr (`NS_UB_HIRE_FOR_ONE_TIME_FEE`, eigener Wortlaut EN/DE, Betrag `sSalary`). Ja mit dem Geld:
   eine Buchung `PAYMENT_TO_NPC`, Eintrag 1, Fakt 421. Ja ohne das Geld: nichts gebucht, im nächsten
   Bild ein OK-Fenster (`NS_UB_CANNOT_AFFORD_NPC`), danach Eintrag 0 (feindlich). Nein: Eintrag 0.
   Fakt 423 gilt, wenn der Ventilator in J13 anhält, während Biggens im Team ist.
6. **Biggens' Bomben:** Die Aktionsgegenstände 25 und 26 in I13 halten den Söldner an und bringen
   Biggens' Einträge 17 und 16, solange er weder im Team noch tot ist und den Eintrag nicht gesagt
   hat. Die Ausgänge 12422 und 12423 nach I13-1 sind gesperrt, solange Biggens nicht im Team und der
   Eingang nicht eingestürzt ist. Aktion 305 (Biggens an 15621, Eintrag 15) zündet die Fernzünder mit
   Frequenz 51. Die Kartenbombe auf 12421 bringt den Eingang zum Einsturz, einmal je Spiel
   (`ub.biggens.detonated`): Schutt auf 12745, keine Ausgänge in I13, in I13-1 die Dekorationen 5 und 6
   und kein Ausgang 12897, alles in den Temp-Dateien beider Karten.
7. **Manuel** (PATCH187) und **Rudy** brauchen außer den Plätzen keinen Code, ihre Skripte laufen seit
   5a; Rudys Einträge sehen jetzt die Fakten 421 und 423.

**Entscheidungen.**

1. Die Abläufe stehen in den UB-Skripten. Code gibt es nur für die Aktionen 305 und 307 bis 309, die
   Antwort auf 211/212, die Aktionsgegenstände 25 und 26 und das, was das Original außerhalb der
   Skripte tut.
2. Bettys Sprüche 35 bis 37 sind Einträge ihres Skripts, kein Handelsbildschirm (berichtigt die
   Notiz von 5c). Das Original definiert `SK_QUOTES_INTRO_TO_TEX`, benutzt es aber nirgends.
3. Die Gebühr ist der neue String des Fork, weil der Text im Original im Programm steht.
4. PATCH186 (John Kulba) entfällt, ebenso der Import von JA2-Spielständen (Nutzerentscheidung).

**Fehler des Originals, hier behoben** (im Code vermerkt):

- **Bettys Eintrag 11 ohne Tex:** Das Original sperrte die Oberfläche für immer, wenn Tex nicht kommen
  konnte (tot, angeworben, gegangen, noch nicht erschienen). Jetzt gilt der Eintrag nur, wenn Tex im
  geladenen Sektor lebt, mindestens `OKLIFE` hat und nicht im Team ist.
- **Ausgang 12423:** Das Original sperrte nur 12422, über 12423 daneben kam man an den Bomben vorbei.
  Jetzt sind beide gesperrt (beide führen nach I13-1, der Selbsttest prüft es).
- **Schutt bleibt liegen:** Die Bombe auf 12422 bringt den Eingang zuerst zum Einsturz, die späteren
  Bomben daneben zerstörten im Original den Schutt auf 12745 wieder, der Eingang sah danach offen aus.
  Der Schutt widersteht jetzt Explosionen (`UB::KeepsMineRubble`).
- **Eintrag vom Typ 22 gezählt:** Beim Laden der Temp-Datei zählt der Eintrag zu den zurückgeschriebenen
  (`uiNumberOfElementsSavedBackToFile`), im Original nicht.
- **Fenster „zu wenig Geld“:** Es wartet, solange ein anderes Fenster offen ist (das Original verlor es
  dann). Sein Schließen bringt Eintrag 0 der Figur des Gesprächs; das Original nahm fest Biggens, auch
  wenn Iggy (068) oder Gerard (115) gefragt hatten, Biggens wäre dann aus der Ferne feindlich geworden.
- **Tex' Fähigkeit beim Ende des Vertrags:** Das Original setzt `NO_SKILLTRAIT`, hier kommt der Wert
  von vorher zurück. Laut Daten ist das `NO_SKILLTRAIT` (Selbsttest `tex`), also gleich dem Original.

**Wie ausgeliefert, bewusst nicht geändert:**

- Wird Biggens entlassen und wieder angeworben, fragt sein Eintrag 20 erneut und kassiert erneut.
- Iggy (068) und Gerard (115) fragen in den UB-Daten ebenfalls mit 211/212, also auch nach einer
  einmaligen Gebühr.
- „Nein“ und „zu wenig Geld“ machen Biggens feindlich (Eintrag 0, Fakt 427).
- Stirbt Biggens vor der Sprengung, bleiben die Ausgänge in I13 für immer gesperrt. Der Weg ist
  optional, I13-1 erreicht man von J13-1 aus.
- Ein Söldner, der über eine Warnung weitergeht, bleibt auf dem nächsten Warnfeld stehen.
- Ist der Weg nach 13374 versperrt, bleibt die Oberfläche wie im Original gesperrt, bis Tex ankommt.

**Spielstände.** `UB::STATE_VERSION` ist 14, die Mod 0.14.0. Neue Schlüssel mit Standardwerten:
`ub.npc.placed` (0), `ub.tex.trait2` (fehlt: `NO_SKILLTRAIT`) und `ub.biggens.detonated` (false).
Der Merker für das Fenster „zu wenig Geld“ ist nicht gespeichert, es kommt im nächsten Bild. Der
Schritt von 13 auf 14 in `UB::MigrateLoadedState` (nach dem Schritt auf 13), nötig nach Regel 2,
weil Profilsektoren und Fakt 421 außerhalb von `ub.*` liegen:

- **Manuel** (Bit fehlt): Hat der Trupp nur H10 betreten, lebt Manuel, ist nie angeworben und steht
  noch in I9 (aus den Daten), kommt er nach H10. Hat der Trupp H10 oder I9 betreten oder ist Manuel
  angeworben oder tot, gilt er nur als gesetzt.
- **Tex** (Bit fehlt): Angeworben oder tot gilt er als gesetzt. Sonst, hat der Trupp I10 betreten und
  gilt Fakt 402, kommt er nach I10 (`UB::PlaceCompanion`).
- **Bettys Eintrag 11:** Ist er gesagt, aber Tex nie angesprochen, angeworben oder tot, kam er in 5a
  bis 5c ohne Tex. Er ist dann wieder offen, und die Sperre der Oberfläche, die er hinterließ, endet
  in einem in I10 geladenen Spielstand.
- **Biggens** angeworben (`PROFILE_MISC_FLAG_RECRUITED`): Fakt 421 ohne Buchung; dazu im Team und Fakt
  422 (Ventilator angehalten): Fakt 423.
- `ub.biggens.detonated` und `ub.tex.trait2` brauchen keinen Schritt, vor 5d taten die Aktionen 305
  und 309 nichts.

**Grenzen.**

- Ein alter Spielstand, der in I10 (oder in H10 mit Manuel) geladen wird, zeigt Tex (Manuel) erst nach
  dem nächsten Betreten. Hat Betty dort Eintrag 11 schon gesagt und Tex danach angesprochen, kommt
  keine Vorstellung mehr.
- **Biggens' Eintrag 15 in alten Spielständen:** Lief er in 5a bis 5c (Aktion 305 tat nichts), gingen
  die Bomben nie hoch, und der Eintrag kommt nicht wieder. Die Ausgänge in I13 sind dann gesperrt wie
  nach einem echten Einsturz, aber es liegt kein Schutt auf 12745, der Ausgang 12897 von I13-1 nach
  oben bleibt, und die Bomben bleiben scharf, ohne dass der Zünder des Spielers sie erreicht. Ein Trupp
  aus I13-1 verlässt I13 über die Kartenränder. Der Schritt auf 14 holt die Sprengung nicht nach: Beim Laden
  schreibt das Spiel keine Temp-Dateien der Karten (`LOADING_SAVED_GAME`), und die Welt von I13 ist
  meist nicht geladen. Der Weg ist optional (siehe oben).
- Fakt 423 kommt nicht nachträglich für einen Ventilator, der in 5d ohne Biggens anhielt, auch nicht,
  wenn Biggens später dazukommt (wie im Original). Nur der Schritt auf 14 setzt ihn für alte
  Spielstände, wenn der Ventilator steht und Biggens im Team ist.
- Jerry verlässt H7 beim Verlassen nicht (das Original entfernt ihn). Erledigt in 5e.
- Den Weg über Biggens' Eintrag 12 nach 9 und Aktion 211 mit UB prüft kein Selbsttest, nur der über
  die Einträge 18, 19 und Aktion 212; der Code behandelt 211 wie 212.
- **Fakt 405 und die Barrett** (zu „Nie zwei Barretts“ in 5c): Fällt Rauls Bestellung der Barrett weg,
  gibt die Regel des Tages sie ihm ohne Fakt 405. Das ist richtig, denn er hatte sie beim letzten
  Besuch des Spielers schon.

Prüfung: Unit-Tests `UBCompanions.*`, `UnfinishedBusiness.*`, `SaveLoadMap.*`; die Selbsttests
`recruit`, `tex`, `biggens-bombs`, `fan`, `bloodcats-betty`, `dialogue`, `dealers`,
`trade-before-battle` und `migration` (README) und die Sichtprüfung (Tex' Toilette und Gang, getarntes
Gesicht, Biggens' Frage und Fenster auf Deutsch und Englisch, Explosion und eingestürzter Eingang in
I13 und I13-1).

## Etappe 5c: Betty, Raul, Quests 24 bis 26, Quest-Mails

Betty, Raul und die Folgen des Laptops
([Plan](../superpowers/plans/2026-12-22-unfinished-business-stage-5c.md), 9871667a3, bf5657be0,
e188ec075, c8fa60191, 09b3549f1, 8276b0f3b und der Commit mit diesem Absatz). Ohne UB bleibt JA2
unverändert: Devin und Perko auf den Plätzen von Betty und Raul, Blutkatzen, Preise, Sprüche, Mails,
Absender und Anheuern.

**Ablauf.**

1. **Folgen von Quest 24** (`UB_QuestMails`, über `UB::OnLaptopFixed`): Der Kauf von Bettys Sender
   schaltet die Geschenke von A.I.M. und M.E.R.C. an, macht Enricos „Verstanden“ fällig und schickt in
   der Reihenfolge des Originals: Pilot vermisst, Kontakt aufnehmen, A.I.M.-Werbung 1, M.E.R.C.-Werbung 1,
   A.I.M.-Werbung 2, Manuel (nur mit Manuel im Team), Miguel Hallo. Danach wie seit 5b die wartenden
   Antworten von A.I.M. und die Erinnerung von I.M.P., zuletzt die Mails der Sektoren, die betreten
   wurden, während der Laptop kaputt war. Das alles einmal je Spiel (`ub.laptop.quest_end`).
2. **Enricos „Verstanden“:** Öffnen der Mail „Kontakt aufnehmen“ plant Ereignis 83 auf 2 bis 4 Stunden
   später. Es schickt „Verstanden“ einmal, auch wenn die Mail mehrmals geöffnet wurde.
3. **Mails der Sektoren** beim ersten Betreten in der Taktikansicht (nicht beim Laden): J11 oder I12
   an der Oberfläche bringt Miguels Entschuldigung, mit Manuel im Team seine Mail über Manuel; J13
   bringt „Miguel krank“; der Tunnel J14-1 Enricos „Pilot gefunden“, wenn Jerry lebt. Solange der
   Laptop kaputt ist, warten sie. Miguels Absender („Miguel Cordona“) ist ein neuer String in allen
   Sprachen, weil das Original ihn im Programm hat.
4. **Geschenke:** Ein angeheuerter Söldner von A.I.M. bekommt das Kampfmesser (Gegenstand 69 der UB-Daten),
   einer von M.E.R.C. (auch Gaston und Stogie) nach dem Schirm Feldflasche, Uhr und Messer. I.M.P. und
   angeworbene Figuren bekommen nichts.
5. **Specks zweite Begrüßung** (88 bis 93) beim ersten Besuch der M.E.R.C.-Seite nach dem Reparieren,
   nach seiner Einführung, einmal je Spiel.
6. **Quest 25 (Bettys Blutkatzen):** Stirbt die letzte Blutkatze in I10 an der Oberfläche, gilt Fakt
   420, Betty und Raul bekommen sofort Ware, und ein Söldner mit den Sprüchen von UB, nicht Tex, sagt
   es. Die Quest muss dafür nicht laufen. Betty beendet sie im Gespräch (Einträge 15 und 20, Erfahrung
   für den Trupp); der Verlauf nennt die Quest von UB, das Spiel geht weiter.
7. **Bettys Handel:** Spruch 34 beim Kauf von `PORNOS`, vier Zufallssprüche (12, 13, 38, 39), Spruch 40
   für angebotene Waffen und Munition. Fakt 403 bei mindestens 10 Dollar vom Konto, 404 beim Kauf eines
   Tex-Videos, das den Preis des Gegenstands kostet.
8. **Quest 26 (Rauls Muskete):** Der erste Handel, solange Raul die Barrett hat, bringt die Sprüche 46
   und 47 und startet die Quest. Für die Muskete zahlt er 1 Dollar (Spruch 48), nimmt der Spieler sie
   zurück, sagt er einmal 49 und zahlt danach 100 (Spruch 50). Der Verkauf bringt Spruch 51, beendet
   die Quest und halbiert den Preis der Barrett. Muskete und Kanonenkugeln kommen nicht in seinen
   Bestand. Fakt 407 bei mindestens 100 Dollar, Fakt 405, wenn er neue Ware hat (sein Handel löscht ihn).
9. **Rauls Selbstmord (Aktion 306):** Ist Raul im geladenen Sektor, bekommt er 5 Lebenspunkte, und eine
   Handgranate explodiert auf seinem Feld. Gesprengt nimmt er Ware und Geld mit, zwei Söldner mit den
   Sprüchen von UB reden darüber (`QUOTE_GREETING`, `QUOTE_SMALL_TALK`), und beim Verlassen des Gesprächs
   kommt kein Spruch über ihn. Anders getötet lässt er alles fallen, jeden Gegenstand mit einer Falle
   von 4 bis 9, das Geld mit 10. Betty stirbt ohne Fallen.
10. **Tunnel ohne Mail (wie im Original):** Ist Jerry tot, kommt „Pilot gefunden“ nicht, das Bit des
   Tunnels wird trotzdem gesetzt. Die Mail kommt also auch später nicht.

**Entscheidungen.**

1. Feste Nummern der Mails in `UB_EMail.h` (Anfang und Länge in `EMAIL25.EDT`); der Selbsttest
   vergleicht jeden Betreff mit der Datei. Miguel hat den Absender 51 (`AIM_SITE + 1`, wie im Original).
2. Die Folgen von Quest 24 hängen an `UB::OnLaptopFixed` und laufen einmal, auch wenn die Quest ein
   zweites Mal endet.
3. Rauls Merker stehen unter `ub.raul.*`, nicht in `ubSpecificDealerFlags`, damit der gespeicherte
   Händlerzustand nichts Neues trägt.
4. Texs Vorstellung bei Betty (Sprüche 35 bis 37) gehört zu 5d. Berichtigt in 5d: Es sind Sprüche
   ihres Skripts (Einträge 11 bis 13), nicht des Handelsbildschirms.

**Fehler des Originals, hier behoben** (im Code vermerkt):

- **Vorrang bei J11/I12:** Das Original prüft `(J11) || (I12 && z == 0)`, J11 zählte damit auf jeder
  Ebene. Jetzt `(J11 || I12) && z == 0`.
- **Bettys Quest-Ware an Fakt 420** statt an „Quest 25 erledigt“: Im Original füllte der Tod der
  letzten Katze sofort auf, aber die Pflege um Mitternacht nahm die Ware wieder weg, solange der
  Spieler nicht mit Betty gesprochen hatte. Erste-Hilfe-Kästen, Medikits, Compound 18, Keramikplatten
  und Lame Boy hängen jetzt an Fakt 420. Der Sender bleibt an Quest 24 gebunden.
- **Fakt 405 auf jedem Weg:** Das Original setzt ihn nur, wenn eine Bestellung von Raul eintrifft.
  Jetzt auch bei erster Verfügbarkeit und beim sofortigen Auffüllen.
- **Nie zwei Barretts:** Kauft ein simulierter Kunde in der Pflege Rauls Barrett, bestellt Raul eine
  neue, und die Regel des Tages gibt ihm sofort wieder eine. Im Original blieb die Bestellung stehen,
  und das sofortige Auffüllen beim Tod von Bettys Blutkatzen lieferte sie ohne die Regel: zwei
  Barretts bis Mitternacht, oder eine nach dem Verkauf. Jetzt gilt die Regel auch nach dem sofortigen
  Auffüllen, und eine Bestellung der Barrett entfällt.
- **Werfer der Granate:** Das Original übergibt Rauls Profilnummer 74 als Soldatennummer des Werfers.
  Jetzt ist Raul selbst der Verursacher.
- **Rauls Eintrag 52:** Das Original ruft beim Verkauf der Muskete `TriggerNPCRecord(RAUL, 52)`. Rauls
  Skript (`074.NPC`) hat 50 Einträge (`NUM_NPC_QUOTE_RECORDS`), das Original las über das Feld hinaus.
  Zeile 52 der EDT-Datei ist ein Satz aus Eintrag 4 („Sektor nicht sicher“), Spruch 51 trägt den
  Verkauf schon. Der Aufruf entfällt.
- **Geschenke ohne Platz:** Hat ein Söldner keinen freien Platz, entfällt mit UB der Schirm oder das
  Geschenk (`AddItemToMerc`). Das Original prüft nur mit einer Assertion, ein Release-Build ließ den
  Gegenstand ebenso weg. Der Helfer von JA2 hätte die achte kleine Tasche überschrieben.

**Berichtigt gegenüber der Recherche:** Die Recherche nannte für „Verstanden“ die Bedingung „außer wenn
vorher eine Sektor-Mail kam“. Das stimmt nicht: Bit `0x01` setzt nur „Verstanden“ selbst.

**Patches.** PATCH097 (Laptop-Quest) ist erledigt: zu Quest 24, kaputtem Laptop, zurückgehaltenen
Mails und Sender (5b) kommen die Mails zu Quests, „Verstanden“, die Mails der Sektoren, die Geschenke
und Specks zweite Begrüßung. Von PATCH096 (Quests von UB) sind die Quests 24, 25 und 26 dazugekommen.

**Spielstände.** `UB::STATE_VERSION` ist 13, die Mod 0.13.0. Neue Schlüssel mit Standardwerten
(„noch nicht passiert“): `ub.laptop.quest_end`, `ub.laptop.gifts`, `ub.mail.understanding_due`,
`ub.mail.sector_flags`, `ub.raul.blown_up`, `ub.raul.barrett_half_price` und
`ub.raul.said_48`/`said_49`/`said_50`. Specks zweite Begrüßung benutzt den vorhandenen Merker
`ub.speck.said_88`. Der Schritt von 12 auf 13 in `UB::MigrateLoadedState` (nach dem Schritt auf 12):

- **Laptop schon repariert** (Sender in 5b gekauft, oder ein Spielstand von 5a mit getragenem Sender,
  den der Schritt auf 12 als eingebaut erkennt): Die Mails der Quest 24 kommen einmal, Geschenke und
  „Verstanden“ werden fällig, und die Mails der schon betretenen Sektoren kommen. Die Antworten von
  A.I.M. und die Erinnerung von I.M.P. kamen schon in 5b und kommen nicht noch einmal. Ein Spielstand
  mit kaputtem Laptop bekommt beim Laden nichts, beim Kauf alles.
- **Bettys Blutkatzen tot** (I10 betreten, keine Katze mehr auf der Strategiekarte, Fakt 420 nicht
  gesetzt): Fakt 420, Betty und Raul bekommen sofort ihre Ware, ohne Spruch. Sonst verschwände
  Bettys Ware um Mitternacht nie wieder. I10 hat in den UB-Daten Blutkatzen (Selbsttest
  `bloodcats-betty`).
- **Raul:** Die neuen Schlüssel brauchen keinen Schritt, vor 5c tat Aktion 306 nichts, und es gab keine
  Musketenregeln. Wer vor 5c schon mit Raul gehandelt hat, bekommt Quest 26 beim nächsten Handel, solange
  Raul die Barrett hat (gewollt).

**Grenzen.**

- Der Ausschluss von Tex beim Spruch über die toten Blutkatzen prüft seit 5d `bloodcats-betty` mit
  angeworbenem Tex.
- Blutkatzen sind neutral, bis sie den Trupp bemerken. Eine noch neutrale Katze zählt beim Tod nicht
  (wie in JA2 und im Original), Fakt 420 käme dann nicht. Im Spiel greifen sie vorher an.
- Das Original bewertet einen Gegenstand auf dem Tisch nur einmal: Eine zurückgenommene und wieder
  hingelegte Muskete bekommt keinen neuen Preis. Spruch 50 und 100 Dollar kommen, wenn sie wieder aus
  dem Inventar angeboten wird.
- Mehrmaliges Öffnen von „Kontakt aufnehmen“ plant mehrere Ereignisse 83 (wie im Original), es kommt
  trotzdem nur ein „Verstanden“.
- Ein Spielstand, dem `ub.laptop.quest_end` fehlt, obwohl die Mails schon kamen, bekäme sie beim
  Schritt auf 13 noch einmal. Das gibt es nur, wenn jemand die Schlüssel von Hand entfernt.

Prüfung: Unit-Tests `UBQuestMails.*`, `UnfinishedBusiness.*`; die Selbsttests `laptopquest`,
`hiring`, `dealers`, `bloodcats-betty`, `raul-suicide`, `dialogue` und `migration` (README) und die
Sichtprüfung (Absender Miguel, Specks zweite Begrüßung, Rauls Explosion).

## Etappe 5b: Absturz, Jerry, kaputter Laptop

Absturz und Laptop ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-5b.md),
bdab55347, a7352f8e5, dad206be1, c0a876ca8, 1f52aa66a, d3f4be06c, der Commit für spätere Söldner und
Spielstände, der Dokumentationscommit danach und die Korrekturen nach dem Review: 2c013ab2c, 14e5f95f3,
f0ae9c002 und der Commit mit diesem Absatz). Der Spielbeginn läuft wie im ausgelieferten UB, also
mit den Stellen, die der veröffentlichte Quelltext mit `//AA` abschaltet (Entscheidung des Nutzers).
Ohne UB bleibt JA2 unverändert: Hubschrauber, Anheuern, Laptop, Mails, Handel und Spielstände.

**Ablauf.**

1. **Karte vor dem Flug:** Jerry begrüßt den Trupp und lässt die Zeit erst laufen, wenn er mit ihm
   zufrieden ist: mehr als 6 Söldner lehnt er ab (beim zweiten Mal immer wieder derselbe Satz),
   bei weniger als 6 fragt er einmal nach, mit genau 6 fliegt er los, ohne Söldner bittet er um
   welche. Wer auf 6 aufstockt und zur Karte zurückkommt, hört „volle Ladung“ (Zitat 24). Sein Satz
   zum Aufbruch (21) führt zum Video des Absturzes (`UB_JerryMap`).
2. **Absturz in H7:** Die Söldner liegen am Boden, verlieren 3 bis 7 Lebenspunkte und Atem, haben
   keine Aktionspunkte und stehen nach den Zeiten des Originals nacheinander auf. Gaston, Stogie und
   der eigene Charakter sagen dabei etwas, die anderen fluchen. Die Bedienung bleibt gesperrt, bis
   alle stehen. Jerry liegt auf Feld 15109 und steht als Letzter auf, die Antenne des Laptops knackt
   unter ihm (`UB_GameStart`).
3. **Jerrys Gespräch:** 4 Sekunden später meldet ein Fenster, dass die Antenne kaputt ist (eigener
   Wortlaut, Deutsch und Englisch). Danach erzählt Jerry (Eintrag 10, Aktion 301), alle Söldner mit
   den Zitaten von UB antworten, Jerry schließt (Eintrag 11, Aktion 302). Einer findet die Ausrede
   lahm, ein anderer friert 15 Sekunden später, dann sagen alle, was sie von den anderen halten.
4. **Kaputter Laptop (Quest 24):** Jede Webseite zeigt den kaputten Link, also kann niemand
   angeheuert werden. Die Antworten von A.I.M. und die Erinnerung von I.M.P. warten. Sind alle Söldner
   tot, während der Laptop kaputt ist, meldet die Karte nach einer Weile, dass niemand mehr angeheuert
   werden kann (`UB_Laptop`).
5. **Bettys Sender** (125 Dollar; das Startgeld reicht, wenn es nicht schon für Söldner ausgegeben
   ist, sonst verkauft der Trupp Betty Ausrüstung): Der Kauf baut ihn in den Laptop ein,
   er kommt nicht in die Hand. Ein Fenster sagt es, danach ist Quest 24 erledigt, die wartenden Mails
   kommen, und beim Verlassen des Handels sagt ein Söldner einmal, dass der Laptop wieder geht.
6. **Später angeheuerte Söldner** kommen ohne JA2-Hubschrauber. Das Original fliegt nur nach Omerta
   (A9), das es in UB nicht gibt. Söldner von A.I.M., M.E.R.C. und I.M.P. kommen deshalb am Nordrand
   ihrer Landezone an, auch in H7 (dort nicht auf dem Feld 4379 aus Omerta), und die Gegner der
   Landezone werden nicht vorher entfernt. Wohin die Landezone gelegt werden kann, regelt weiter
   `CheckForValidArrivalSector`.
7. **Die Meldung beim Anheuern** (wann und wo der Söldner ankommt) kommt erst nach Jerrys Gespräch
   (`fShowMercDestinationDialogWhenHiringMerc` des Originals). Vor dem Flug gibt es noch keine
   Landezone zu nennen.

**Entscheidungen.**

1. Ausgelieferte Fassung: Absturz mit Liegen und Aufstehen, Jerry, kaputter Laptop, Jerrys Gespräch
   auf der Karte vor dem ersten Zeitraffer.
2. Der Sender repariert den Laptop schon in 5b, damit der Stand spielbar bleibt. Was im Original
   sonst am Ende von Quest 24 hängt (Mails zu Quests, Geschenke, Specks zweite Begrüßung, Mails der
   Sektoren), kommt in 5c.
3. Sind alle Söldner tot und der Laptop kaputt, kommt eine Meldung, kein erzwungenes Spielende. So
   macht es das ausgelieferte Spiel (`HandleWhenPlayerHasNoMercsAndNoLaptop`); der Plan hatte ein
   Spielende angenommen.
4. Spätere Söldner kommen ohne Hubschrauber an ihren Zielsektor, wie im Original.
5. Jerrys Prüfung in `AllowedToTimeCompress` ist im veröffentlichten Quelltext ohne `//AA`
   auskommentiert. Ohne sie käme nie Satz 21 und nie das Video. Sie gehört deshalb zur
   Abschaltung und ist wieder an (Kommentar in `Map_Screen_Interface_Bottom.cc`).
6. Jerrys Sätze 12 (zu viele, noch einmal) und 25 (keine Söldner) kommen bei jedem Versuch, wie im
   Original. Sonst bliebe der Spieler ohne Antwort.

**Abweichungen vom Original** (im Code vermerkt):

- Die Zeiten zum Aufstehen werden bei der Landung an die Söldner verteilt, die da sind, nicht beim
  Anheuern. Das Original setzt seine Tabelle beim Laden zurück, ein Spielstand zwischen Anheuern
  und Landung konnte doppelte Zeiten geben. Die Verteilung ist dieselbe.
- Geht der Ereignis-Eintrag eines Söldners verloren, der gerade aufsteht (die Warteschlange der
  Dialoge wurde geleert, etwa durch einen Kampf), steht er sofort auf. Sonst bliebe die Sperre der
  Bedienung für immer. Ein Söldner, der während der Szene stirbt, den Sektor verlässt oder bewusstlos
  wird, scheidet aus der Szene aus.
- Im Rundenkampf kann ein Söldner beim Aufstehen geduckt stehen bleiben, wie im Original. Er liegt
  aber nicht mehr hilflos da und lässt sich steuern.
- Laden beendet Jerrys Gespräch sofort mit Aktion 302 (der Rest steht nicht im Spielstand), und
  Söldner, die gerade aufstanden, stehen sofort.
- Bleibt Jerrys Gespräch hängen, weil seine Einträge abgeschnitten wurden (ein Eintrag lässt sich
  nicht sagen, ein Kampf leert die Warteschlange), endet es nach 3 Sekunden ohne jedes Gespräch mit
  Aktion 302. Das Original hat dieselbe Lücke.
- Das Fenster mit Jerrys Antenne ist ein Meldungsfenster mit OK statt des Textfeldes oben, das sich
  mit einem Klick schließt, und hat eigenen Wortlaut. Den Wortlaut auf Deutsch prüft die
  Sichtprüfung.
- Jerrys Begrüßung kommt beim nächsten Besuch der Karte, wenn sie verloren ging (wer die Karte im
  Original in der ersten Sekunde verließ, hörte sie nie). Ein Satz, den Jerry gleich sagen wollte,
  wird beim Verlassen der Karte und beim Laden vergessen.
- Satz 21 verlässt die Karte erst, wenn niemand mehr spricht. Der Fork lässt den Wechsel zum Video
  vorher nicht zu.
- Satz 25 (keine Söldner) nur vor dem Flug, sonst spräche Jerry später auf der Karte, vielleicht
  nach seinem Tod.
- Der kaputte Laptop gilt als „Quest 24 läuft“, das Original prüft „Quest 24 nicht erledigt“. Nach
  dem Absturz ist das dasselbe, und vorher kann kein Söldner sterben.
- Verlässt der Spieler den Handel, bevor das Fenster zum Sender kam, ist Quest 24 trotzdem erledigt.
  Im Original ginge sie verloren.
- **Meldung zur Antenne außerhalb von H7:** Die Bedienung ist frei, sobald alle stehen, die Meldung
  kommt 4 Sekunden Spielzeit später. Wer sofort zur Karte geht und den Trupp aus H7 führt, bekäme sie
  im Original in irgendeinem anderen Sektor, mit Jerrys Gespräch ohne Jerry. Ist bei Fälligkeit oder
  in der nächsten Taktikansicht nicht H7 geladen, oder ist Jerry dort nicht (mehr) bei Kräften, endet
  das Gespräch still: Quest 24 läuft, der Laptop ist kaputt, das Gespräch gilt als vorbei, und die
  Meldung beim Anheuern ist frei. Es gibt kein Fenster, keine Einträge 10 und 11, keine lahme
  Ausrede, kein „Brr“ und keine Sätze über die anderen. Das gilt auch für einen Spielstand, der so
  gespeichert wurde. Bleibt H7 geladen (etwa nur auf der Karte), kommt die Meldung beim nächsten Blick
  auf H7.
- **Meldung im Kampf:** Ist die Meldung im Rundenkampf fällig (etwa beim Angriff um 07:10 nach
  Zeitraffer), wartet sie bis zum Ende des Kampfes und kommt dann, wenn der Trupp noch bei Jerry in
  H7 ist.
- **Aktion 302 nur einmal:** Kommt Jerrys Eintrag 11 nach dem Ende des Gesprächs (nach der
  Zeitgrenze oder nach dem Laden), sagt niemand etwas zweimal. Aktion 301 wirkt nur während des
  Gesprächs.
- **Jerrys Regel von 6 Söldnern** gilt auch nach Satz 21: Wer anheuert, während die Karte auf das
  Ende von Satz 21 wartet, hört beim nächsten Versuch wieder Satz 11 oder 12.

**Fehler des Originals, hier behoben:**

- **Jerry und Zitat 80:** Das Original fragt beim Aufstehen auch Jerry nach dem Satz für den eigenen
  Charakter, weil seine Söldnerart so aussieht. Er hat diesen Satz nicht und flucht jetzt wie die
  anderen.
- **Aktion 302** sammelt die Söldner mit den Zitaten von UB in eine Liste für drei, ein vierter lief
  darüber hinaus.
- **Niemand wach:** Die Auswahl eines Söldners für die Meldung zog aus einer leeren Liste, wenn alle
  im Sektor bewusstlos waren. Jetzt entfällt die Meldung, und das Gespräch gilt als vorbei.
- **Erinnerung von I.M.P.:** Das Original schickt sie beim Reparieren, wenn die Minuten des Spiels
  größer sind als eine Uhrzeit von Tag 0, also immer. Jetzt kommt sie nur, wenn sie fällig war und
  zurückgehalten wurde.
- **Antwort eines toten Söldners:** Stirbt ein Söldner von A.I.M. auf einem anderen Auftrag, während
  der Laptop kaputt ist, schickte das Original beim Reparieren trotzdem seine Mail „wieder da“. Die
  tägliche Prüfung überspringt Tote, das Nachholen jetzt auch.
- **„Brr, ist das kalt“** nur in H7 an der Oberfläche (Korrektur aus 5a, seit 5b mit Test).

**Patches.** PATCH058 ist mit dfc2997a (Spielbeginn), 15adc32d (Liegen beim Absturz) und 9e543a98
(Jerry und Absturzszene) erledigt. PATCH097 (Laptop-Quest) ist teilweise da: Quest 24, kaputter
Laptop, zurückgehaltene Mails und der Sender; die Mails zu Quests folgen in 5c. PATCH169 (verzögerte
Zitate) füllt jetzt `DQ_JERRY_BROKE_TRANSMITTER` und „Brr“.

**Spielstände.** `UB::STATE_VERSION` ist 12, die Mod 0.12.0. Neue Schlüssel mit Standardwerten:
`ub.crash.getup` (liegende Söldner), `ub.crash.jerry` (Jerrys Gespräch), `ub.jerry.map_quotes`
(Jerrys Sätze auf der Karte), `ub.laptop.imp_reminder_held`, `ub.laptop.fixed_quote` und
`ub.laptop.player_lost`. Der Schritt von 11 auf 12 in `UB::MigrateLoadedState`:

- Spielstand von 5a **vor der Landung:** Jerry bekommt seinen Platz in H7 (Feld 15109), den 5a nie
  gesetzt hat. Alles andere kommt mit dem Flug.
- Spielstand von 5a **nach der Landung** (Trupp in H7 oder Video gespielt): niemand liegt, Jerrys
  Gespräch ist vorbei, Quest 24 läuft, der Laptop ist kaputt. Trägt ein Söldner schon Bettys Sender
  (in 5a ein gewöhnlicher Gegenstand), ist er im Laptop: Quest 24 ist erledigt, der Söldner behält
  den Gegenstand, und niemand sagt mehr etwas dazu. Ein Sender, der irgendwo am Boden liegt, zählt
  nicht.

**Grenzen.**

- Die Meldung „alle tot“ ist nur mit Lebenspunkten 0 und dem Aufruf der Prüfung getestet, nicht über
  einen echten verlorenen Kampf. Die drei Aufrufe stehen an denselben Stellen wie im Original.
- Kaufte der Spieler zwei Sender in einem Handel, würden beide bezahlt und keiner ausgegeben. Betty
  hat nie mehr als einen, das ist praktisch nicht erreichbar.
- **Spielstände von 5a nach der Landung:** Ist Betty dort tot oder feindlich, bleibt der Laptop nach
  dem Schritt auf Version 12 für immer kaputt, und niemand kann mehr angeheuert werden. Das hat der
  Spieler in 5a nicht gewählt; es ist selten und wird nicht abgefangen. Sind in einem solchen
  Spielstand alle Söldner tot, prüft der Schritt das am Ende, und die Meldung „alle tot“ kommt wie
  nach einem Tod.

Prüfung: Unit-Tests `UBGameStart.*`, `UBJerryMap.*`, `UnfinishedBusiness.*`; die Selbsttests
`crashscene`, `jerrymap`, `laptopquest`, `hiring` und `migration` (README) und die Sichtprüfung
des Spielbeginns.

## Etappe 5a: Grundlagen für Dialoge, lesbare Spielstände

Grundlagen für Dialoge ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-5a.md),
ebf9bb154, 88814bfb6, bfb3f963a und der Commit „Keep the saves of Unfinished Business readable“ mit
dem Dokumentationscommit danach). Die Skripte der Figuren laufen mit den Kennzeichen, Aktionen und
verzögerten Zitaten von UB, und Spielstände ab 5a bleiben in allen späteren Teilen lesbar. Ohne UB
bleibt JA2 unverändert: Kennzeichen über 368 in Skripten werden weiter abgeschnitten, alle Aktionen,
Ereignisse, Zitate, die Zufallsfolge und die Spielstände sind wie vorher.

**Feste Nummern.** Sie stehen im Spielstand und ändern sich ab jetzt nicht mehr:

| Was | Nummern | Wo |
|---|---|---|
| Kennzeichen (Fakten) | 400 bis 431 wie im Original; 400-407 und 412-424 mit den Namen des Originals, 425-431 haben dort keine Namen (nur Skripte benutzen sie) | `Facts.h` |
| Quest | 26 `QUEST_FIND_ANTIQUE_MUSKET_FOR_RAUL` | `Quests.h` |
| Strategieereignisse | 80 verzögertes Söldnerzitat, 81 „jemand im Sektor“, 82 Warnung H8, 83 Enricos Mail „Verstanden“ (83 seit 5c, 81 und 82 seit 5e) | `Game_Event_Hook.h` |
| Pseudo-Zitate | `DQ_*` mit den Werten der `DQ__*` des Originals (0xff00 und 0xfff0 bis 0xffff) | `UB_Dialogue.h` |
| NPC-Aktionen | 301, 302, 304 bis 310 wie im Original, 303 gibt es dort nicht | `UB_Dialogue.h` |

**Aktionen in 5a.** 304 setzt Kennzeichen 413, danach sagt ein Söldner beim Verlassen von Betty, Raul
oder Rudy etwas über sie. 310 öffnet das Handelsfenster des Händlers, dessen Eintrag die Aktion
auslöst. Die übrigen (301, 302, 305 bis 309) schreiben nur ins Protokoll, welcher Teil sie füllt (5b,
5c oder 5d). Verzögerte Zitate laufen über Ereignis 80 und überstehen Speichern und Laden. Die
Hilfsfunktionen für die „neuen Söldner“ von UB (Gaston, Stogie, Tex, Biggens, Manuel und der
Spielercharakter) stehen in `UB_Mercs.h`; spätere Teile benutzen sie, statt die Listen neu zu bauen.

**Fehler des Originals, hier behoben** (Entscheidung des Nutzers):

- **Zählung mit -1:** Das Original kehrt beim Verlassen eines Händlers zurück, wenn „kein passender
  Söldner“ da ist, prüft dafür aber auf -1. Die Zählung liefert dann 0, also griff die Prüfung nie, und
  Kennzeichen 413 wurde beim ersten Versuch gelöscht. Jetzt bleibt 413 gesetzt, bis ein passender
  Söldner im Sektor ist. **Kennzeichen 413 kann deshalb lange gesetzt bleiben.** Ist ein passender
  Söldner im Sektor, aber zu weit weg, wird es wie im Original gelöscht.
- **Assert bei anderen Figuren:** Nach dieser Korrektur wäre das `AssertMsg` des Originals für andere
  Figuren mit Kennzeichen 413 erreichbar. Andere Figuren werden jetzt übergangen.
- **310 als Verlassen des Händlers:** Aktion 310 schließt das Gesprächsmenü auf dem Weg ins
  Handelsfenster. Das Original erkennt das nur am Menüeintrag unter dem Mauszeiger, der beim Sprechen
  zurückgesetzt wird, und zählte es als Verlassen. Jetzt kommt dort kein Zitat, es kann beim Schließen
  des Handelsfensters kommen.
- **„Brr, ist das kalt“:** Die Bedingung des Originals (`x != 7 || y != 8 && z != 0`) bindet falsch,
  ein Söldner an der Oberfläche nördlich oder südlich sagte den Satz trotzdem. Jetzt nur in H7 an der
  Oberfläche.
- **Weitere Abweichungen:** John Kulba zählt nicht zu den neuen Söldnern (ohne Import nie im Team).
  Statt einer festen Tabelle mit sieben Plätzen und `Assert` gibt es Listen. Das Handelsfenster beim
  Schließen bekommt den Händler selbst, nicht die veraltete Figur des Gesprächsmenüs.

**Spielstände.** `UB::STATE_VERSION` ist 11, die Mod 0.11.0. 11 ist die älteste lesbare Version
(`UB::OLDEST_READABLE_STATE_VERSION`). Ältere Spielstände (bis 10) lehnt das Spiel weiter ab, ihre
Skripte sind mit abgeschnittenen Kennzeichen gespeichert; neuere ebenso. Ist die Version im Spielstand
nicht lesbar, entscheidet die Version der Mod (ab 0.11.0 lesbar, aber nicht neuer als die laufende
Mod), und der Spielstand gilt als Version 11. Nach dem Laden bringt `UB::MigrateLoadedState` den Zustand auf die aktuelle Version
und setzt `ub.version` neu.

**Regeln für spätere Teile:**

1. Eine neue Version gibt es nur mit einem Schritt in `UB::MigrateLoadedState` (älteste zuerst) und
   einem Satz im Kommentar von `STATE_VERSION` (`UB_GameStart.h`). Spielstände ab 11 werden nie
   abgelehnt.
2. Jeder neue `ub.*`-Schlüssel hat einen Standardwert beim Lesen („noch nicht passiert“). Dafür
   braucht es keinen Schritt, nur wenn der Standardwert falsch wäre. Alle Leser von 5a tun das schon
   (Hauptquest, Strategie-KI, Besitz, „je befreit“, Specks Merker, Absturzvideo).
   **Einmalige Einrichtungen außerhalb von `ub.*` brauchen dagegen immer einen Schritt.** Was ein
   neuer Teil beim neuen Spiel (`InitNewGame`) oder an einem einmaligen Auslöser einrichtet und was der
   Spielstand außerhalb von `ub.*` speichert (Profile, Kennzeichen, Quests, Bestand der Händler,
   Ereignisse, Plätze von Figuren), fehlt in einem Spielstand, der schon hinter diesem Punkt ist. Der
   Schritt entscheidet aus dem geladenen Spiel, was gilt (zum Beispiel: schon gelandet, also Quest 24
   starten oder den Laptop als repariert behandeln), nicht über einen Standardwert. Die bekannten Fälle
   für 5b bis 5d stehen in [naechste-schritte.md](naechste-schritte.md).
3. Ein Spielstand speichert die NPC-Skripte. Lädt eine neuere Version einen älteren Spielstand,
   ersetzt der Schritt „Skripte neu laden“ (`RefreshAllNPCScripts`) jeden geladenen Eintrag durch den
   aus den Spieldaten und behält je Eintrag nur, ob er gesagt wurde. Die Quelle ist dieselbe, die das
   Spiel beim Laden gewählt hat: die Sicherungskopie einer angeworbenen Figur bekommt ihr eigenes
   Skript, das aktive Skript einer Figur mit Sicherungskopie und das der Söldner das Skript des Teams,
   jede andere Figur ihr eigenes; dazu die Hinweise der Zivilisten. Reparierte Skripte wirken so auch in
   alten Spielständen. **Das Neuladen läuft nur, wenn der Spielstand älter als `STATE_VERSION` ist.**
   Wer ändert, wie Skripte gelesen werden, oder einen Eintrag im Code repariert, erhöht deshalb die
   Version, sonst behalten Spielstände der gleichen Version ihre alten Skripte. Verloren gehen Ziele,
   die ein Skript im Spiel bekam (eine Figur erreicht ihren Platz nicht,
   `ReplaceLocationInNPCDataFromProfileID`); die Figur versucht es dann neu.
4. Zustand, der nur an einer Figur hängt (zum Beispiel zusammengebrochen beim Absturz in 5b), kommt
   nicht in neue Felder von `SOLDIERTYPE`: entweder unter `ub.*` je Profil, oder er endet, bevor
   gespeichert werden kann.
5. Die Nummern oben bleiben. Neue Ereignisse, Kennzeichen oder Aktionen bekommen neue Nummern.

Prüfung: Unit-Tests `NPC.*` (Kennzeichen mit und ohne UB, Neuladen behält „gesagt“) und
`UnfinishedBusiness.*` (lesbare Versionen 11 bis aktuell, 10 abgelehnt, ohne lesbare Version auch
eine neuere Mod abgelehnt, Version für die Migration);
die Selbsttests `dialogue` und `migration` (README).

## Etappe 4: Zusammenfassung

Etappe 4 bringt die Söldner, Gegenstände und Regeln von UB in drei Teilen der Mod: Daten (4a, 4b),
Anheuern und Händler (4c bis 4e) und Post und Specks Sprüche (4f).

| Teil | Inhalt |
|---|---|
| 4a | Figuren aus `JA25PROF.DAT`, Namen und Rollen, fest verdrahtete Figurennummern, Morris |
| 4b | Alle Gegenstände, Waffen und Kaliber von UB, Namen aus `ITMDSC25.EDT` |
| 4c | Anheuern bei A.I.M. und M.E.R.C. (einmalige Gebühr mit Ausrüstung, ohne Kaution und Vertragsende), M.E.R.C. ab Tag 1 mit Gaston und Stogie, Entlassungssperre ab Spalte 14 |
| 4d | I.M.P.: Stufe 4, Calico 950, Fähigkeiten statt Fragebogen, vierte Männerstimme |
| 4e | Die Händler Raul und Betty mit Angebot und Regeln von UB |
| 4f | E-Mails aus `EMAIL25.EDT` und Specks Sprüche von UB |

Entscheidungen des Nutzers für die ganze Etappe:

- **Kein Import** von Söldnern aus JA2-Spielständen (das Original braucht dafür ein Windows-Programm).
  Tex ist im Spiel, John Kulba fehlt.
- **Zahlen und Preise 1:1 aus UB**, nur das Startgeld bleibt wie im Fork.
- **E-Mails und Entlassungssperre** schon in Etappe 4 (4f und 4c), nicht erst mit den Gesprächen.

Spielstände: Seit 4c laden die von 4a und 4b nicht mehr, seit 4f die von 4c bis 4e nicht mehr (Zustand
10, Mod 0.10.0). Ohne UB ändert sich nichts.

## Etappe 4f: E-Mails und Speck

E-Mails und Speck ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-4f.md), 2f22a8595,
0d768a03a und die Korrektur 5aab501f2). Mit UB liest der Laptop `EMAIL25.EDT`, die Mails von UB
kommen zur rechten Zeit, und Speck spricht auf der M.E.R.C.-Seite, was UB für ihn vorsieht. Ohne UB
bleibt JA2 unverändert: alle Mails, Specks Sprüche, der I.M.P.-Code, die Zufallsfolge und die
Spielstände.

**Der Wechsel der Mail-Datei.** `UB::DataFile` ordnet `email.edt` die Datei `email25.edt` zu, und
`EMail.cc` (`LoadEMailText`) fragt sie direkt, denn die Mails haben kein JSON-Format. Auch die Betreffe
beim Laden eines Spielstands kommen so aus der richtigen Datei. Die Anfänge der UB-Mails stehen als
Konstanten in `UB_EMail.h` (`UB::MailText` mit Anfang und Länge), eigene Namen neben den Makros von
JA2. Mails speichern nur Anfang und Länge, daher gilt jeder Spielstand von vorher als
inkompatibel: `UB::STATE_VERSION` ist 10, die Mod 0.10.0.

**Überschneidende Anfänge.** Drei Anfänge von JA2 sind in UB der Anfang einer anderen Mail: 0
(Einführung von I.M.P. in JA2, Enricos Hilferuf in UB), 13 (Erinnerung von I.M.P. in JA2, die Mail
des Piloten in UB) und 176 (Ende der Versicherungsermittlung in JA2, Antwort von A.I.M. für
Meltdown in UB). Die beiden Verteiler (`HandleAnySpecialEmailMessageEvents` für das Lesezeichen von
I.M.P., `HandleMailSpecialMessages` für Namen und Beträge) prüfen UB zuerst und kennen dann nur die
UB-Anfänge, so bekommt Enricos Mail kein Lesezeichen und die Antwort für Meltdown keinen Namen aus
der Versicherung. Auch die Prüfung in `PreProcessEmail`, die den Betreff der I.M.P.-Ergebnis-Mail
überspringt, gilt mit UB nicht.

**Mails in 4f.** Beim Spielstart kommen in dieser Reihenfolge Enricos Hilferuf, das Angebot von
A.I.M. und die Einführung von I.M.P. (wie im Original, Reihenfolge und Absender). Dazu die Erinnerung
von I.M.P. mit demselben Zeitpunkt wie in JA2, die Antworten von A.I.M. auf die Meldungen der
Söldner (ab Anfang 98, je zwei Einträge) und die Erstattungen von A.I.M. (178) und M.E.R.C. (181). Die
Erstattung schickt `RefundMercDismissedBeforeArrival`, einmal je Erstattung, der Name des Söldners
steht im Text (`ModifyInsuranceEmails` über drei Einträge, wie im Original), die Daten sind (0, Profil)
wie dort. Die Erstattung bucht der Fork weiter als Anheuerung mit positivem Betrag (wie das Original);
ein eigener Buchungstext kam nicht dazu.

**Für Etappe 5 bleiben** alle Mails, die an Quests hängen: Pilot und Manuel, die Mails von Miguel (mit
dem Absender „Miguel Cordona“), „Verstanden“, Pilot gefunden, die Glückwünsche des Endes (sechs
Fassungen), die drei Beförderungsmails der Laptop-Quest und die Prüfung `QUEST_FIX_LAPTOP` bei den
Antworten von A.I.M. und der Erinnerung von I.M.P. Zwei Mails schickt auch UB nie (Besorgnis und
Dringend, Zusatzgeld).

**Abgeschaltet wie im Original:**

- Die Mail von M.E.R.C. beim Stufenaufstieg: das Ereignis wird mit UB nicht eingeplant (auch kein
  `Random(60)`, nur mit UB).
- Die Mail über tote, nicht angeheuerte Söldner: Das Original hat die ganze Routine auskommentiert, die
  Mod setzt die drei Werte `unhired_merc_deaths_*` in `game.patch.json` auf 0, also stirbt auch niemand.
- Die Ergebnis-Mail von I.M.P.: `send_profile_results_email` ist mit UB aus (`imp.patch.json`). Damit
  gibt die Rückfallnummer `PLAYER_GENERATED_CHARACTER_ID + iVoiceId` in `EMail.cc` mit der Stimme 6
  (Profil 57, kein Platz von I.M.P.) nie mehr eine Mail.
- Die Mail von Speck über neue Söldner und die Warnungen des Kontos (schon seit 4c).

**Der I.M.P.-Code** heißt mit UB GP97SL (und `gp97sl`), der Code aus der Einführungs-Mail, damit Mail
und Eingabe zusammenpassen. XEP624 gilt mit UB nicht, ohne UB bleibt er (`imp.patch.json`).

**Speck.** Seine Sprüche sind nicht umnummeriert: `159.EDT` und die Töne von UB halten JA2s Sprüche 0
bis 75 unter denselben Nummern und fügen 76 bis 103 hinzu (Namen in `Speck_Quotes.h`). Was sich
ändert, ist, welche er spielt (`Mercs.cc`, Zweig für UB; Specks Zitate sind Aufnahmen des Spiels, keine
Söldner-Zitate von JA2):

- Erster Besuch: 76 bis 82 (neue Einführung). Spätere Besuche: 83, wenn kein M.E.R.C.-Söldner im
  Team ist, sonst 84. Dazu bleiben 23 (zwei oder mehr Tote), die Sprüche zum Tod einzelner Söldner und
  Larrys Rückfall.
- Nach dem Anheuern: der Spruch, der für den nächsten Söldner wirbt, dann 85 (einmal je Spiel), 69 oder
  70, dann 87 (einmal je Spiel). Die Merker stehen als `ub.speck.said_85` und `ub.speck.said_87` im
  Zustand (`g_gameStates`), keine neuen Felder im Spielstand.
- Reicht das Geld nicht, kommt Zitat 86 und der Laptop geht zurück auf Specks Seite, keine Meldung von
  A.I.M. mehr (wie `mercs Files.c` im Original).
- Leerlauf: 100 bis 102 zuerst, dann die Werbung (mit 94 und 95), dann die Lästerei über andere.
- Gaston: 94 wirbt, 96 bei Tod, 98 nach dem Anheuern (wirbt für Flo, wenn er noch verfügbar ist).
  Stogie: 95, 97, 99 (wirbt für Biff). Das steht in `mercs-MERC-listings.patch.json`. Larrys
  Empfehlung ist mit UB 68 statt 63 (der Fork hat hier den Fehler von Stracciatella, den die Mod mit
  einem eigenen Patch umgeht, nur mit UB).
- Aus sind alle Eröffnungen zum Konto, zur Pleite, zu Schulden, neuen Söldnern, zum ersten Tod (27), zu
  Flos Hochzeit (34) und die allgemeinen und Leerlauf-Eröffnungen von JA2.
- Nicht übernommen: 88 bis 93 (die zweite Einführung nach der Laptop-Quest, Etappe 5) und 103 (Import).

**Entscheidungen des Plans:** (1) Specks Sprüche bleiben unnummeriert, geändert wird die Auswahl. (2)
Mails in 4f: Spielstart, I.M.P., Antworten von A.I.M., Erstattungen; Quest-Mails in Etappe 5. (3) Der
I.M.P.-Code der Mail. (4) Mails abschalten wie das Original. (5) Offsets als Konstanten im Code, ein
JSON-Format für Mails wäre mehr Code ohne zweiten Nutzer.

**Bekannte Grenzen und Entscheidungen bei der Umsetzung:**

- **Begrüßung nur beim ersten Besuch:** Speck spielt die Eröffnung nur beim ersten Besuch der Seite
  nach dem Öffnen des Laptops (wie in JA2, `gfFirstTimeIntoMERCSiteSinceEnteringLaptop`). Wer die Seite
  im selben Laptop-Besuch noch einmal öffnet, hört ihn erst nach einem Leerlaufspruch.
- **Die Selbsttests laufen ohne Ton.** Specks Zitate werden über den Dialog-Hook geprüft, und der Test
  kürzt die Dauer seines Textes (`HurrySpeck`), sonst bräuchte die Einführung zu lange. Ob Ton und Text
  zusammenpassen, prüft nur die Sichtprüfung.
- **Mailtexte im Test:** Der Test vergleicht Betreff und Text mit der Datei, die er selbst öffnet.
  Der Wortlaut steht nirgends im Repository.
- **Einführung von I.M.P.** hängt weiter an der Prüfung `CanCreateAnotherIMPCharacter` des Forks (das
  Original verschickt sie immer, außer beim Import). Beim Spielstart ist sie immer wahr.
- **Kein Zufallsaufruf:** Im Zweig mit weniger als zwei Toten zieht das Original eine Zufallszahl, die
  es nie benutzt. Mit UB zieht der Fork sie nicht, nur die Zufallsfolge von UB ist anders.
- **`fNewMercsAvailableAtMercSite`** wird mit UB nie zurückgesetzt, und nichts liest es mit UB.
- **Merker nach Speichern und Laden:** Der Test prüft, dass 85 und 87 nach `g_gameStates.Clear()` und
  Laden wieder gesetzt sind und bei späteren Besuchen und im Anheuern von Stogie nicht wiederkommen.
- **Test zu lang:** `hiring` hat nun etwa 53 Sekunden und das dreifache Bildbudget. Specks Teil ließe
  sich später in einen eigenen Test auslagern.
- **Finanzen:** Die Erstattung steht wie im Original als Anheuerung mit positivem Betrag im Konto.

Prüfung: Der Selbsttest `emails` (neu) und ein größerer `hiring` und `quietweek` (README). `emails`
prüft den Posteingang beim Spielstart mit Betreff aus der Datei, den Code, die abgeschalteten Mails
(10000 Aufrufe der Routine für tote Söldner töten niemanden), die Antwort von A.I.M. für Meltdown
(Anfang 176), Speichern, Laden, das Lesezeichen von I.M.P. beim Öffnen am Laptop und beide
Erstattungen mit dem Namen des Söldners; mit JA2 alle Mails unverändert. `hiring` prüft Specks Sprüche
an vier Besuchen, das Anheuern mit und ohne Geld und die Erstattungen. Jede Regel wurde einzeln
entfernt, und der Test schlug fehl.

## Etappe 4e: Händler

Händler ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-4e.md), e07a47568 und
c514f9531). Mit UB handeln Raul (I11) und Betty (I10) mit Werten, Angebot und Regeln von UB. Keine
Sonderregel von JA2 für einen Händlerplatz greift bei ihnen. Ohne UB bleibt JA2 unverändert (alle 19
Händler, Angebot, Reparatur, Zufallsfolge, Spielstände).

Übernommene Vorlagen aus ja2-ub-comparison:

- **9ad057c0** (PATCH124): Das Angebot. `dealer-inventory-raul.json` (133 Einträge) und
  `dealer-inventory-betty.json` (47 Einträge) entstanden aus den Listen des Originals, in dessen
  Reihenfolge und Gruppen, jeder Name ist ein Gegenstand der Mod. Einträge mit 0 bleiben. Der Datenpatch
  `dealers.patch.json` setzt für Betty (Platz 5) und Raul (Platz 16) die Merker des Originals
  (gebrauchte Ware, Wechselgeld) und nimmt „ohne Inventar“ weg. Art, Faktoren und Kasse standen schon
  seit 4a darin. Die Dateinamen folgen dem Profilnamen (`betty`, `raul`), die JA2-Dateien für Devin
  und Perko bleiben unberührt.
- **70809a14** (PATCH132): Die Regeln der täglichen Händlerpflege, nur für Betty und Raul
  (`IsUBDealer`):
  - Die Eignung der Ware ist immer hoch, kein Zeitfenster nach Coolness wie bei Tony und Devin.
  - Nachbestellen mit 80 %, Verkaufen an Kunden mit 75 %. Die 80 % gelten für jeden Gegenstand (siehe
    unten).
  - Gebrauchte Ware zu 30 %, Zustand 40 bis 89. Die Barrett ist immer neu.
  - Raul führt genau eine Barrett, bis er sie verkauft hat, danach keine mehr. Bettys Tex-Videos und
    der Laptop-Sender gehen nie an simulierte Kunden. Der Sender bleibt mindestens einmal da, bis
    `QUEST_FIX_LAPTOP` erledigt ist. Betty führt mindestens ein PORNOS.
  - `RestockUBDealersInstantly()` ist `DailyCheckOnItemQuantities(TRUE)` des Originals: ohne Tage
    Wartezeit, Verbandszeug und Medikits bei Betty mit anderthalbfachem Höchstwert.
  - `AddTexsVideosToBettysInventory` beim neuen Spiel (mit UB, es gibt keinen Import, Tex ist immer
    da).
  - Devins Regeln (Wartezeit von 2 bis 3 Tagen, keine Bewertung beim Handel) gelten mit UB nicht für
    Betty.
- **8e69b485** (PATCH133): Keine tägliche Auffüllung der Kasse für Betty und Raul. Der zweite Teil, die
  Wache im Handelsbildschirm (Wechselgeld nicht abziehen, wenn die Kasse es nicht hergibt), ist im
  Fork wie in JA2 toter Code: Davor steht schon die Prüfung „kann nicht bezahlen“ und eine
  Assertion. Er wurde nicht übernommen.

Entscheidungen des Plans:

1. **Plätze 5 und 16** bleiben (Spielstandformat, Länge der Liste). Die übrigen 17 JA2-Händler sind mit
   UB nicht im Spiel, keine UB-Regel berührt sie.
2. **Bettys Ware nach der Blutkatzen-Quest** (Verbandszeug, Medikits, Compound 18, Keramikplatten, Lame
   Boy) hängt wie im Original am Queststatus. Die Quest kommt in Etappe 5, bis dahin führt Betty
   diese Ware nicht.
3. **Zitate und Sonderfälle der Handelsoberfläche** (Sprüche von Raul und Betty), Rauls Sprengfallen
   und Selbstmord: Etappe 5.
4. **Rauls Barrett:** genau eine, bis sie verkauft ist.

Bei der Umsetzung entschieden:

- **Kennzeichen der Barrett:** Bit 0x01 in `ubSpecificDealerFlags` von Platz 16. Der Spielstand
  speichert dieses Feld schon mit dem Händlerzustand, deshalb keine Formatänderung und kein Hochzählen
  von `UB::STATE_VERSION`. Perko nutzt dort keine Merker (Fredos Bit liegt auf Platz 15). Der Handel
  setzt das Bit, wenn Raul die Barrett verkauft.
- **Bobby Rays Regeln aus PATCH132** (Eignung immer hoch, 80 % Nachbestellen, 50 % Verkaufen, `ArmsDealerInvInit.c:1316-1325`) fehlen,
  weil Bobby Ray mit UB seit Etappe 1 abgeschaltet ist.
- **Doppelte Zeile CIGARS:** Die Liste des Originals führt CIGARS für Betty zweimal (3, dann 1). Das
  Schema des Forks ist ein JSON-Objekt, und `GetMaxItemAmount` des Originals nimmt die erste Zeile,
  also steht CIGARS: 3 einmal in der Datei, mit einem Kommentar.
- **Nachbestellen mit 80 % für jeden Gegenstand:** Die Bedingung für große Waffen im Original hat keine
  Klammern und ist für jeden Gegenstand wahr. Die Mod folgt dem Verhalten, nicht dem Kommentar.
- **Fest verdrahtete Händlerplätze:** Mit UB waren nur Platz 5 (Wartezeit, Bewertung, Eignung) und die
  platzunabhängigen Regeln (Kasse, Zustand, gebrauchte Ware) falsch. Die Sonderregeln für Tony, Gabby,
  Jake, Franz, Sam, Howard, Micky und Arnie betreffen nur JA2-Händler und sind mit UB harmlos.

Bekannte Grenzen und Aufgaben für Etappe 5:

- **Quests und Sprüche:** `RestockUBDealersInstantly` hat noch keinen Aufrufer, der Aufruf gehört in
  `HandleBloodCatDeaths` (Tod der Blutkatzen bei Betty). Das Abhaken der Quests fehlt
  ebenfalls: 24 `QUEST_FIX_LAPTOP` (endet im Original beim Kauf von Bettys Laptop-Sender,
  `ShopKeeper Interface.c:4046, 8044`), 25 `QUEST_GET_RID_BLOODCATS_AT_BETTYS` (in `HandleBloodCatDeaths`)
  und 26 (Rauls Muskete, Start und Ende im Handelsbildschirm).
- **Laptop-Sender:** Bis dahin ist der Kauf bei Betty ein gewöhnlicher Gegenstand, `QUEST_FIX_LAPTOP`
  endet nie, und Betty hat jeden Tag einen neuen Sender (kein Exploit: Kauf ×1,25, Rückkauf ×0,75).
- **Sprüche:** Rauls Fakt „Bestand seit dem letzten Besuch verändert“ und die Sprüche beider fehlen.
- **Preis- und Angebotssonderfälle im Handelsbildschirm:** Der Preis der Tex-Videos (der des
  Gegenstands selbst) und die halbe Barrett nach der Muskete fehlen. Die Barrett kostet bei Raul den
  Preis mit seinem Faktor.
- **Quest-Nummer 25** ist die von `QUEST_GET_RID_BLOODCATS_AT_BETTYS` und zugleich die von JA2s
  `QUEST_KILL_DEIDRANNA`, die UB nicht hat. In den Lua-Namen heißen beide so, bis Etappe 5 die Quests
  trennt.
- **Spielstände von vor 4e** (UB, noch nicht veröffentlicht): Betty hat keine Tex-Videos, denn sie
  kommen nur beim neuen Spiel. Raul kann mehr als eine Barrett halten, bis die tägliche Pflege sie
  begrenzt. Es gibt keine Umwandlung, 4f hebt den Zustand ohnehin an.

Prüfung: Der Selbsttest `dealers` (README). Er prüft die Daten, die Pflege über zehn Tage, die
Barrett über Speichern und Laden, Käufe und Verkäufe im Handelsbildschirm und mit JA2 die
unveränderten Regeln von Devin, Perko, Tony, Sam und Franz. Jede Regel wurde einzeln entfernt, und
der Test schlug jedes Mal fehl.

## Etappe 4d: I.M.P.

I.M.P. ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-4d.md), bb4ff6212 und die
Korrektur 1dc1a520b). Mit UB erstellt das Programm Söldner wie im Original: Stufe 4, eine Calico 950
ohne Magazin in der Hand, kein Fragebogen, sondern die Auswahl der Fähigkeiten, und als vierte
Männerstimme die Stimme 57. Die Seiten folgen einer neuen Reihenfolge: Name, Porträt, Stimme,
Fähigkeiten, Eigenschaften. Fertige Teile zeigen auf der Hauptseite ihr Symbol. Ohne UB bleibt JA2
unverändert (Fragebogen, Stufe 1, Ausrüstung, drei bzw. sechs Stimmen, Zufallsfolge, Spielstände).

Übernommene Vorlagen aus ja2-ub-comparison:

- **286cd1cd** (PATCH093): Startstufe 4, Datenpatch `imp.patch.json`.
- **05539371** (PATCH094): Die Calico 950 ersetzt MP5K und Beretta, ohne Magazin, in der Hand.
- **dc522ad9** (PATCH086): Fähigkeiten statt Fragebogen, über `imp.pick_skills_directly` in
  `game.patch.json`.
- **a42e25d6** (PATCH090): Hauptknöpfe mit neuen Plätzen und Freigaben, dazu **65059b1** (PATCH089,
  neue Reihenfolge der Seiten) und **4714169** (PATCH092, Symbole fertiger Teile). a42e25d6 allein
  ließe die Seite halb in der alten und halb in der neuen Reihenfolge, die Freigaben gehören zu der
  neuen. Die Schrittnummern bleiben, wie sie sind. Die Reihenfolge steht in `IMP_MainPage.h`.
- **f23a85d** (PATCH095): Nach dem Abbrechen der Eigenschaften werden die Bonuspunkte neu gezählt
  (mit UB). Ohne das behielte ein Söldner nach geänderten Fähigkeiten die alten Punkte, denn die
  neue Reihenfolge erlaubt es, die Fähigkeiten nach den Eigenschaften zu ändern. Das Review fand
  das (1dc1a520b).
- **a3efafcc** (PATCH082): Die Stimme 57 überspringt den Spruch bei starkem Beschuss
  (`UB::SaysUnderHeavyFire`). Der Fork unterscheidet nach Stimme, nicht nach Profilnummer.
- **5dbe3c16** (PATCH199): Die Stimmen 51 bis 56 mischen bei Kampfgeräuschen alte und neue
  Aufnahmen, je zur Hälfte (`UB::PlaysOldBattleSound`, ein `Random(100)` je Söldner mit Profil, nur
  mit UB).
- **7612a0a7 und c1ae1447** (PATCH082): Stimme 57 als vierte Männerstimme, Frauen behalten drei.
- Die Texte kommen aus `IMPTXT25.EDT` (Alias von `imptext.edt`).

Bewusst weggelassen: **3b1b769** (der Regler der Eigenschaften ist im Original ein paar Pixel
breiter, der Wertebereich ist gleich, nur Zierde).

Entscheidungen des Plans:

1. **IMP-E-Mails** (Einführung, Ergebnis) kommen mit den E-Mails in 4f. Der Fork schickt die
   Ergebnis-Mail mit UB noch, das Original nicht.
2. **Fähigkeiten statt Fragebogen** über den vorhandenen Schalter, mit UB immer an.
3. **Kampfgeräusche** der neuen Stimme wie im Original, nur mit UB.

Bei der Umsetzung entschieden:

- **Tarnset:** Die Fähigkeit „getarnt“ bringt wie im Original ein Tarnset. Die `imp.json` des Forks
  hat es nicht, deshalb ergänzt es der Datenpatch.
- **Vier eigene Hinweistexte** auf der Hauptseite (Englisch und Deutsch) nennen den nächsten Schritt
  (Porträt, Stimme, Fähigkeiten, Eigenschaften). JA2 behält seine Texte.
- **Neu beginnen:** Mit UB fragt „Beginnen“ auf der Hauptseite schon nach dem Namen, ob das Profil
  von vorn beginnen soll, und der Knopf heißt dann immer so. Das Original fragt erst ab dem Porträt
  wie JA2. Weil Porträt und Stimme dort aber vor Fähigkeiten und Eigenschaften kommen, ließe sich das
  Geschlecht danach noch ändern, und eine Frau behielte Gesicht und Stimme eines Mannes. Ohne UB
  bleibt die Regel von JA2. Abweichung vom Original, aus dem Review.
- **Porträt auf der Hauptseite:** Die Seite gibt das geladene Porträt beim Verlassen wieder frei.
  Das fehlte schon im Fork, mit UB hätte es bei mehr Schritten Speicher gekostet.

Bekannte Grenzen:

- **E-Mails von I.M.P.:** kamen in 4f (Einführung und Erinnerung; die Ergebnis-Mail schickt UB nie).
- **Abbrechen auf der letzten Seite:** Wer dort abbricht und die Fähigkeiten neu wählt, behält die
  Bonuspunkte, wie im Original.
- **Zurückwege:** Der Selbsttest geht die Seiten einmal vorwärts durch. Abbrechen von der letzten
  Seite und das erneute Öffnen von Porträt und Stimme prüft er nicht.
- **Hauptseite:** Das Wort „Voice 1“ steht schon vor der Wahl da, wie im Original.
- **Kampfgeräusche:** Die Reihenfolge der Zufallswürfe und die Wahl der Aufnahme prüft nur das
  Lesen des Codes. Die Tests prüfen die Bedingung und dass der Aufruf nicht abstürzt, Ton gibt es
  dort nicht.
- **Eingabe des Codes und Geschlecht** setzt der Selbsttest direkt, nicht über den Laptop.

## Etappe 4c: Anheuern

Anheuern ([Plan](../superpowers/plans/2026-12-21-unfinished-business-stage-4c.md),
42feba4fb..38d9f79e8 und die Korrektur danach). Mit UB gelten die Regeln des Originals:
A.I.M. und M.E.R.C. kosten einmalig mit Ausrüstung, ohne Kaution und ohne Vertragsende. Alle
Söldner von M.E.R.C., auch Gaston und Stogie, sind ab Tag 1 da. Wer vor der Ankunft entlassen
wird, kostet nichts. Ab Spalte 14 lässt sich niemand mehr entlassen, und Biggens kostet keinen
Tagessatz. Ohne UB bleibt JA2 unverändert, auch die Zufallsfolge.

Was aus den Patches dazukam:

- **PATCH063** (Regeln von A.I.M.): Die Seite liest `AIMPOL25.EDT` statt `aimpol.edt` und zeigt die
  drei zusätzlichen Absätze von UB.
- **PATCH065** (Anheuern bei A.I.M.): Die Seite eines Söldners zeigt einen Preis und „Mit
  Ausrüstung“, die Videokonferenz je einen Knopf für die einmalige Gebühr und die Ausrüstung.
  Abgezogen wird genau die Gebühr (`uiWeeklySalary`), die Ausrüstung des Profils kommt mit. Der
  Söldner fragt nicht nach der Vertragslänge. Das Original zeigt in der Videokonferenz noch einen
  erklärenden Satz zur Gebühr. Den gibt es hier nicht, die zwei Knöpfe tragen eigene Beschriftungen
  (Entscheidung 1).
- **PATCH075** (Gaston und Stogie): Beide stehen am Ende der Liste von M.E.R.C., mit Lebenslauf aus
  `MERCBIOS.EDT` von UB und Bild aus ihrem Profil. Bubba, Larry, Numb und Cougar sind ab Tag 1
  gelistet. Die Daten stehen in `mercs-MERC-listings.patch.json`. Der Fork hat einen Eintrag für
  beide Larrys, also 12 Einträge statt der 13 des Originals. Specks Sprüche zu Gaston und Stogie
  kamen in 4f.
- **PATCH076** (Speck wird vorher bezahlt): Die Gebühr wird beim Anheuern abgezogen und als
  Zahlung an M.E.R.C. gebucht. Es gibt kein Bezahlen später, keine Sperre des Kontos und keinen
  Ausfall der Seite. Reicht das Geld nicht, sagt Speck seit 4f Zitat 86 und der Laptop springt zu ihm
  zurück, ohne Meldungsfenster (0d768a03a). In 4c zeigte das Spiel dafür die Meldung von A.I.M. über
  fehlendes Geld (Entscheidung 1). Die Buchung heißt wie in JA2, nicht wie im Original.
- **PATCH079:** M.E.R.C. schreibt keine E-Mail über neue Söldner.
- **PATCH072 und PATCH080** (Erstattung, Vorlagen c708a1d4 und a436e0da): Ein Söldner, der vor der
  Ankunft entlassen wird, bringt bei A.I.M. die ganze Gebühr zurück, bei M.E.R.C. die Gebühr minus
  10 Dollar. Die Buchung ist wie im Original eine Anheuerung mit positivem Betrag. Die E-Mails dazu
  kamen in 4f.
- **PATCH081** (Vorlage 27b6b89a): Ein vor der Ankunft entlassener Söldner bringt keine Ausrüstung
  zurück, es kommt keine Frage nach ihrem Ort, und das Personal führt ihn nicht als gegangen.
- **PATCH147** (Vorlage 67332318): Kein Vertrag von A.I.M. läuft ab, es gibt keine Verlängerung und
  keine Warnung. Karte und Personal zeigen keinen Vertrag (siehe Entscheidung 4). Der Vertragsbeginn
  wird für jeden Söldner gesetzt. Beim Spielstart sind seltener Söldner anderswo beschäftigt (3 statt
  5 je Stufe), nur bis Gaston, und Gaston ist immer da. Söldner von M.E.R.C. bringen den Schirm
  mit. Unterwegs lässt sich ein Söldner auf der Karte entlassen. Ab Spalte 14 (in und hinter den
  Tunneln, auf jeder Ebene) verlässt niemand das Team. Das Personal zeigt als Kosten eines Söldners
  die einmalige Gebühr, für das Team den Durchschnitt, die höchste und die niedrigste Gebühr, wie im
  Original. Es fehlen die Gaben nach der Laptop-Quest (Messer, Feldflasche, Uhr), Etappe 5.

Entscheidungen des Plans:

1. **Keine Söldner-Zitate** bis Etappe 5: Wo das Original ein Zitat abspielt, zeigt das Spiel einen
   kurzen eigenen Hinweis (Englisch und Deutsch) oder die Meldung, die JA2 schon hat.
2. **E-Mails** zur Erstattung und von I.M.P. kommen in 4f. In 4c wird nur das Geld erstattet.
3. **Specks Sprüche** (in UB anders nummeriert) kamen in 4f, die Gaben nach der Laptop-Quest
   gehören zu Etappe 5.
4. **Vertragsanzeige auf der Karte:** die Tage seit dem Anheuern und die einmalige Gebühr statt des
   Vertragsendes, wie im Original.

Bei der Umsetzung entschieden:

- **Beschriftungen:** „Einmalig“ und „Mit Ausrüstung“ (Englisch „One-time fee“ und „Gear
  included“) sind kurze, gewöhnliche Wendungen, eigene Texte. Die Akten von M.E.R.C. benutzen
  „Einmalig:“ vor dem Preis.
- **Durchschnitt im Personal:** Die erste Zeile der Teamkosten heißt mit UB „Durchschnittskosten:“
  (Englisch „Average cost:“), eigener Text statt „Tägliche Kosten“.
- **Kein Patch von `game.json`:** M.E.R.C. ist nicht über die Tage in `game.json` ab Tag 1 da, denn
  dann käme die Begrüßungsmail von JA2, die UB nicht hat. Stattdessen setzt das Spiel mit UB das
  Lesezeichen beim Öffnen des Laptops und schickt keine Mail von Speck, wie im Original.
- **Zu wenig Geld bei M.E.R.C.:** in 4c die vorhandene Meldung von A.I.M., seit 4f Specks Zitat 86
  (0d768a03a), siehe PATCH076.
- **Konto auf der Startseite von M.E.R.C.:** Knopf und Feld des Kontos sind ausgeblendet, das
  Konto gilt ab Spielstart. Das Original zeigt dort einen eigenen Text, der hier fehlt.
- **Spielstände:** Zustand 9, Mod 0.9.0. Spielstände der Etappen 4a und 4b haben kein Konto bei
  M.E.R.C. und laden nicht mehr.
- **Biggens** kostet keinen Tagessatz. Die einmalige Zahlung beim Anwerben läuft über den
  vorhandenen Weg (Gesprächsaktion), den erst das Gespräch in Etappe 5 erreicht.
- **Nur ein Weg zum Entlassen:** Fork und Original entlassen nur über das Vertragsmenü auf der
  Karte (auch „Abbrechen“ bei einer Verlängerung). Die Sperre ab Spalte 14 sitzt dort, an derselben
  Stelle wie im Original. Das Personal hat keine Funktion zum Entlassen. Andere Gründe zu gehen
  (Moral, unbezahlte Figur, Vertragsende) sperrt auch das Original nicht. Die Meldung kommt wie im
  Original nach der Ja/Nein-Frage.
- **Sortierung nach Vertragsende** auf der Karte: Söldner von A.I.M. ohne Vertragsende stehen
  hinten. Das Original sortiert nach einem veralteten Wert.
- **Werbung auf der Seite von A.I.M.:** Blumen ab Tag 2, Versicherung ab Tag 7, keine Werbung für
  Bobby Ray's und die Bestattung, wie im Original.

Bekannte Grenzen:

- **Specks Sprüche** (bis 4f): Sie hatten noch die Nummern von JA2, in den UB-Tönen sind das andere
  Sätze. Seit 4f spielt Speck die Sprüche von UB, siehe „Etappe 4f“.
- **Erstattung und I.M.P.:** Die E-Mails kamen in 4f.
- **Startseite von M.E.R.C.:** Wo das Konto stand, ist eine leere Stelle.
- **Personal:** Für Söldner von M.E.R.C. zeigt die Seite einen offenen Betrag wie im Original,
  obwohl schon alles bezahlt ist.
- **Entlassen unterwegs:** Moral und Ruf bei A.I.M. leiden wie bei einem früh entlassenen
  Söldner, und der Verlauf nennt ihn entlassen, wie im Original.
- **Landeplatz ab Spalte 14:** Liegt der Landeplatz dort, lässt sich ein Söldner auf dem Weg dorthin
  nicht gegen Erstattung entlassen. Er bekommt die Meldung, dass er so weit im Osten nicht geht,
  obwohl er noch nicht angekommen ist. Das Original prüft denselben Sektor.

## Etappe 3d: Abweichungen und Grenzen

Videos ([Plan](../superpowers/plans/2026-12-20-unfinished-business-stage-3d.md), fcfcfacb4..8d02bec95
und der Dokumentationscommit danach). UB spielt seine beiden Videos: den Absturz des Hubschraubers
(`INTRO.BIK`) vor der Ankunft in H7 und die Raketen (`MISSILEENDING.BIK`) am Ende. Das Spiel kann
kein Bink abspielen. `tools/ub-convert-videos.sh` wandelt die beiden Videos deshalb einmal in
MPEG-1 um (siehe [README](README.md)), und der kleine freie Decoder `pl_mpeg` spielt sie ab. Fehlt
ein Video oder ist es kaputt, geht das Spiel ohne es weiter und schreibt das ins Log.

Was aus den Patches dazukam:

- **PATCH058** (Ausgang von der Strategiekarte zum Intro-Bildschirm): übernommen als
  `MAP_EXIT_TO_INTRO`. Nur UB benutzt ihn, für das Video des Absturzes.
- **PATCH146** (neue Videos): Die beiden Videos, die UB benutzt, spielen nach der Umwandlung. Die
  übrigen in `INTRO.SLF` (`SPLASHSCREEN.BIK`, `IPLYLOGO.BIK`) spielt auch das Original nie.

Entscheidungen des Plans:

1. **Ablage:** Das Skript schreibt standardmäßig in den UB-Datenordner, so kommen die Videos beim
   Kopieren dieses Ordners mit. `--out` wählt einen anderen Ordner, etwa den Datenordner des eigenen
   `HOME`. Im Spiel heißen sie `intro/intro.mpg` und `intro/missileending.mpg`. Ein Ziel im
   Repository lehnt das Skript ab.
2. **Nur die zwei Videos**, die UB benutzt (`INTRO.BIK`, `MISSILEENDING.BIK`).
3. **Umwandlung:** MPEG-1 mit `-q:v 3 -g 15 -bf 2 -r 30`, Ton MP2 mit 192 kbit/s, Container MPEG-PS.
   Das Skript liest die Videos mit ffmpeg direkt aus `INTRO.SLF`, ohne sie auszupacken. Zusammen
   sind sie etwa 21 MB groß.
4. **Testclip:** Ein winziger selbst erzeugter Clip (Testbild und Sinuston von ffmpeg, kein
   Spielmaterial) liegt in `assets/unittests/video/`, der Befehl dazu steht daneben. Unit- und
   Selbsttests brauchen so kein ffmpeg.
5. **Bild und Ton:** 640x300, senkrecht in der Mitte des 640x480-Bereichs wie im Original, der Rest
   schwarz. Der Ton geht als 16 Bit über denselben Weg wie bei den Smacker-Videos.
6. **Kein Video beim Programmstart:** UB zeigt nur das Sirtech-Logo, wie das Original.
7. **Absturz:** wie im Original beim ersten Zeitraffer auf der Karte: Karte, Intro-Bildschirm mit
   dem Video, dann H7. Danach geht es genau so weiter wie bisher ohne Video. Das Video spielt
   einmal je Spiel und nie beim Laden (`ub.quest.heli_intro_played`). Jerrys Satz davor kommt in
   Etappe 5.
8. **`SmkCloseFlic(nullptr)`:** Eine Taste im ersten Bild nach einem gescheiterten Öffnen führte
   zum Absturz. Das ist behoben, auch für JA2, das sich sonst nicht ändert.

Bei der Umsetzung entschieden:

- **pl_mpeg lokal geändert:** Auf beschädigten Daten las und schrieb der Decoder außerhalb seiner
  Bildspeicher. Grenzprüfungen verhindern das jetzt (e553d857b, beschrieben in
  `dependencies/lib-pl_mpeg/patches`). Ein Unit-Test spielt 100 beschädigte Kopien des Testclips
  mit fester Saat ab.
- **Kaputte Videos** werden nur abgelehnt, wenn schon der Anfang nicht lesbar ist. Ist erst die
  Mitte beschädigt, spielt das Video bis zum Ende weiter und zeigt dort verrauschte Bilder, statt
  abzubrechen.
- **Das letzte Bild** eines Videos fehlt, wenn es nach einem B-Bild kommt (Grenze von pl_mpeg, beim
  Testclip 29 von 30 Bildern). Das sind 33 ms.
- **Die Selbsttests** legen für jeden Test ein kaputtes `intro/intro.mpg` und für die Tests des
  Endes ein kaputtes `intro/missileending.mpg` in den Datenordner des temporären `HOME`. So prüfen
  sie den Weg ohne Video, auch wenn die echten Daten die Videos enthalten. `helicrash` und
  `ending-video` bekommen stattdessen den Testclip, `ending-missing` gar keine Datei.
- **Kann die Karte den Trupp beim ersten Zeitraffer nicht gehen lassen** (etwa weil gerade jemand
  spricht), betritt er H7 ohne Video. Das Video ist dann für dieses Spiel vorbei. Bricht der Ausgang
  zum Intro-Bildschirm unterwegs ab, kommt das Video beim nächsten Zeitraffer: Als gespielt gilt es
  erst, wenn der Intro-Bildschirm es zeigt. Das braucht es auch, weil `StartTimeCompression()`
  (Leertaste, Klick auf die Uhr) den Spielbeginn zweimal hintereinander behandelt; der zweite Aufruf
  führte vorher ohne Video nach H7.
- **Leertaste und ESC auf dem Intro-Bildschirm** wirken mit UB nur, wenn die Taste dort auch
  gedrückt wurde. Die Leertaste, die auf der Karte den Zeitraffer startet, wird erst auf dem
  Intro-Bildschirm losgelassen und übersprang sonst sofort das Video. Ohne UB bleibt es wie in JA2.
- **Spielstände** von Etappe 3c (Mod 0.6.0, Zustand 6) lehnt das Spiel ab, die Mod hat jetzt die
  Version 0.7.0 und den Zustand 7 (seit Etappe 4a: 0.8.0 und 8).

Bekannte Grenzen:

- **Ton nicht getestet:** Die Selbsttests laufen ohne Ton. Dass der Ton läuft und bei einer Taste
  stoppt, zeigt nur die Sichtprüfung im [README](README.md).
- **iOS:** Ob pl_mpeg und `MpegVideo` mit clang ohne Fehler übersetzen, prüft erst die CI. Hier ist
  nur gcc mit `-Werror=narrowing` geprüft. Stand nach Etappe 6: offen, die CI hat noch keinen
  macOS-Runner bekommen (siehe „Etappe 6: iPad“).
- **Kleinigkeiten aus den Reviews:** Der Unit-Test mit den beschädigten Kopien prüft nur, dass
  nichts abstürzt; Speicherfehler zeigt er erst mit AddressSanitizer. Ob der Ton-Decoder eine Datei
  lesen kann, wird beim Öffnen nicht geprüft. Das Skript bricht bei einem Fehler ab, lässt aber ein
  schon fertiges erstes Video liegen; der nächste Lauf braucht dann `--force`. Ob ein Ziel im
  Repository liegt, erkennt es an seinem eigenen Ort, nicht über git. Der Test des Skripts braucht
  GNU-Werkzeuge (`stat -c`, `date -d`). Die Umgebungsvariable `FFMPEG` (anderes ffmpeg) steht nur im
  Kopf des Skripts.

## Etappe 3c: Abweichungen und Grenzen

Raketenschalter und Ende
([Plan](../superpowers/plans/2026-12-20-unfinished-business-stage-3c.md), 3e15f824f..646a5bd0c,
dazu e4a305847 für den Questverlauf, 11408fedc für den Selbsttest `quietweek` und der
Dokumentationscommit danach). Die Hauptquest lässt sich jetzt in L15-3 beenden: Morris trägt
seine Notiz, wer sie aufhebt, öffnet das Schaltpult, der Schalter zerstört die Raketen, und das
Spiel endet über K16 mit dem Abspann von UB.

Was aus den Patches dazukam:

- **PATCH022** (Struktur tauschen mit Grafikwechsel): ganz übernommen, als eigene Funktion
  `SwapStructureForPartnerForcingGraphicalChange`. Nur UB ruft sie auf, für das Schaltpult.
- **PATCH096:** Quest 23 endet am Raketenschalter, mit Eintrag im Questverlauf.
- **PATCH123:** Aktion 29 in L15-3 (Raketenschalter) und der einmalige Druckschalter auf Feld
  12068. Aktion 29 in J13 tut weiter nichts.
- **PATCH134:** das Ende bis zum Abspann, ohne Video, Laptop und Abschiedszitate.
- **PATCH140:** Morris' Notiz, das Schaltpult, der Schalter und das Ende. Morris' Zitate fehlen.
- **PATCH166:** Das Schaltpult wird beim Betreten von L15-3 und nach dem Laden wieder geöffnet.

Entscheidungen des Plans:

1. **Die Notiz** bekommt Morris, wenn sein Soldat in L15-3 entsteht und die Notiz noch nicht
   aufgehoben wurde. Im Original kommt sie aus seinem Profil in `JA25PROF.DAT`, das liest das
   Spiel erst ab Etappe 4.
2. **Gegenstand 336** kommt über `items.patch.json` in die Mod. Name und Beschreibung sind Verweise
   auf `ITMDSC25.EDT` der UB-Daten, die Bilder sind `MDP1ITEMS.STI` Nr. 144 und `P1ITEM144.STI`.
   Auf dem Boden lag die Notiz zuerst als P2ITEMS 7. Das war falsch: Die Bildgruppe P1ITEMS hat
   149 Plätze, und Tileset 50 der UB-Karten hat das Bild 145. Seit Etappe 4b liegt die Notiz wie
   im Original als P1ITEMS 145 auf dem Boden.
3. **Ohne Zitate** gilt immer der Weg des Originals für Söldner ohne Zitat: Wer die Notiz aufhebt,
   sieht ein Textfenster, danach ist das Schaltpult offen. Der Text ist eigener Wortlaut in
   Englisch und Deutsch (kein UB-Text im Repository), ein Fenster statt zwei.
4. **Schaltpult:** PATCH022 ist übernommen. Das Pult wird wie im Original bei jedem Betreten von
   L15-3 und nach dem Laden wieder geöffnet, sobald die Notiz aufgehoben ist.
5. **Schalter:** wie im Original 2 Sekunden bis zum Ausblenden, auch im Rundenkampf. Die Oberfläche
   ist gesperrt, die Söldner in L15-3 laufen zum näheren der beiden Felder vor dem Aufzug (14268,
   15708). Wer keinen Weg dorthin hat, bleibt stehen.
6. **Ende ohne Video:** K16 laden, die Söldner aus K15 und L15 (alle Ebenen) stehen dort, nach
   2 Sekunden kommt der Abspann von UB (`CREDITS.EDT` aus den UB-Daten), dann das Hauptmenü.
   Söldner in anderen Sektoren bleiben, wo sie sind. Die Stelle für Laptop und Abschiedszitate
   (Etappe 5) ist im Code markiert (`EndUBEndingInFinalSector`), die für das Video (Etappe 3d)
   ist `UB::EndingVideo()`.
7. **Während des Endes** lassen sich weder Spiel speichern noch Karte öffnen.
8. **Feld 12068** (einmaliger Druckschalter, Frequenz 56, schaltet die 16 Druckminen im Gang) ist
   übernommen, siehe [kartendaten.md](kartendaten.md).
9. **Questverlauf:** Mit UB liest der Verlauf im Laptop die Questtexte aus `QUESTS25.EDT` der
   UB-Daten. Die Datei `quests.edt` hat in beiden Spielen nur 23 Quests (0 bis 22). Seit Etappe 3a
   steht der Start von Quest 23 im Verlauf, und die Seite brach beim Lesen ab. JA2 liest weiter
   `quests.edt`.
10. **Profil 75** ist im Fork Deidranna. Ihr Tod ändert mit UB weder Moral noch Loyalität, und
    `fPlayerFinishedTheGame` wird nicht gesetzt (das braucht nur der Abspann von JA2).

Bei der Umsetzung entschieden:

- **Morris in L15-3:** Profil 75 hat im `PROF.DAT`, das das Spiel liest, den Sektor P3. Ein neues
  Spiel setzt es deshalb nach L15-3, sonst stünde Morris nie dort. Etappe 4 ersetzt das durch die
  Daten aus `JA25PROF.DAT`. Bis dahin trägt Morris Deidrannas Namen und Ausrüstung.
  (Seit Etappe 4a entfallen: Morris steht laut seinem UB-Profil in L15-3 und trägt dort Barrett und
  Notiz.)
- **Die 2 Sekunden nach dem Schalter** laufen auf der Spieluhr (`GetJA2Clock`), nicht auf der
  Weltuhr. Die Weltuhr steht im Rundenkampf und während die Oberfläche gesperrt ist, das Ende
  begänne sonst nie. Die Zeit weicht dadurch leicht vom Original ab.
- **Speichern und Karte** sperrt `UB::IsEndingUnderway()` statt des Kennzeichens
  `IN_ENDGAME_SEQUENCE`. Die Wirkung ist dieselbe, die Sperre gilt aber schon in den 2 Sekunden
  vor dem Ausblenden, und sie hinterlässt kein Kennzeichen in der taktischen Ansicht. Die Wartezeit
  steht nicht im Spielstand, deshalb darf vorher niemand speichern.

Bekannte Grenzen:

- **Eigener Text für die Notiz** bis Etappe 5, ein schlichtes Meldungsfenster statt des
  Textfensters eines Söldners, ohne die Verzögerung des Originals. Seit 5e liest ein Söldner mit den
  Sprüchen von UB sie vor, das Fenster bleibt der Weg ohne ihn (nach 1 s).
- **Kein Laptop und keine Abschiedszitate** am Ende (Etappe 5). Nach K16 folgt immer gleich der
  Abspann. Seit 5f verabschieden sich die Söldner, danach kommt der Laptop mit Enricos Mail oder,
  mit kaputtem Laptop, der Abspann mit `nolaptop.edt`, siehe „Etappe 5f“.
- **Kein Video des Endes** bis Etappe 3d. Der Bildschirm blendet aus und K16 wieder ein. Seit 3d
  spielt dazwischen das Video, wenn es umgewandelt ist.
- **Die Zeiger auf Schaltpult und Feld 14744** nach dem Lesen der Notiz: Der zweite kommt nach
  3 Sekunden Echtzeit, nicht Spielzeit.
- **Morris** sagt nichts, wenn er die Söldner sieht, verletzt oder stirbt (Etappe 5). Seit 5e
  spricht er den Trupp an und droht, siehe „Etappe 5e“.
- `ub.quest.ending` bleibt nach dem Abspann gesetzt, bis ein neues Spiel beginnt oder ein Spielstand
  geladen wird. Im Hauptmenü schadet das nicht.
- Im Rundenkampf laufen die Söldner nur so weit, wie ihre Aktionspunkte reichen. Das Ende beginnt
  trotzdem nach 2 Sekunden.
- **Nicht getestet:** Die 2 Sekunden laufen ab, während ein Gegner gerade einen Unterbrechungszug
  hat. Der Code hält die Sperre auch dann aufrecht, ein Test dafür fehlt.
- Begleiter (EPC) im Trupp zählen beim Aufheben der Notiz wie Söldner.

## Etappe 3b: Abweichungen und Grenzen

Tunnel, Tor, Komplex und Angriffe im Untergrund
([Plan](../superpowers/plans/2026-12-20-unfinished-business-stage-3b.md), 66654390b..951341580 und
der Dokumentationscommit danach). Der Trupp kommt jetzt von J14-1 bis L15-3. Der Selbsttest
`complexwalk` prüft den Weg: Er sucht jeweils einen Pfad zum Ziel und setzt den Trupp dann daneben.
Das Tor tritt er wie ein Spieler, die anderen Türen öffnet eine Hilfsfunktion des Tests direkt
und entfernt ihre Schlösser.

Entscheidungen des Plans:

1. **Angreifer im Untergrund erscheinen**, auch wenn Söldner im Zielsektor stehen. Im Original
   verhindert das ein Fehler (`Queen Command.c:917` nimmt Gruppen nur an der Oberfläche). Umgesetzt
   ist, was gemeint war.
2. **Ablauf wie im Original:** Die Gruppe steht sofort im Zielsektor, und die Kampfvorschau kommt
   gleich, ohne Ereignis unterwegs. Wechselt der Trupp gerade den Sektor, wartet die Prüfung, bis er
   angekommen ist.
3. **Angriffsfeld nicht begehbar:** Im Untergrund kommen die Angreifer dann auf das nächste
   begehbare Feld darum, denn dort gibt es keinen Rand. Ohne Feld kommen sie in die Kartenmitte.
4. **Gegner beim Betreten von K15-1:** Nach Lärm am Tor stellt das Spiel bis zu drei Gegner nahe
   dem Eingang aus K14-1. Im Original wird dabei ein Gegner dreimal versetzt, und mit weniger als drei
   Gegnern hängt das Spiel. Hier wird jeder Gegner höchstens einmal versetzt, und es endet, wenn
   keiner mehr übrig ist. Wie im Original geschieht das bei jedem Betreten, nicht nur aus K14-1, aber
   nur einmal je Spiel.
5. **Tor ohne Zitat:** Im Original bricht das Spiel den ersten Versuch ab, das Tor zu treten, zu
   hebeln oder zu sprengen, damit ein Söldner einen Hinweis sagen kann. Das entfällt bis Etappe 5,
   seit 5e ist es da.
6. **Keine Zitate** am Tor, an der befestigten Tür, am Schalter, in der geräumten K15 und in J14-1
   (seit 5e da, mit Aktion 27 und den Kennzeichen 0x08, 0x10 und 0x8000, siehe „Etappe 5e“).
   Aktion 27 (Tür gesehen) und die Kennzeichen 0x08, 0x10 und 0x8000 entfielen deshalb bis 5e. Die Aktionen
   25, 26 und 29 kennt das Spiel, sie tun bis Etappe 3c und 4 nichts und erzeugen keine Warnung mehr.
7. **„Je befreit“** steht im Spielstand (`ub.liberated`). Es ersetzt in `HaveMercsBeenInComplex` die
   Frage „gehört K15-1 jetzt dem Spieler“. Das Entfernen der Detail-Platzierungen in
   zurückeroberten Sektoren kam in 5g (siehe „Etappe 5g“, Regel 10).
8. **PATCH109 ganz:** kein Rückzug und keine automatische Berechnung im Untergrund und in K15, kein
   Rückzug in H7.
9. **PATCH171 ganz:** Gegner und Zivilisten gehen nicht durch die geschlossenen Türen in K15 und
   K15-1, und auch nicht durch die in I10.
10. **Biggens** (Aktionen 25 und 26), **Morris**, das **Schaltpult in L15-3** und die
    **Entlassungssperre** ab Spalte 14 kommen in Etappe 3c und 4.

Bei der Umsetzung entschieden:

- **Lärm durch Explosionen:** Wie im Original zählt in J14-1 und K14-1 jede Explosion, die eine
  Struktur erreicht. Das Spiel fragt, bevor feststeht, ob die Struktur Schaden nimmt. Auch eine
  unzerstörbare Wand, eine Person oder eine Leiche zählt.
- **Befestigte Tür:** Der Schalter in K15 merkt sich nur, dass die Tür offen ist. Beim nächsten
  Betreten von K15-1 geht sie auf, und zwar sofort mit der Grafik. Im Original wechselte die Grafik
  erst beim nächsten Laden des Sektors oder wenn jemand die Tür sieht. Wie im Original und in JA2
  zeigt die Tür ihren Zustand, sobald ein Söldner sie sieht.
- **Rückzug auf dem Bildschirm der automatischen Berechnung:** Der Knopf ist nur im Untergrund, in
  K15 und in H7 aus. Das Original schaltet ihn durch einen Fehler (Ebene −1) überall aus.
- **Automatische Berechnung, wenn der Spieler angreift:** bleibt erlaubt wie in JA2. Die Sperre im
  Original stammt aus älterem UB-Code, nicht aus PATCH109.
- **Kampfvorschau nach dem Laden:** Wartet eine Angreifergruppe im Untergrund auf den Kampf, wenn
  der Spielstand geladen wird, öffnet sich die Kampfvorschau wieder. Im Original bliebe die Gruppe
  stehen, ohne je zu kämpfen.
- **Zwei Änderungen an JA2-Code ohne Schalter für UB.** Sie wirken nur auf Gegnergruppen im
  Untergrund, und die gibt es in JA2 nie (dort stehen Gegner im Untergrund fest in ihrem Sektor).
  Die Selbsttests ohne UB (`undergroundgroup` im Keller von Tixa, `autoresolve-retreat`,
  `counterattack`, `load`) zeigen unverändertes Verhalten.
  1. `LoadStrategicAI` (`Strategic_AI.cc`): Ruhende Gruppen im Untergrund verteilt das Laden nicht
     mehr als „schwebende Gruppe“ neu. Sonst verschwänden die Angreifer nach dem Laden.
  2. `AddEnemyGroupsToUndergroundBattle` (`Queen_Command.cc`): Beim Betreten eines Sektors im
     Untergrund kommen alle Gruppen dort in den Kampf, auch nach dem Laden. Dazu zählt
     `NumEnemiesInAnySector` Gruppen auf allen Ebenen.

  Die dritte Änderung, in `SetCurrentWorldSector` (`StrategicMap.cc`), gilt nur mit UB
  (`UB::IsActive()`): Ist der Zielsektor im Untergrund schon geladen und stehen dort lebende
  Gegner, kommen wartende Gegnergruppen dazu. Kein Selbsttest ohne UB erreicht diesen Zweig.

Was der Selbsttest `complexwalk` über den Weg zeigt:

- **J14-1 nur mit dem ganzen Trupp:** Auf Ebene 1 lässt `OKForSectorExit` einen Söldner nur dann
  über den Rand gehen, wenn sein ganzer Trupp am Rand steht. Die Zeit im Untergrund rechnet die
  Funktion erst ab Ebene 2 (`z > 1`), wie im Original und in JA2. Wer allein gehen will, braucht
  einen eigenen Trupp. Auf Ebene 2 (K15-2 nach L15-2) darf ein Söldner allein gehen. Das bleibt so.
- **Das Tor** 4742 ist der einzige Weg von K14-1 nach K15-1, auch wenn alle anderen Türen offen
  sind. Treten öffnet es nach einigen Versuchen.
- **K15-1 nach K15-2 nur über K15:** Vom Tunnel aus findet sich kein Pfad nach unten, solange die
  befestigte Tür zu ist, auch wenn die Hilfsfunktion alle anderen Türen geöffnet hat. Der Trupp muss
  nach K15 hinauf, dort den Schalter (Feld 12439) benutzen und nach K15-1 zurückkehren. Das ist der
  Weg des Originals.

Bekannte Grenzen:

- **Keine Zitate und Hinweise.** Niemand sagt dem Spieler, dass Lärm am Tor die Gegner im Komplex
  warnt, dass das Tor verschlossen ist oder dass der Schalter in K15 die Tür in K15-1 öffnet. Seit 5e
  sagen die Söldner mit den Sprüchen von UB das Tor, die Tür und den Schalter an.
- **Detail-Platzierungen** (erledigt in 5g, „Etappe 5g“, Regel 10) in zurückeroberten Sektoren
  wurden bis 5g nicht entfernt (`Ja25 Strategic Ai.c:2609-2622`). Kehrten Gegner in einen Sektor
  zurück, den der Spieler schon einmal befreit hatte, standen sie wieder auf den Plätzen der Karte,
  mit deren Ausrüstung. Im Original kommen sie dann als gewöhnliche Soldaten.
- **Pausensperre:** In einem Selbsttest blieb die Kartenansicht einmal gesperrt
  (`PauseStateLocked`), nachdem Söldner gesprochen hatten. Der Grund ist nicht bekannt. Die
  Selbsttests warten seither, bis niemand mehr spricht, bevor der Trupp den Sektor verlässt.
- Was der Spieler über Gegner im Untergrund weiß, liest die Kampfvorschau weiter aus den Merkern
  des Sektors an der Oberfläche. Die Zahl der Gegner stimmt.
- Gegnergruppen speichern ihre Herkunft ohne Ebene. Das schadet nicht: Im Untergrund bestimmt das
  Angriffsfeld, wo sie ankommen.
- Die Explosion an der Tür in K15-1 (aufsprengen statt Schalter) prüft kein Test.
- **K15 gehört dem Spieler, der Schalter dort ist nicht benutzt:** Angreifer auf K15-1 kommen dann
  auf Feld 11739 hinter der geschlossenen befestigten Tür an. Sie erreichen die Söldner nicht und
  die Söldner sie nicht, und Rückzug ist verboten. Das ist das Verhalten des Originals.

## Etappe 3a: Abweichungen und Grenzen

Entscheidungen des Plans (Zitate und Töne, Fakt 423, Zaun, Darstellung, Tunnel 2) und was bei der
Umsetzung dazukam:

1. **Keine Söldner-Zitate, keine Textfenster, kein Alarmton, keine Ventilatorgeräusche.** Zitate
   gehören zu Etappe 5, mit JA2-Söldnern liefen unpassende Sätze.
2. **Fakt 423** (Biggens im Trupp, Ventilator angehalten) wird nicht gesetzt, Biggens kommt mit
   seinem Anwerbegespräch in Etappe 5.
3. **Zaun-Schock in J13 (PATCH202)** ist übernommen. Der Schock spielt wie im Original den Ton der
   elektrischen Tür (die Entscheidung 1 schließt nur Alarm und Ventilator aus).
4. **Darstellung des Ventilators:** nur der Tausch der Grafik (Untertyp 1 und 7) und das
   Neuzeichnen, nicht die Zeichenreihenfolge (PATCH024/025/041/042/044). In 5g weggelassen, siehe
   „Etappe 5g“.
5. **Tunnel 2:** Das Original prüft in K14-1 das Kennzeichen für Tunnel 1 (`strategicmap.c:5513`),
   ein Fehler. Hier prüft K14-1 das Kennzeichen für Tunnel 2.

Weitere Abweichungen vom Original:

- **Geld:** Das Original hat ein Bit für das Geld in H9 und I10. Hier hat jeder Sektor sein Bit,
  sonst fehlte das Geld im zweiten Sektor, sobald der erste betreten wurde.
- **Ventilator und Weg zum Ausgang:** Läuft der Ventilator wieder an, während Söldner zum Ausgang
  gehen, würde der Sprung keinen Ausgang finden. Deshalb startet er in dieser Zeit nicht neu,
  sondern nach dem nächsten Zug oder beim nächsten Laden von J13. Steht ein Söldner beim
  Neustart auf Feld 10979, wird er auf das nächste freie Feld gesetzt (Umkreis 5).
- **Durchgang:** Wie der Trupp durchkam, wird in `JumpIntoAdjacentSector` vermerkt, nicht im
  Dialog beim Verlassen des Sektors. Es zählt nur der Weg nach J14-1, wer J13 am Kartenrand
  verlässt, ist nicht „durchgekommen“.
- **K14-1:** Die Gegner des zweiten Tunnels stehen auf allen 30 Eintrittsfeldern der Liste, das
  Original hört nach 26 auf (Assert).
- **Spielstand:** Das Laden stellt den Ventilator ebenfalls her (`SaveLoadGame.cc`), sonst bliebe
  der Durchgang nach dem Laden offen.

Bekannte Grenzen:

- **Kein Hinweis für den Spieler.** Ohne Zitate und Textfenster erfährt niemand, dass der
  Ventilator anhält oder gesprengt werden kann. Seit 5e geben die Söldner mit den Sprüchen von UB den
  Hinweis, der Alarm läutet. Seit 5g ist auch der Ventilator zu hören (siehe „Etappe 5g“).
- **Bedingung zum Anhalten:** Die Zufallsbedingung des Originals („ein zufällig gewählter markierter
  Platz ist belegt und sein Gegner ist der Sterbende“) kann nie zutreffen, denn der Sterbende ist
  schon nicht mehr am Leben. Sie ist 1:1 übernommen. Praktisch hält der Ventilator an, wenn höchstens
  zwei markierte Gegner leben. Von den vier Plätzen sind meist nur zwei oder drei besetzt.
- **Zeichenreihenfolge** des Ventilators (Söldner davor oder dahinter) ist nicht abgestimmt. Wie
  Untertyp 7 im Spiel aussieht, hat noch niemand angesehen. In 5g weggelassen, in 5h ansehen.
- Ein schwacher Sprengstoff, der den laufenden Ventilator nur beschädigt, öffnet den Ausgang, lässt
  aber die Grafik des laufenden Ventilators stehen (wie im Original).
- Die Kennzeichen „Gegner in Tunnel 1/2“ werden nie gelöscht, wie im Original: Jedes spätere Laden
  des Tunnels (nicht aus einem Spielstand) stellt die Gegner wieder an den Eingang.
- „Schon im Komplex“ hieß hier: K15-1 gehört dem Spieler oder Söldner stehen dort. Seit Etappe 3b
  zählt wie im Original, ob K15-1 je befreit war (`ub.liberated`).
- Entscheidung 5 (nur das Kennzeichen von K14-1 stellt dort die Gegner an den Eingang) prüft
  `fanblast`. Die Sprengung, während Söldner in K14-1 stehen, hat keinen Selbsttest. K14-1 ist nur
  über J14-1 erreichbar, dafür braucht es einen auf zwei Sektoren geteilten Trupp.
- Die Questbeschreibung 23 in der Debug-Liste lautet noch „No 23 Yet“.

## Entscheidungen in Etappe 2b

Maßstab ist das Spielgefühl von UB, nicht Bit-Gleichheit. An diesen Stellen weicht Etappe 2b
bewusst vom Original ab oder hält fest, was das Original tut:

1. **Abstand zwischen Prüfungen:** Das Original würfelt den Zufallsanteil von bis zu 120 Minuten
   in jedem Bild neu und prüft deshalb praktisch nach dem Grundabstand. Hier gilt genau der
   Grundabstand: 300, 180 oder 120 Minuten auf leicht, mittel oder schwer.
2. **Zielfeld 17522:** Das Original schickt alle Angriffe ohne eigenes Feld an der Oberfläche auf
   Feld 17522. Hier gilt ein Zielfeld nur, wenn es auf der Karte begehbar ist, sonst kommen die
   Angreifer vom Rand der Angriffsrichtung. Das gilt für jedes Zielfeld, nicht nur für 17522.
3. **Untergrund:** Angriffe im Untergrund und alles um Tunnel, Lüfter und Komplex gehören zu
   Etappe 3. Die Gegner greifen nur Sektoren an der Oberfläche an. Seit Etappe 3b gilt das
   nicht mehr.
4. **Angriff auf H7:** Das Ereignis um 7:10 Uhr kommt wie im Original jeden Tag, wirkt aber nur,
   wenn H7 geladen ist und Söldner dort stehen. Eine Gruppe ohne Soldaten entsteht nicht.
5. **Gegnerstärke:** Die Werte nach Schwierigkeit ändern sich wie im Original für Verwaltung und
   Elite, nicht für Soldaten, die als Angreifer entstehen, und nicht für Zivilisten. Wer auf der
   Karte steht, wird wie im Original angepasst, auch normale Soldaten. Für H11 und K16 hat das
   Original keinen Ortswert, hier gilt der des Nachbarn: H11 wie I11 (19), K16 wie K15 (30).
6. **H8-Warnung und John Kulba** gehören zu Etappe 5. Das Ereignis für H8 wird nicht eingeplant.
7. **Eroberter Sektor:** Nimmt der Gegner einen leeren Sektor ein, zählt er für die Strategie-KI
   und den Fortschritt weiter als Sektor des Spielers, und der nächste Angriff trifft ihn wieder,
   mit mehr Soldaten als zuvor. Das ist wie im Original und bleibt so. Fühlt es sich im
   Spiel falsch an, wird es in Etappe 5 neu bewertet.
8. **Nur einmal stärker:** Im Original werden Werte und Erfahrungsstufe überlebender Gegner bei
   jedem Betreten des Sektors erneut angepasst: Auf schwer werden sie mit jedem Besuch stärker, auf
   leicht schwächer. Hier geschieht das je Gegner nur einmal.
9. **Zielfeld im Spielstand:** Das Original merkt sich das Zielfeld eines Angriffs nur im Speicher,
   nach dem Laden kämen die Angreifer vom Rand. Hier liegt es im Spielstand (`ub.sai.gridno`).

Der Vorkampf-Bildschirm zeigt einen Angriff außerhalb von Städten als Zusammentreffen, nicht als
Überfall. Das tut auch das Original.

## Patches

Grundlage ist die Patch-Tabelle aus
[Issue #254](https://github.com/ja2-stracciatella/ja2-stracciatella/issues/254): alle Einträge der
Prioritäten 1 und 2, dazu PATCH041 und PATCH042. „Vorlage“ ist der Commit in
[ja2-ub-comparison](https://github.com/ja2-derek/ja2-ub-comparison), denn manche Patches haben
mehrere. Die Commits unter „Commit oder Grund“ gehören zu diesem Repository.

- **erledigt**: in diesem Branch umgesetzt
- **schon vorhanden**: konnte Stracciatella bereits
- **offen**: fehlt ganz oder teilweise (seit 5g keine Zeile mehr). Das gilt auch, wenn es die JSON-Datei schon gibt, die Mod
  den UB-Wert aber noch nicht setzt. Die Etappe ist nach dem
  [Entwurf](../superpowers/specs/2026-12-13-unfinished-business-design.md) geschätzt.
- **weggelassen**: bewusst nicht übernommen

| Priorität | erledigt | schon vorhanden | weggelassen |
|---|---|---|---|
| 1 | 23 | 5 | 3 |
| 2 | 95 | 2 | 5 |
| 0 (PATCH041/042) | 0 | 0 | 2 |

### Priorität 1

| Patch | Vorlage | Bereich | Beschreibung | Status | Commit oder Grund |
|---|---|---|---|---|---|
| PATCH018 | 4c74b47c | Campaign/StartSeq | introduce START_SECTOR_X and START_SECTOR_Y defines | schon vorhanden | Startsektor kommt aus `game.json`, die Mod setzt H7 (2949bcfbd) |
| PATCH020 | c41920c5 | TileEngine/Tileset | add tileset enum entries | schon vorhanden | `World_Tileset_Enums.h` |
| PATCH025 | c8b1c1c8 | Engine/TileEngine | add hack necessary to render the fan in J13 | weggelassen | Der Ventilator wechselt seine Grafik und wird neu gezeichnet (6065835ce). Die Zeichenreihenfolge (mit `Z_AWARE_DYNAMIC_TILE`, PATCH024) ist nur Darstellung und bräuchte einen eigenen Weg für den Z-Puffer im Zeichnen, den JA2 und `ios-port` teilen; das Original nennt es selbst einen Behelf. In 5h ansehen, stört es, eigene Etappe (5g) |
| PATCH055 | 0dee07fd | Engine/DisableFeature | no strategic ai | erledigt | Schalter `queen_ai`: keine Garnisonen, Patrouillen und Pläne der Königin (39d57ad39) |
| PATCH058 | dfc2997a | Campaign/StartSeq | handling game start sequence | erledigt | Der Trupp landet auf den Absturzfeldern in H7 (e2485020f, 562db37bc). H7 gehört nach der Landung dem Spieler (db7dc2518). Das Video des Absturzes spielt nach Jerrys Satz 21 (8d02bec95, c0a876ca8). Absturzszene, Jerry und kaputter Laptop (bdab55347..d3f4be06c), spätere Söldner ohne Hubschrauber (Etappe 5b) |
| PATCH061 | 805fd3a2 | Data | renamed some resource files | erledigt | Jede Datei mit UB-eigenem Namen wird gelesen: `JA25PROF.DAT` und `QUESTS25.EDT` (99213a317, e4a305847), `ITMDSC25.EDT` (ecdcd10b6), `AIMPOL25.EDT` (42feba4fb), `IMPTXT25.EDT` (bb4ff6212), `EMAIL25.EDT` (2f22a8595), `NOLAPTOP.EDT` (713e860f0), Karten aus dem UB-Ordner (391142fca), `RIS25.EDT` für Enricos Akte (6f75d9fee, 5183a0229; gehört zu PATCH017 4f585617). Dazu Hauptmenü `MM24BACKGROUND.STI`, Symbol `POWERGENICON.STI` und Ladebild `LS_UPSTAIRS.STI` (76b4c99fc). Unbenutzt: `PROEDIT25.EXE` (Editor), `JA25UPDATEBASE.STI` (nur für den Import) |
| PATCH096 | 38c8a340 | Campaign/Quests | adding UB quests and events | erledigt | Quest 23 läuft ab Spielstart, Fakt 422 (9a19a460f), endet am Raketenschalter (ed4726654), Texte aus `QUESTS25.EDT` (e4a305847). Quest 24 (1f52aa66a, 9871667a3), 25 (09b3549f1, c514f9531), 26 (8276b0f3b), Ereignisse 79 bis 83 (12c2de161, bfb3f963a), Fakten 400 bis 424 (ebf9bb154). UB hat keine weiteren Quests (geprüft in 5g) |
| PATCH110 | 5d7b2b7f | Data | DATA - update strategic movement costs | erledigt | 92e840de2. Wo UB für Hin- und Rückweg verschiedene Kosten hat, gilt der höhere Wert |
| PATCH111 | 9cd5b3a7 | Data | DATA - update SAM air control table | erledigt | Luftraumtabelle nur Nullen (92e840de2) |
| PATCH112 | 42e4908e | Data | DATA - update town sectors | erledigt | Varrez (H11, I10, I11) und die verlassene Mine (I13), alle anderen Städte ohne Sektoren (92e840de2) |
| PATCH118 | 426c6966 | Map | supporting new map format | weggelassen | Alle 24 Karten (Format 5.0/26) laden, eine fehlende Karte ist ein Fehler (391142fca, 16f3272e7, c688c9058). Die Unterscheidung für Format 27 braucht keine ausgelieferte Karte, eigene Karten gehören nicht zu UB (5g) |
| PATCH118 | 842ad3ab | Map | MAP - handling diff map versions | schon vorhanden | `ValidateAndUpdateMapVersionIfNecessary` in `Map_Information.cc`. Die Vorlage stellt nur die JA2-Funktion wieder her |
| PATCH118 | 8490de54 | Map | MAP - new map minor version and radarmap handling | weggelassen | Fehlt ein Radarbild (K16), bleibt das Radar leer (7e115da31). Format 27 mit eingebettetem Radarbild hat keine ausgelieferte Karte (alle Format 26), eigene Karten gehören nicht zu UB (5g) |
| PATCH119 | a9d2a98a | TileEngine/Tileset | MAP - handling of JA25 new tilesets | schon vorhanden | `WorldDef.cc` |
| PATCH120 | e3baf3c7 | TileEngine/Tileset | TILESET - handle new default tileset | schon vorhanden | `WorldDef.cc`, `GetDefaultTileset` |
| PATCH121 | 8fb81ae1 | Campaign/StartSeq | special handling for sector H7 | erledigt | e2485020f, 8da0f4132 |
| PATCH123 | 5171b51f | Campaign/Sectors | handling UB mission specific explosions and bomb triggers | erledigt | Sprengen des Ventilators (a86b311ce), Lärm durch Explosionen in J14-1 und K14-1, Schalter der befestigten Tür (Aktion 28), Aktionen 25 bis 29 bekannt (66654390b, e49959194), Raketenschalter (Aktion 29 in L15-3) und einmaliger Druckschalter 12068 (ed4726654), Biggens' Aktionsgegenstände 25 und 26 und Einsturz des Mineneingangs in I13 (6cf79d22c). Zitat zu Aktion 27 und die Hinweise der Söldner (c8e564037) |
| PATCH127 | 06b484eb | StrategicAI | SAI - update sector status | erledigt | Besitz unter `ub.owned_sectors` (39d57ad39). Jeder Besitzwechsel setzt die Zeiten und Wahrscheinlichkeiten der Angriffe zurück (c715a297f) |
| PATCH127 | 802bb5cc | StrategicAI | SAI - Strategic AI 2.5 | erledigt | Gegner zu Beginn (39d57ad39), Angriffsregeln (c715a297f), Angriffe an der Oberfläche (9b30d2846), erster Angriff auf H7 (12c2de161), „je befreit“ (21947dbb8), Gruppen im Untergrund (06e60d977), Angriffe im Untergrund mit Wahl der Ebene und sofortiger Kampfvorschau (951341580), Detail-Platzierungen in zurückeroberten Sektoren entfernt (8911d55d9) |
| PATCH127 | 838de8af | StrategicAI | SAI - Strategic AI 2.5 | erledigt | Ereignis 79, täglich um 7:10 Uhr (12c2de161) |
| PATCH127 | 88f97d74 | StrategicAI | handle update SAI | erledigt | Prüfung in jedem Bild auf der taktischen und der Kartenansicht (9b30d2846), Zustand beim Spielstart (c715a297f) |
| PATCH128 | 62538090 | Campaign/Sectors | no omerta | erledigt | Omerta hat in UB keine Sektoren (92e840de2), die Abfrage in `Player_Command.cc` greift nie |
| PATCH128 | d903dcc0 | Campaign/Sectors | no omerta | erledigt | Wie oben, die Abfrage in `Keys.cc` greift nie |
| PATCH140 | 9380b39c | Campaign/NPC | Logic related to NPC Morris | erledigt | Morris in L15-3 mit seiner Notiz (3e15f824f), Notiz öffnet das Schaltpult (b373443f3). Gespräch, Drohung, Tod und die vorgelesene Notiz (c7ced9ef1, b8f028eb3) |
| PATCH140 | 05b0fc15 | Campaign/Quests | main quest DESTROY MISSLES | erledigt | Start (seit 3a über `UB::StartMainQuest`), Zustand im Spielstand, Geld in H9 und I10 (9a19a460f), Schalter und Ende bis zum Abspann (ed4726654, 646a5bd0c). Das Video des Endes (97d5423cd). Abschiede, Laptop mit Enricos Mail und Abspann ohne Laptop (a0124d4d6, f34175ec2, 713e860f0) |
| PATCH141 | 608bdd8c | Campaign/Sectors | CAMPAIGN - more power generator fan logic | erledigt | Anhalten, Anlaufen, Sprengen, Durchgang (6065835ce, a86b311ce). Grafik nur getauscht. Zitate und Alarm seit 5e (5b7fc4cb3, c8e564037), Ton des Ventilators seit 5g (8911d55d9, afd96538f) |
| PATCH141 | 63ddc4f2 | Campaign/Sectors | PowerGen sector logic | erledigt | Wie oben, dazu Gegner im Tunnel (a86b311ce) |
| PATCH166 | 7f55d90a | Campaign/Sectors | Campaign - sector modification | erledigt | Geld in H9 und I10, Ventilator in J13 beim Laden (9a19a460f, 6065835ce), befestigte Tür beim Betreten von K15-1 (e49959194), Gegner in K15-1 nach Lärm am Tor (21947dbb8), Schaltpult in L15-3 beim Betreten und Laden (b373443f3) |
| PATCH167 | f894c8d8 | Campaign/Sectors | CAMPAIGN - handling the complex entrance gate | erledigt | e49959194. Treten am Tor macht Lärm, ob es aufgeht oder nicht. Ohne Zitat und ohne den einmaligen Abbruch, der nur dem Zitat dient (Entscheidung 5) |
| PATCH189 | 06787459 | StrategicAI | SAI - supporting gsGridNoForMapEdgePointInfo | erledigt | 9b30d2846. Das Zielfeld gilt nur, wenn es begehbar ist, sonst der Rand |
| PATCH191 | e733702d | StrategicAI | SAI - set enemy encounter code on enemy invasion | erledigt | 9b30d2846. Der Vorkampf-Bildschirm macht daraus außerhalb von Städten ein Zusammentreffen, wie im Original |

### Priorität 2

| Patch | Vorlage | Bereich | Beschreibung | Status | Commit oder Grund |
|---|---|---|---|---|---|
| PATCH006 | 45ecca24 | Data | add new sounds | erledigt | Töne von Barrett, VAL und Hand Cannon (ecdcd10b6), Knicklicht beim Zünden (2dceb458c, b11e10aad), Ton des Ventilators `powergenfan.wav` in J13 und J14-1 wie im Original, Lautstärke mindestens 5 (8911d55d9, afd96538f) |
| PATCH013 | 3a1f55d9 | DisableFeature | no meanwhiles | erledigt | Schalter `meanwhiles` (31eed03fc, 442078037) |
| PATCH014 | 0bb5e26b | DisableFeature | no medical deposits | erledigt | Schalter `medical_deposits` (7474e2d43) |
| PATCH015 | 588051ec | DisableFeature | no insurance | erledigt | Schalter `insurance`: kein tägliches Ereignis (442078037), die Seite ist nicht erreichbar (7474e2d43) |
| PATCH016 | 91cf4f8c | Campaign/Civ | decrease penalty for killing civillians | erledigt | Mit UB −1 Moral für einen getöteten Zivilisten, ohne UB −5 (e3d493094). Die Loyalität der Städte fällt mit dem Schalter `town_loyalty` weg (7474e2d43) |
| PATCH019 | 9a40d982 | Campaign/NPC | disable events related to Slay | erledigt | `HandleSlayDailyEvent` mit UB aus, `HourlyCheckIfSlayAloneSoHeCanLeave` hinter `campaign_arulco_events` (Etappe 4a, Test `characters`), in 5g mit PATCH107 noch einmal geprüft |
| PATCH031 | 647a37b2 | Items/Weapons | deactivate LARGE_CREATURE_GAS | erledigt | Kein Code nötig: Das Gas kommt nur aus den Daten von 48, mit UB die VAL (ecdcd10b6). Der Selbsttest `shooting` prüft es (ccbca1367) |
| PATCH033 | b6afc268 | Engine/TileEngine | play BREAK_LIGHT_IGNITING sound in NewLightEffect() | erledigt | Ton als Wert der Lichtwirkung, für Knicklicht, Leuchtgranate und Stolperleuchte (2dceb458c, b11e10aad) |
| PATCH043 | 0fd9e964 | Engine | add IsGridNoInRadiusOfSweetSpot() | weggelassen | Nur für die Zeichenreihenfolge am Ventilator benutzt, siehe PATCH025 (5g) |
| PATCH044 | ec4c3ae6 | TileEngine/SOLDIER_Z | use SOLDIER_Z flag (AKA soldier Z buffer writing) to render soldiers near "The Fan" | weggelassen | Wie PATCH025: nur Darstellung, braucht PATCH041/042 und einen eigenen Weg für den Z-Puffer (5g) |
| PATCH045 | 59c65c26 | DisableFeature | no terrorists | erledigt | Schalter `terrorists` (442078037) |
| PATCH046 | fedc5df4 | DisableFeature | no carmen | erledigt | Schalter `terrorists` (442078037, 7474e2d43) |
| PATCH050 | 2fea69f3 | DisableFeature | no air raid | schon vorhanden | Luftangriffe gibt es in Stracciatella nicht |
| PATCH051 | 62a63c43 | DisableFeature | no BobbyR | erledigt | Schalter `bobby_ray` (7474e2d43). Die Händler bekommen weiter ihren Nachschub |
| PATCH056 | 35652c98 | DisableFeature | no bloodcat ambushes | erledigt | Schalter `bloodcat_ambushes` (442078037) |
| PATCH056 | a9c717d1 | DisableFeature | no bloodcat ambushes | erledigt | Wie oben |
| PATCH056 | e66636c7 | DisableFeature | no bloodcats ambushes | erledigt | Wie oben |
| PATCH057 | 9e145f79 | Campaign/Progress | change player progress calculation | erledigt | `UB::CampaignProgress` (39d57ad39) |
| PATCH057 | df6f765f | Campaign/Progress | adapted the progress calc by sectors control | erledigt | Besitz unter `ub.owned_sectors` im Spielstand (39d57ad39) |
| PATCH058 | 15adc32d | Campaign/StartSeq | fIgnoreGetupFromCollapseCheck for the heli crash scene | erledigt | `UB::IsLyingAfterCrash` in `BeginSoldierGetup`, Zustand unter `ub.crash.getup` (bdab55347, a7352f8e5) |
| PATCH058 | 9e543a98 | Campaign/StartSeq | more NPC Jerry and game start heli-crash seq stuff | erledigt | Jerry in H7, Antenne, Aktionen 301 und 302, Gespräch auf der Karte (dad206be1, c0a876ca8) |
| PATCH058 | a29e16d4 | Campaign/StartSeq | no intro video after main menu | erledigt | e2485020f |
| PATCH058 | 5e74e99a | Engine | Option to exit from strategic to intro screen | erledigt | `MAP_EXIT_TO_INTRO` für das Video des Absturzes (8d02bec95) |
| PATCH059 | 9f098ee0 | Campaign/NPC | no mike, no iggy, add morris | erledigt | Mit UB kein Mike und kein Joey, Morris spricht den Trupp an (c7ced9ef1). Der Gruß von Profil 68 (in JA2 Iggy, Eintrag 9) beim ersten Sehen bleibt, wie im Original (opplist.c behält den Fall von IGGY) |
| PATCH060 | 06150414 | Items/Weapons | pros of VAL_SILENT | weggelassen | Das Wort „leise“ steht nur im Programm von UB, der Fork bräuchte einen neuen Text in allen Sprachen. Die Waffe ist leise (Ton und Schalldämpfer seit 4b, 2dceb458c) (5g) |
| PATCH060 | 1b971a8a | Items/Weapons | CHE_GUEVARA_CANTEEN can be used as a Canteen | erledigt | 2dceb458c |
| PATCH060 | 2fcceea5 | Items/Weapons | adding GL_FLARE | erledigt | Gegenstand 154, passt in beide Granatwerfer (ecdcd10b6, 2dceb458c) |
| PATCH060 | 32e1f0a8 | Items/Weapons | add new UB weapons and items | erledigt | Alle Gegenstände mit Werten, Namen aus `ITMDSC25.EDT` und Bildern (ecdcd10b6), keine undefinierten Gegenstände auf den Karten (3e5012cd2), Bodenbilder wie im Original (cced6a68a) |
| PATCH065 | bd9b2013 | Merc/AIM | Laptop/AIM - change the merc hiring screen for the new simplified hiring arrangements | erledigt | Ein Preis, ein Knopf für die Gebühr und einer für die Ausrüstung, kein Spruch zur Vertragslänge (42feba4fb, a4efc98f6). Eigene Beschriftungen statt des erklärenden Satzes des Originals |
| PATCH071 | d8d42f65 | Laptop | using 2.5 email texts | erledigt | `EMAIL25.EDT` statt `email.edt`, die Anfänge der UB-Mails als Konstanten (2f22a8595). Die Mails zu Quests schickt erst Etappe 5 |
| PATCH072 | c708a1d4 | Merc/Contracts/Refund | A.I.M. refunds fully if merc is dismissed before arrival | erledigt | Ganze Gebühr zurück, Ankunft gestrichen (e99044353), E-Mail von A.I.M. mit dem Namen des Söldners (0d768a03a) |
| PATCH073 | 50caa976 | Merc | using UB soldier profiles | erledigt | `JA25PROF.DAT` statt `PROF.DAT`, Namen und Rollen der Figuren (99213a317, d2acab19e..75241568e) |
| PATCH075 | dd4fa4a9 | Merc/MERC | Laptop/MERC - adding 2 new mercs (Stogie and Gaston) to M.E.R.C. roster | erledigt | Gaston und Stogie mit Lebenslauf und Bild, alle Söldner ab Tag 1 (f2568a37f), Specks Sprüche zu ihnen (0d768a03a) |
| PATCH076 | 9cc31a91 | Merc/MERC | Laptop/MERC - now we pay Speck upfront | erledigt | f2568a37f. Bei zu wenig Geld sagt Speck Zitat 86, ohne Meldungsfenster (0d768a03a), die Buchung heißt wie in JA2 |
| PATCH079 | c4c753ac | Laptop | no new merc email | erledigt | f2568a37f |
| PATCH080 | a436e0da | Merc/Contracts/Refund | refund from M.E.R.C. | erledigt | Gebühr minus 10 Dollar zurück (e99044353), E-Mail von Speck mit dem Namen des Söldners (0d768a03a) |
| PATCH081 | 27b6b89a | Merc/Contracts/Refund | handle differently if merc leaves the team before arrival | erledigt | Keine Frage nach der Ausrüstung, nicht im Personal als gegangen (e99044353) |
| PATCH082 | 7612a0a7 | Merc/Contracts | Laptop/IMP, adding new male voice #4 | erledigt | Stimme 57 als vierte Männerstimme in `imp.patch.json` (bb4ff6212) |
| PATCH082 | a3efafcc | Merc/IMP/NewVoice | skip under heavy fire quote if voice is the new one | erledigt | `UB::SaysUnderHeavyFire`, nach der Stimme statt nach der Profilnummer (bb4ff6212) |
| PATCH082 | c1ae1447 | Merc/IMP/NewVoice | Laptop/IMP, adding new male voice | erledigt | Wie oben |
| PATCH086 | dc522ad9 | Merc/IMP | Laptop/IMP - replace personality quiz with skill/trait form | erledigt | Die Mod setzt `imp.pick_skills_directly` (bb4ff6212) |
| PATCH088 | 62906730 | Merc/IMP | Laptop/IMP - grant extra attribute points if not all skills are selectedd | schon vorhanden | `IMP_Attribute_Selection.cc`, wirkt erst mit dem Schalter aus PATCH086 |
| PATCH090 | a42e25d6 | Merc/IMP | Laptop/IMP - update the main buttons | erledigt | Mit PATCH089 (65059b1, Reihenfolge der Seiten), PATCH092 (4714169, Symbole) und PATCH095 (f23a85d, Bonuspunkte nach Abbrechen), ohne 3b1b769 (bb4ff6212, 1dc1a520b) |
| PATCH093 | 286cd1cd | Merc/IMP | Laptop/IMP - IMP chars are level 4 at start | erledigt | `starting_level` 4 in `imp.patch.json` (bb4ff6212) |
| PATCH094 | 05539371 | Merc/IMP | Laptop/IMP - IMP char always get 1 calico | erledigt | Calico 950 ohne Magazin in der Hand, dazu ein Tarnset für die Fähigkeit „getarnt“ (bb4ff6212) |
| PATCH097 | 605de937 | Campaign/Quests | laptop fix quest | erledigt | Quest 24 ab dem Absturz, kaputter Laptop, zurückgehaltene Mails, Bettys Sender (1f52aa66a, d3f4be06c), Mails zu Quests und „Verstanden“ (9871667a3), Mails der Sektoren (bf5657be0), Geschenke und Specks zweite Begrüßung (e188ec075) |
| PATCH099 | 36009e29 | Engine | Slight update to starting money | weggelassen | Entscheidung: Zahlen aus UB, aber das Startgeld wie im Fork. Mittel und schwer stimmen ohnehin, auf leicht bleibt es bei 45000 statt 40000 (`game.json`) |
| PATCH100 | 118be788 | DisableFeature | no creatures | erledigt | Schalter `creatures`, auch im Sci-Fi-Modus (442078037) |
| PATCH100 | eb598824 | DisableFeature | no monsters | erledigt | Wie oben |
| PATCH101 | 7d8f1dfd | DisableFeature | Ja25 no loyalty | erledigt | Schalter `town_loyalty` (7474e2d43) |
| PATCH102 | ad6cfbf0 | DisableFeature | Ja25 no militia | erledigt | Schalter `militia` (7474e2d43) |
| PATCH103 | 57e03be5 | DisableFeature | Ja25 no surrender | erledigt | Schalter `prisoners` (442078037) |
| PATCH104 | bbda2bb8 | DisableFeature | no queen | erledigt | Schalter `queen_ai` (39d57ad39) |
| PATCH104 | fecca3b3 | DisableFeature | Ja25 no queen | erledigt | Der Tod der Königin hat nur mit `arulco_events` Folgen (442078037, 7474e2d43) |
| PATCH107 | 672d4983 | Campaign/NPC | removing code of RPC and NPC who are not in JA 2.5 | erledigt | Mit de653828 geprüft: jede Stelle zu den Plätzen 57 bis 65 und 73 bis 77 ist abgesichert oder wirkt in UB nie (Tabelle unter „Etappe 5g“, 79ab9278b) |
| PATCH107 | de653828 | Campaign/NPC | removing code of RPC and NPC who are not in JA 2.5 | erledigt | `MakeCivHostile` und `NPC_ACTION_BOOST_TOWN_LOYALTY` mit UB aus (79ab9278b), alle anderen Stellen waren schon abgesichert (Tabelle unter „Etappe 5g“) |
| PATCH108 | d2f4cc93 | Engine | Update strategic layer AutoResolve | erledigt | Kein Vorteil von 21 mehr (442078037), `UB::IsAutoResolveForbidden` (06e60d977), dazu der Angriff der Gruppe des Spielers (8911d55d9) |
| PATCH109 | 4ca0e17a | Campaign/Sectors | Disallow retreat from certain sectors at AutoResolve prompt | erledigt | 06e60d977, 1a792d51f. Kein Rückzug im Untergrund, in K15 und H7, keine automatische Berechnung im Untergrund und in K15. Der Rückzugsknopf der automatischen Berechnung ist nur dort aus, nicht überall wie im Original |
| PATCH113 | df4fd02e | LoadScreens | add loading screens | erledigt | Zuordnung für alle 23 Sektoren, H7 bis zum ersten Besuch von H8 mit dem Absturzbild (92e840de2) |
| PATCH123 | 63d4a343 | Campaign/NPC | HasNpcSaidQuoteBefore function | erledigt | `HasNpcSaidQuoteBefore` (88814bfb6) |
| PATCH124 | 9ad057c0 | Dealer | DATA - new arms dealer inventory | erledigt | Angebot von Raul und Betty, Merker im Datenpatch (e07a47568) |
| PATCH125 | 22bf608d | Campaign/Sectors | no airport | erledigt | Schalter `helicopter` und `bobby_ray` (7474e2d43) |
| PATCH126 | 072a59ec | Campaign/Sectors | DATA - changed underground sectors; removed facilities | erledigt | Die acht UB-Ebenen (92e840de2), keine Minen (7474e2d43) |
| PATCH128 | a9715356 | Laptop | update email handling | erledigt | Spielstart-Mails, I.M.P.-Mails, Antworten und Erstattungen, abgeschaltete Mails und Verteiler mit UB zuerst (2f22a8595, 0d768a03a), Mails der Sektoren (bf5657be0), nach der Laptop-Quest mit Beförderungen und „Verstanden“ (9871667a3), Enricos Fortschrittsmails und Brief hinter `campaign_arulco_events` (442078037), Glückwünsche am Ende (f34175ec2) |
| PATCH130 | cb699f1a | Campaign/Sectors | updated for UB map sectors | erledigt | Nur UB-Sektoren sind passierbar und wählbar (92e840de2, 7e115da31). Selbsttest `sectors` betritt alle 23 |
| PATCH131 | ba88eab1 | Campaign/Sectors | removed handling related to vanilla towns | erledigt | Städte ohne Sektoren (92e840de2), ohne Loyalität, Miliz und Minen (7474e2d43) |
| PATCH132 | 70809a14 | ArmsDealer | changed shops/armsdealer | erledigt | Regeln für Betty und Raul (c514f9531). Bobby Rays Teil entfällt, Bobby Ray ist mit UB aus. Zitate und Preissonderfälle (09b3549f1, 8276b0f3b) |
| PATCH133 | 8e69b485 | ArmsDealer | changed shopkeeper cash handling | erledigt | Keine tägliche Kassenauffüllung (c514f9531). Die Wache im Handelsbildschirm ist im Fork toter Code und fehlt |
| PATCH134 | ca2beb4f | Campaign/Endgame | endgame sequence | erledigt | Ende über K16 bis zum Abspann von UB, Speichern und Karte gesperrt (646a5bd0c). Video des Endes (97d5423cd). Abschiede (a0124d4d6), Laptop mit Enricos Mail (f34175ec2), Abspann mit `nolaptop.edt` (713e860f0) |
| PATCH134 | e413c286 | Campaign/Endgame | endgame sequence | erledigt | Wie oben |
| PATCH135 | c6b4f522 | Campaign/Quests | disable some irrelevant vanilla quests and events | erledigt | Schalter `arulco_events` (442078037) |
| PATCH136 | 1bfb4e0d | StrategicAI | adjustment for enemy difficulty | erledigt | Ortswerte, Faktoren und Werte nach Schwierigkeit (39e56c6c3), je Gegner nur einmal (5dea570ec). Der Abzug für Mineneinkommen fällt mit dem Schalter `campaign_mine_income` weg, den Bonus für importierte Söldner gibt es nicht |
| PATCH136 | 2ba45ed0 | StrategicAI | adjust enemy difficulty by team's exp level | erledigt | Erfahrungsstufe nach dem Laden eines Sektors (39e56c6c3), je Gegner nur einmal (5dea570ec) |
| PATCH139 | d5c98164 | Tactical | TAI - adjust morale handling | erledigt | `CalcMorale` und `DecideActionRed` mit den Werten von UB (e3d493094) |
| PATCH142 | ebf63d24 | Campaign/RPC | RPC biggens | erledigt | Einmalige Gebühr über das Gespräch, Fakten 421 und 423 (fb337b13e), Bomben, gesperrte Ausgänge und Einsturz des Mineneingangs in I13 (6cf79d22c) |
| PATCH143 | 3d8d4c82 | Campaign/RPC | RPC Tex | erledigt | Platz in I10 (5bba1cc17), Vorstellung mit Betty und Tarnung (2c05072cf, dd0353456) |
| PATCH144 | b22a1440 | Campaign/NPC | civilians in UB towns | erledigt | Zufällige Zivilisten FATCIV/MANCIV/MINICIV/DRESSCIV, keine Kinder (68962229c). Weggelassen: die Umbenennung der Zivilgruppen 15 bis 18 (nur ein Name); „Meinung der Städte“ gibt es im Fork nicht |
| PATCH146 | 241163eb | Campaign | updated cinematic videos | erledigt | Umwandlung mit `tools/ub-convert-videos.sh` (92693ba77), Wiedergabe mit pl_mpeg (fcfcfacb4, e553d857b), Video des Endes (97d5423cd), des Absturzes (8d02bec95) |
| PATCH147 | 67332318 | Merc/Contracts | more merc hiring stuff | erledigt | Verträge ohne Ende, Anzeige auf Karte und Personal, Vertragsbeginn, Söldner beim Start anderswo, 3 statt 5 je Stufe, Gaston immer da (42feba4fb, a4efc98f6), Schirm von M.E.R.C. (f2568a37f), Entlassen unterwegs, Sperre ab Spalte 14 (e99044353), Spruch bei der Sperre (b1ec61c95), Gaben nach der Laptop-Quest (e188ec075, c8fa60191), Kosten im Personal (Korrektur nach 38d9f79e8) |
| PATCH150 | 1e5d775f | Campaign/NPC | update civilian quotes for UB | erledigt | Zitate 40 bis 43 aus `civ40.edt` bis `civ43.edt` für Zivilisten, die keine Soldaten des Feindes sind (68962229c) |
| PATCH154 | 95c5a35e | Merc/Contracts | merc departing equipment handling | erledigt | Vor der Ankunft entlassen: keine Ausrüstung, keine Frage (PATCH081, e99044353). Beim Abgang kein Fenster, die Ausrüstung bleibt im Sektor (68962229c). Die Rückfallmeldung für Söldner ohne Profil bleibt (jeder UB-Söldner hat eins) |
| PATCH159 | 9c3d50e0 | TacticalAI | TAI AI handling of Flare | erledigt | 2dceb458c. Der zweite Teil (Sicherheitsabstand im Granatwerfer) greift im Original nie, der Fork halbiert ihn für alle Lichter |
| PATCH160 | 278936cc | TacticalAI/Civ | TAI Civ  throwing rocks | erledigt | Steine ohne Sicherheitsabstand und Sparregel, Schaden nur auf dem Zielfeld, auch für `ROCK2` (e3d493094); nur Zivilisten mit Wurfanimation nehmen einen Stein (e5f11542b) |
| PATCH161 | 3be358df | Items/Weapons | HAND_CANNON handling | erledigt | 2dceb458c |
| PATCH163 | 42c9279a | Engine | camo decay rate | erledigt | Mit UB 3 je Stunde, ohne UB 2 (e3d493094) |
| PATCH164 | 49e3df81 | Engine | Must take into account the UNDERGROUND sectors | erledigt | Die Karte zeigt Gegner im Untergrund (7e115da31). Was der Spieler weiß, kommt noch aus den Merkern der Oberfläche |
| PATCH167 | 925bbc3c | TacticalAI | CAMPAIGN - handling SetEnemiesToFindThePlayerMercs | erledigt | 9b30d2846. Nach einem Angriff suchen die Gegner den Trupp, sobald er den Sektor betritt |
| PATCH168 | 8dd03c89 | Merc/Quotes | part of new gun quote implementation | erledigt | Beide Aufrufe, beim Ablegen und nach dem Aufheben (769006099) |
| PATCH168 | dfa05d08 | Merc/Quotes | merc quotes for new weapons | erledigt | 769006099, 845ae0eae; ohne Gesicht nur gemerkt (aa1e8a351) |
| PATCH169 | 3048cc13 | Merc/Quotes | QUOTE - implement DelayedMercQuote | erledigt | `DelayedMercQuote` mit Ereignis 80 (bfb3f963a), `DQ_JERRY_BROKE_TRANSMITTER` und „Brr“ (dad206be1), Notiz und Morris (c7ced9ef1), Locator (b373443f3), Ende auf der Spieluhr (a0124d4d6, 97d5423cd), Sprüche der Sektoren und des Ventilators (5b7fc4cb3, c8e564037). `MORRIS_NOTE_DISPLAY_NOTE_2` wird nie eingeplant (5e) |
| PATCH171 | 319959a9 | TacticalAI | CAMPAIGN prevents NPC / enemies entering certain doors | erledigt | e49959194. Türen in I10, K15 und K15-1 |
| PATCH174 | 80c2e413 | TacticalAI | AI can't use under-glauncher's | erledigt | 2dceb458c |
| PATCH177 | b3579f1f | Items/Weapons | VAL_SILENT is silenced without a silencer | erledigt | 2dceb458c |
| PATCH178 | 2202e65f | Items/Weapons | Ja25 no flame throuwer | erledigt | ccbca1367 |
| PATCH179 | 876fafb7 | TacticalAI | enemy soldiers have no misc items or knives | erledigt | 2dceb458c |
| PATCH185 | e58b6472 | Merc/Quotes | QUOTE - sector quotes | erledigt | 5b7fc4cb3, H8-Warnung (b1ec61c95) |
| PATCH186 | 72759c86 | Campaign/RPC | RPC John Kulba | weggelassen | John Kulba kommt nur mit dem Import eines JA2-Spielstands, den es nicht gibt (Nutzerentscheidung vom 20. Dezember 2026) |
| PATCH187 | 3b52b454 | Campaign/RPC | RPC Manuel | erledigt | Platz in H10 oder I9, Verlassen der Karte (5bba1cc17) |
| PATCH194 | 59c7c187 | Merc/Quotes | play quote on NPC hired | erledigt | 6e51b7057, ohne John Kulba |
| PATCH194 | c5401c2b | Merc/Quotes | handling merc new quotes | erledigt | Zitat 105 in I9 und H10 (5b7fc4cb3), Entlassungssperre (b1ec61c95, dd9e1e45a) |
| PATCH199 | 5dbe3c16 | Merc/IMP/NewVoice | randomly use new and old IMP merc battle sounds | erledigt | `UB::PlaysOldBattleSound` (bb4ff6212) |
| PATCH202 | 64b84903 | Campaign/Sectors | CAMPAIGN - the fences at the power plant are electrified | erledigt | 6065835ce. Mit dem Ton der elektrischen Tür, wie im Original |

### Aus Priorität 0

| Patch | Vorlage | Bereich | Beschreibung | Status | Commit oder Grund |
|---|---|---|---|---|---|
| PATCH041 | 0b53688c | TileEngine/SOLDIER_Z | add SOLDIER_Z flag (AKA soldier Z buffer writing), remove unused SOLDIER_MULTITILE_NZ flag | weggelassen | Wie PATCH025: Zeichenreihenfolge des Ventilators, nur Darstellung (5g) |
| PATCH042 | 4ddba880 | TileEngine/SOLDIER_Z | handle SOLDIER_Z flag (AKA soldier Z buffer writing) | weggelassen | Wie PATCH041 (5g) |
