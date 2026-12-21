# Figuren von Unfinished Business

Stand: 21. Dezember 2026 (Etappen 4a und 4b).

UB liest seine Profile aus `JA25PROF.DAT` statt aus `PROF.DAT` (Etappe 4a, Aufgabe 1). Dort stehen in
den Profilnummern 57 bis 65 und 73 bis 77 andere Figuren als in JA2. Die Mod gibt diesen Nummern in
`mercs-profile-info.json` die Art und den internen Namen der UB-Figur. Die übrigen JSON-Dateien
sprechen Figuren über diesen internen Namen an. Alle späteren Teile benutzen die Namen aus der
Tabelle.

## Profilnummern

| Nr. | JA2: Name, Art | UB: Figur | UB: Name, Art | Anmerkung |
|---|---|---|---|---|
| 57 | `MIGUEL`, RPC | siebter I.M.P.-Platz | `PGMALE4`, IMP | Name wie im Original-Quelltext. Stimme 4 folgt in 4d. |
| 58 | `CARLOS`, RPC | Gaston | `GASTON`, MERC | Anheuern über M.E.R.C. folgt in 4c. |
| 59 | `IRA`, RPC | Stogie | `STOGIE`, MERC | Anheuern über M.E.R.C. folgt in 4c. |
| 60 | `DIMITRI`, RPC | Manuel | `MANUEL`, RPC | I9 |
| 61 | `DEVIN`, RPC | Biggens | `BIGGENS`, RPC | I13. Kein Händler. |
| 62 | `ROBOT`, RPC | John Kulba | `JOHN_K`, RPC | Kein Sektor. Er käme nur über den Import, den es nicht gibt. |
| 63 | `HAMOUS`, RPC | Roboter (unbenutzt) | `ROBOT_UB`, RPC | |
| 64 | `SLAY`, RPC | Tex | `TEX`, RPC | |
| 65 | `RPC65`, RPC | Slay (unbenutzt) | `SLAY_UB`, RPC | |
| 73 | `DARREL`, RPC | Betty | `BETTY`, NPC | I10, Händlerin |
| 74 | `PERKO`, RPC | Raul | `RAUL`, NPC | I11, Händler |
| 75 | `QUEEN`, NPC | Morris | `MORRIS`, NPC | L15-3 |
| 76 | `AUNTIE`, NPC | Jerry Melo | `JERRY`, NPC | H7 |
| 77 | `ENRICO`, NPC | Rudy | `RUDY`, NPC | J13 |

Die Sektoren stehen in `JA25PROF.DAT`, nicht in der Mod. Die Profile 66 bis 72 und ab 78 sind in UB
dieselben Figuren wie in JA2. Die fest verdrahteten Nummern im C++-Code (`SLAY`, `DEVIN`, `QUEEN`
und andere) bleiben die Namen von JA2. Wo die JA2-Regel mit UB falsch wäre, hat sie eine UB-Weiche
(siehe unten).

## Gepatchte JSON-Dateien

Jeder Patch prüft mit einem `test`, dass er den alten Eintrag ersetzt oder entfernt.

| Datei | Mit UB |
|---|---|
| `mercs-profile-info.json` | Namen und Arten wie in der Tabelle. |
| `mercs-rpc-small-faces.json` | Augen und Mund des kleinen Porträts für 58 bis 65, 73 und 74 aus dem Original (`Tactical/Faces.c`). Jerry (76) kommt dazu. Der Eintrag für 57 entfällt, denn dort steht eine I.M.P.-Figur. |
| `strategic-map-npc-placements.json` | Die Einträge für Devin und Hamous entfallen. Biggens und Profil 63 ziehen nicht umher, und die Ereignisse, die beide in Arulco umsetzen, laufen in UB nicht. |
| `script-records-control.json` | Morris spielt in den Zwischenszenen von Deidranna nicht mit. Die Einträge von `QUEEN` entfallen. Die Zwischenszenen laufen in UB ohnehin nicht. |
| `dealers.json` | Platzhalter, siehe unten. |

`mercs-relations.json`, `script-records-NPCs.json` und die übrigen Dateien nennen keine dieser
Figuren.

## Händler bis Etappe 4e

Die Händlernummer ist die Stelle in `dealers.json`, und der Code erwartet 19 Einträge. Entfernen
lassen sich die Einträge von Devin (Händler 5) und Perko (Händler 16) also nicht. Mit UB stehen in
ihren Profilen 61 und 74 aber Biggens und Raul. Die Mod setzt deshalb Platzhalter:

- Händler 5 ist Betty (73), Händler 16 ist Raul (74). Art (kauft und verkauft), Preise und
  Startgeld kommen aus dem Original, dazu „keine Ware“ (`HAS_NO_INVENTORY`).
- `dealer-inventory-betty.json` und `dealer-inventory-raul.json` sind leer.

Kein Händlereintrag zeigt auf Biggens, Morris oder eine andere UB-Figur. Etappe 4e legt die
endgültigen Plätze fest und bringt die Ware und die Regeln der beiden.

## Sonderregeln von JA2 im Code

Der C++-Code nennt die Nummern mit den Namen von JA2 (`SLAY`, `DEVIN`, `ROBOT`, `QUEEN` …). Mit UB
gelten diese Regeln nicht für die UB-Figur derselben Nummer. Das Original hatte dafür
seine Aufzählung umnummeriert und die Regeln für Deidranna, Ira, Miguel und andere auskommentiert.

| Nummer | Regel von JA2, mit UB abgeschaltet |
|---|---|
| 61 (Devin → Biggens) | Beim Spielstart zum Umherziehen eingerichtet; verlässt den Trupp, wenn er gelernt hat, jemanden zu hassen. |
| 64 (Slay → Tex) | Vertrag über eine Woche beim Anwerben, Restzeit im Kartenbildschirm und im Laptop, verschwindet am letzten Tag; wird beim Angriff nicht feindlich, sondern spricht; zieht im Kampf nicht als Erster; ein Fakt „Slay im Sektor“ und „Slay 48 Stunden angeheuert“. |
| 62 (Roboter → John Kulba) | Fakten zum Roboter bei seinem Tod und beim Betreten eines Sektors, Fernsteuerung, nur die Hand im Laptop-Inventar, kein Gesprächsskript. |
| 75 (Deidranna → Morris) | Gegenstände nach dem Tod sofort sichtbar, KI zur Treppe in Meduna, Alarm in Meduna, Lügenprobe gegen ihre Werte, Fakt „Königin tot“. |
| 59 (Ira → Stogie), 60 (Dimitri → Manuel), 57 (Miguel → I.M.P.) | Ausnahmen bei Sprüchen „Sektor sicher“ und „Feinde da“, Sprüche beim Ansprechen eines eigenen Söldners, Ira beim Anwerben, Fakten zu Ira, Dimitri und Miguel. |
| 74 (Perko → Raul) | Fakt „Perko lebt“. |
| 57 bis 64 | Werte pro Profil in `QArray.cc` (nur Kopfschuss-Spruch, Geschlechterfilter, Spruch zur Waffe, Spruch „mag nicht“): mit UB die Werte des Originals (`QARRAY.c`). |

Andere Stellen sind mit UB harmlos (sie brauchen JA2-Figuren wie Carmen oder Madlab, einen Sektor
wie Meduna oder einen alten Spielstand) oder schon abgeschaltet (Zwischenszenen, Ereignisse in
Arulco, Terroristen). Die Aktionen der Gesprächsskripte von JA2 (z. B. Slay aus dem Rollstuhl, der
Roboter bei Madlab) bleiben bis Etappe 5, die die Gespräche von UB bringt. Selbsttest:
`characters`.

Der Roboter von UB ist Profil 63 (`ROBOT_UB`), nicht 62. Die Regeln für den Roboter im C++-Code
hängen an 62 (`ROBOT`, mit UB John Kulba) und sind mit UB abgeschaltet. Wer sie für UB übernimmt,
muss sie auf 63 setzen.

## Selbsttests

- `profiles` prüft mit UB Namen und Arten aller Figuren der Tabelle, die Händler (Betty auf dem
  Platz von Devin, Raul auf dem von Perko), die kleinen Porträts von Gaston und Jerry und die
  fehlenden Umherzieh-Sektoren von Biggens und Profil 63. Ohne UB prüft er die JA2-Einträge für 57,
  58, 61 und 75, Devin und Perko als Händler und die Umherzieh-Sektoren von Devin und Hamous.
- `quietweek` verlangt mit UB genau die sieben UB-Figuren in der Welt, in den Sektoren aus
  `JA25PROF.DAT`: Manuel (60), Biggens (61), Betty (73), Raul (74), Morris (75), Jerry (76) und
  Rudy (77).
- `march` erwartet die Meldung „jemand im Sektor“ in I9 (Manuel) und J13 (Rudy). Betty, Raul und
  Biggens stehen in Städten, dort gibt es die Meldung nicht. Das Original meldet dasselbe.
