# Kartendaten der Hauptquest

Stand: 20. Dezember 2026. Ergebnis des Selbsttests `mapsurvey` (Etappe 3a, Aufgabe 1, erweitert in
Etappe 3b, Aufgabe 1, Korrekturen aus Etappe 3c) mit den Karten von UB. Er lädt J13, J13-1,
I13-1, J14-1, K14-1, K15, K15-1, K15-2, L15-2 und L15-3 je einmal und gibt aus, was die
Hauptquest braucht:

```sh
tools/selftest.sh $BUILD $JA2 $UB mapsurvey
```

Feld heißt Feldnummer (gridno) der Karte. „Aktion“ ist der Wert eines Aktionsgegenstands
(`ACTION_ITEM`, Gegenstand 234). Die Werte 25 bis 29 gibt es nur in UB; JA2 endet bei 24. Seit
Etappe 3b kennt der Fork sie (`Action_Items.h`), sie tun aber außer 28 (Schalter der Tür, Etappe
3b) und 29 in L15-3 (Raketen, Etappe 3c) noch nichts:

| Aktion | Name im Original |
|---|---|
| 25 | `ACTION_ITEM_BIGGENS_BOMBS` (Etappe 4) |
| 26 | `ACTION_ITEM_BIGGENS_WARNING` (Etappe 4) |
| 27 | `ACTION_ITEM_SEE_FORTIFIED_DOOR` |
| 28 | `ACTION_ITEM_OPEN_FORTIFED_DOOR` |
| 29 | `ACTION_ITEM_SEE_POWER_GEN_FAN` (in J13: Ventilator gesehen, in L15-3: Raketen starten) |

Ein Schalter (`SWITCH`, Gegenstand 233) löst alle Aktionsgegenstände mit Fernzünder und
derselben Frequenz aus.

## Der Weg

| Von | Nach | Wie | Ankunft |
|---|---|---|---|
| J13 | J14-1 | nur durch den Ventilator; die Karte hat keinen Ausgang, das Spiel legt ihn auf Feld 10979 an | Feld 19749 |
| J14-1 | K14-1 | Kartenrand (J14-1 Süden, Feld 18518) | Nordeingang von K14-1, Feld 5978 |
| K14-1 | K15-1 | Ausgang auf 12 Feldern zwischen 3941 und 4264, hinter dem Tunneltor | Feld 15388 |
| K15-1 | K15-2 | Ausgang auf den Feldern 10778, 10779, 10938, 10939 | Feld 10941 |
| K15-2 | L15-2 | Kartenrand (K15-2 Süden, Feld 19312) | Nordeingang von L15-2, Feld 8040 |
| L15-2 | L15-3 | Ausgang auf den Feldern 17366, 17367, 17526, 17527 | Feld 17850 |

Zurück führen: K15-1 → K15 (Felder 11112, 11272, Ankunft 7119), K15-2 → K15-1 (Felder 10779,
10939, Ankunft 10776), L15-3 → L15-2 (Felder 17846, 18006, Ankunft 17848). Von K15 an der
Oberfläche führt ein Ausgang nach K15-1 (Felder 6638, 6639, 6798, 6799, Ankunft 11114).

J13 selbst hat keinen einzigen Ausgang. J14-1 auch nicht: dort geht es nur über den Kartenrand
weiter.

## Fragen aus dem Plan

**Ausgänge K14-1 → K15-1 und zwischen den Ebenen des Komplexes:** siehe Tabelle oben. K14-1 hat
genau einen Ausgang (nach K15-1, Feld 15388). Zwischen K15-1 und K15-2 und zwischen L15-2 und
L15-3 gibt es Ausgänge in beide Richtungen; K15-2 und L15-2 sind über den Kartenrand verbunden.

**Schalter der verstärkten Tür (Aktion 28):** Er liegt nicht im Komplex, sondern an der
Oberfläche in K15: Schalter auf Feld 12439, Frequenz 60, Aktion 28 auf Feld 12280 mit derselben
Frequenz. In K15-1 liegt Aktion 27 (Tür gesehen) auf 12 Feldern von 12213 bis 12224.

**Verstärkte Tür 11419 in K15-1:** Auf Feld 11419 steht eine Tür, aber ohne Eintrag in der
Türtabelle, also ohne Schloss. Genauer siehe „Fragen aus Etappe 3b“: Es ist ein Garagentor, das
sich nicht von Hand öffnen lässt. Verschlossen sind in K15-1 nur die Türen 11118 und 15438
(Schloss 46, Falle 2, Stufe 8); die Schalter der Frequenzen 51 und 52 schalten ihr Schloss um
(Aktion 20).

**Aktion 29 in L15-3:** auf Feld 15071, Frequenz 52, Fernzünder. Der Schalter dazu liegt auf Feld
15231 mit Frequenz 52. Dieselbe Frequenz öffnet die Türen 14267 und 15707 (Schloss 57, die
Aufzugtüren) und die Felder 14744 und 14904.

**Morris (Profil 75) in L15-3:** Er ist per Profil platziert, auf Feld 14752, Team 4
(Zivilisten). Die Platzierung trägt Spectra-Helm, -Weste und -Hose, ein Raketengewehr und drei
Raketenmagazine, aber keinen Schlüssel und nicht Gegenstand 336. Ein Soldat mit Profil bekommt
im Spiel das Inventar des Profils, nicht das der Platzierung. **Korrektur (Etappe 3c):** Früher
stand hier, das Profil 75 habe im Fork kein Inventar. Das stimmt nicht: Der Test `mapsurvey` lädt
die Karten ohne Spiel und damit ohne Profile. Im Fork ist Profil 75 Deidranna, und im echten Spiel
trägt Morris deren Ausrüstung aus `PROF.DAT`, die dieselbe ist wie die der Platzierung (Gegenstände
181, 168, 174, 55, 113, 111, 112), dazu seit Etappe 3c die Notiz (336). Im Original trägt er die
Notiz aus seinem Profil in `JA25PROF.DAT`; das liest das Spiel erst ab Etappe 4, bis dahin gibt
sie ihm das Spiel.

**Feld 12068 in L15-3:** Kein Raketenschalter. Dort liegen eine Tür und ein Druckschalter mit
Frequenz 56. Diese Frequenz schaltet mit Aktion 22 die 16 Druckminen (Aktion 3, Sprengstoff 141)
auf den Feldern 12207 bis 12702 im Gang scharf oder unscharf. Das Original macht den Schalter
einmalig: Nach dem ersten Auslösen ist er entschärft (`Explosion Control.c:3194-3199`). Etappe 3c
übernimmt das. Die Schalter 11724 (Frequenz 55) und 13960 (Frequenz 124) schalten dieselben Minen
um. Der Raketenschalter ist der Druckschalter auf 15231 (Frequenz 52), siehe oben.

**J13-1 und I13-1:** Sie gehören nicht zum Weg in den Tunnel. I13-1 hat einen Ausgang nach I13
(Feld 12897, Ankunft 12582) und am Südrand Anschluss an J13-1 (Feld 15019). J13-1 hat einen
Ausgang nach J13 (Feld 9505, Ankunft 10134, also ins Kraftwerk) und den Nordeingang 3429. Damit
ist I13 → I13-1 → J13-1 → J13 ein Weg ins Kraftwerk, nicht aus ihm heraus. Außerdem führt von
K15 ein Ausgang nach J13-1 (Felder 9654, 9655, 9814, 9815, Ankunft 9667), obwohl K15 nicht neben
J13 liegt.

**Ventilator:** Auf Feld 10980 in J13 liegt `FIFTHOSTRUCT` mit Untertyp 1, sonst keine Struktur
dieses Typs in den zehn Karten. Aktion 29 (Ventilator gesehen) liegt in J13 auf 113 Feldern
zwischen 8732 und 13537.

## Fragen aus Etappe 3b

**Lässt sich die verstärkte Tür 11419 von Hand öffnen?** Nein. Sie ist ein Garagentor
(`STRUCTURE_GARAGEDOOR`) über zwei Felder: Die Basis steht auf 11419, das zweite Feld ist 11418.
Ihr fehlt `STRUCTURE_OPENABLE`, die Felder sind keine Interaktionsfelder; ein Söldner bekommt dort
also keinen Mauszeiger zum Öffnen. Sie hat eine offene Variante (Partner +4): Tauscht man die Struktur gegen den Partner, wie
es das Spiel beim Öffnen tut, ist sie offen (`STRUCTURE_OPEN`). Öffnen kann sie also nur das
Spiel, im Original der Schalter in K15 (Aktion 28) über `ModifyDoorStatus`. Ob ein Söldner sie
aufsprengen kann, prüft der Test nicht.

**Türen 13378 und 13379 in K15:** dasselbe, ein Garagentor ohne Schloss und ohne
`STRUCTURE_OPENABLE`, Basis auf 13379, Partner +4, auf beiden Feldern zusätzlich ein Dach.

**Felder in K15-1, K15-2 und L15-2:** Auf allen gefragten Feldern kann jemand stehen (geprüft wie
`UB::AttackGridNo()`, sichtbares Feld und `IsLocationSittableExcludingPeople`):

| Sektor | Felder | Wofür im Original |
|---|---|---|
| K15-1 | 11443, 11739 | Angriffsfelder der strategischen KI |
| K15-1 | 15705, 15712, 15233, 15706, 15713, 15234 | Plätze nahe der Ankunft aus K14-1 (15388), auf die Gegner nach Lärm am Tunneltor gesetzt werden |
| K15-2 | 19312 | Angriffsfeld, zugleich der Südeingang |
| L15-2 | 17522 | Angriffsfeld |

**Gegner-Platzierungen auf 13959, 13983, 12543 in K15-1:** Auf allen drei Feldern beginnt eine
detaillierte Platzierung des Gegnerteams (Team 1, Klasse Armee, Befehl `ONGUARD`); nur die auf
13983 ist eine Vorrang-Platzierung. Die Karte hat 32 Gegner-Platzierungen. Ob auf 13959 und 12543
im Spiel ein Gegner steht, hängt also davon ab, wie viele Gegner der Sektor hat.

**Kartenmitte:** K15-2 14961 (Südeingang 19312), L15-2 11579 (Nordeingang 8040), K15-1 13017.

**Ausgänge zwischen den Ebenen:** wie in der Tabelle „Der Weg“; der Test fand keine weiteren.

## Weitere Funde

- **Tunneltor:** Tür 4742 in K14-1, verschlossen, Schloss 45. Einen Schlüssel dafür trägt niemand.
- **J13:** 63 Sprengfallen mit Druckzünder (Aktion 3, Sprengstoff 141) zwischen 8366 und 16755.
  Tür 10622 mit Schloss 44; den Schlüssel 44 trägt der Gegner auf Feld 10783, und ein Schalter auf
  10136 (Frequenz 51) schaltet ihr Schloss um. Profil 77 (Rudy im Original) steht auf Feld
  18320, Team 4.
- **Schlüssel:** Alle Schlüssel sind Gegenstand 275 mit Schlüsselnummer. Gegner tragen 44 (J13),
  49 und 50 (L15-2), 52 und 53 (L15-3). Einen Schlüssel 32 gibt es in keiner der Karten, und er
  wird nicht gebraucht: Das Original macht nur dann einen Schlüssel mit der Nummer 32 daraus, wenn
  Morris' Profil einen Schlüssel trägt, und das tut es nicht. In L15-3 gibt es auch kein Schloss 32.
- **Unbekannte Gegenstände:** Munition 116, 118 und 120 kennt `items.json` nicht; der Lader
  verwirft sie. Fundorte: J13 Feld 9502, K15 Felder 11116 und 11276, K15-2 Feld 19630, L15-2 Feld
  17183, L15-3 Feld 13867 (zweimal). Alle liegen nur mit 70 bis 80 Prozent Wahrscheinlichkeit da.
- **L15-3** hat viele Schalter (Frequenzen 51 bis 60 und 124 bis 127), die Türen öffnen, Alarme
  auslösen und Sprengsätze zünden; für die Hauptquest zählt davon nur Frequenz 52.
- **Eingänge:** K14-1 Nord 5978, J14-1 Süd 18518, K15-2 Süd 19312, L15-2 Nord 8040. K15-1 und
  L15-3 haben nur einen Mittelpunkt (13017 und 11453).

## Abweichungen von den Erwartungen aus dem Original

| Erwartung | Befund |
|---|---|
| Ventilator `FIFTHOSTRUCT` Untertyp 1 auf 10980 in J13 | stimmt |
| Ventilatorfelder 10978–10980, 10818–10820, 10658–10660 | die Struktur steht auf 10980; ob sie die acht Nachbarfelder mit belegt, prüft der Test nicht (das Original braucht die Felder nur für Explosionen) |
| Ausgang 10979 nach J14-1, Feld 19749 | nicht in der Karte, wie erwartet: das Spiel legt ihn an |
| Tunneltor 4742 in K14-1 | stimmt, Tür mit Schloss 45 |
| verstärkte Tür 11419 in K15-1, Aktion 28 irgendwo | Garagentor ohne Schloss, nicht von Hand zu öffnen; Aktion 28 liegt in K15 an der Oberfläche, nicht in K15-1 |
| Morris (Profil 75) in L15-3 mit Schlüssel 32 und vielleicht Gegenstand 336 | per Profil platziert, ohne Schlüssel und ohne 336. Im echten Spiel trägt er die Ausrüstung von Profil 75 (im Fork Deidranna) und seit Etappe 3c die Notiz; Schlüssel 32 wird nicht gebraucht (Korrektur aus Etappe 3c) |
| Schalter auf 15231 in L15-3 mit Aktion 29 | stimmt: Schalter 15231, Frequenz 52, Aktion 29 auf Feld 15071 |
| Suchfelder 19749 (J14-1) und 5978 (K14-1) | 5978 ist der Nordeingang von K14-1; 19749 ist kein Eingang von J14-1, nur das Ziel des Ventilatorausgangs |
| Felder 15705, 15712, 15233 in K15-1 | keine Ausgänge und Eingänge; die Ankunft aus K14-1 ist Feld 15388. Im Original sind es Plätze, auf die Gegner beim Betreten gesetzt werden; man kann auf ihnen stehen |
