# Ivy — der Browser der Switch, wieder nutzbar

Auf neueren Systemen öffnet die Switch ihren eingebauten Browser nicht mehr und
zeigt „This feature is not available“, sobald sie Nintendos Server nicht
erreicht — etwa mit 90DNS, einem DNS‑Blocker, nach langer Zeit offline oder nach
einem Bann. Dieses Paket macht den Browser wieder nutzbar und bringt eine kleine
App mit, die ihn öffnet.

> **Experiment.** Beides baut sauber und ist in sich stimmig, aber **auf einer
> echten Switch noch nicht getestet** — ich habe keine Konsole hier, und
> Emulatoren haben keinen Browser. Bitte zuerst selbst ausprobieren, bevor du
> dich darauf verlässt.

Das Paket hat zwei Teile:

| Teil | Was es ist | Wohin |
| --- | --- | --- |
| **browser-unlock** | Ein Atmosphère‑Systemmodul, das die Sperre löst | `atmosphere/contents/00FF756E6C636BFF/` |
| **Ivy** | Eine Homebrew‑App, die den Browser öffnet | `switch/ivy.nro` |

## Warum die Switch den Browser sperrt

Die Web‑Applets fragen vor dem Öffnen den Dienst `ns:vm`, ob das System eine
Sicherheitslücke hat bzw. ob die „sichere Systemversion“ schon geprüft wurde:

- **1200 `NeedsUpdateVulnerability`** — ältere Applets (Switch‑1‑Art).
- **3100 `GetSafeSystemVersionCheckInfo`** — die ab System 22 neu gebauten
  Applets `systemWeb` / `openWeb`.

Beide Antworten hängen an einer Online‑Prüfung gegen `bvc-hac-*.cdn.nintendo.net`.
Kommt die nicht durch (gesperrte Server, lange offline, Bann), bleibt der Status
offen und das Applet startet gar nicht erst.

## Was browser-unlock macht

Ein winziges Systemmodul fängt `ns:vm` **nur für die Web‑Applets** ab und
beantwortet genau diese zwei Fragen lokal:

- `NeedsUpdateVulnerability` → 0 (kein Update nötig),
- `GetSafeSystemVersionCheckInfo` → Status 3 („geprüft, alles aktuell“).

Jeder andere `ns:vm`‑Aufruf geht unverändert an das echte `ns`, und andere
Programme werden nie angefasst. Atmosphère selbst macht das für `ns:am`/`ns:web`
schon (damit Homebrew‑Browser starten), nur `ns:vm` fehlte — genau diese Lücke
füllt das Modul.

## Einbauen

1. Den **Inhalt** von `out/` auf die Wurzel der SD‑Karte kopieren (zusammenführen,
   nichts überschreiben außer gleichnamige Dateien):
   - `atmosphere/contents/00FF756E6C636BFF/` (das Modul, startet beim Booten)
   - `switch/ivy.nro` (die App)
2. Switch **neu starten** (das Modul wird beim Booten geladen).

## Benutzen

1. Ein Spiel starten und dabei **R gedrückt halten**, damit das Homebrew‑Menü
   genug Speicher bekommt (aus dem Album fehlt dem Browser der Speicher).
2. **Ivy** öffnen.
   - **A** öffnet die Startseite,
   - **Y** fragt nach einer Adresse,
   - **X** ändert die Startseite,
   - **+** beendet.

Mit dem Modul funktionieren auch andere Wege wieder: ein anderer Browser‑Starter
oder der Trick über eine DNS‑Anmeldeseite.

## Was zu erwarten ist

- Zielsystem sind die **neueren Versionen (22 / 23)**. Auf älteren Systemen
  schadet das Modul nicht, dort wird der 3100‑Weg gar nicht benutzt.
- Hältst du Atmosphère aktuell. Auf System 23 braucht der Browser **1.12.1 oder
  neuer**, sonst geht ihm der Speicher aus.
- Das Modul hebt die Sperre des Applets auf. Ist die Konsole **gebannt**, kann
  die Website selbst (Anmeldung, einzelne Dienste) trotzdem eingeschränkt sein —
  das entscheidet die jeweilige Seite, nicht die Switch.
- Es wird **keine** Nintendo‑Prüfung „ausgetrickst“, um online zu gehen oder
  Updates zu umgehen; das Modul beantwortet nur die lokale Applet‑Frage.
- Emulatoren haben keinen Browser. Ivy sagt das dort.

## Selbst bauen

Gebraucht wird devkitPro (devkitA64) und — weil Atmosphère 1.12.3 neuer ist als
das letzte libnx‑Release — **libnx aus dem git‑master** sowie die
**libstratosphere** aus Atmosphère 1.12.3.

```sh
# 1) libnx master bauen und installieren
git clone https://github.com/switchbrew/libnx
make -C libnx -j4 install

# 2) libstratosphere aus Atmosphère 1.12.3 bauen
git clone --branch 1.12.3 https://github.com/Atmosphere-NX/Atmosphere
make -C Atmosphere/libraries/libstratosphere nx_release -j4

# 3) Launcher (plain libnx)
make -C launcher            # -> launcher/ivy.nro

# 4) Systemmodul (gegen die gebaute libstratosphere)
#    Projekt neben Atmosphere/stratosphere/ legen oder ATMOSPHERE_LIBRARIES_DIR setzen,
#    dann:
make -C unlock nx_release   # -> unlock/out/.../browser-unlock.nso
#    daraus exefs.nsp packen:
#    npdmtool unlock/browser-unlock.json main.npdm
#    cp browser-unlock.nso exefs/main; cp main.npdm exefs/main.npdm
#    build_pfs0 exefs exefs.nsp
```

## Aufbau

```
launcher/            Ivy, die App, die den Browser öffnet (libnx, C)
  source/main.c
unlock/              das Systemmodul (libstratosphere, C++)
  source/unlock_main.cpp          Start und ns:vm-Server
  source/nsvm_mitm_service.*      die zwei beantworteten Befehle
  browser-unlock.json             die NPDM/Meta (Programm-ID 00FF756E6C636BFF)
out/                 fertige Dateien in SD-Karten-Form
```

## Dank und Lizenz

Baut auf der Arbeit von [switchbrew](https://switchbrew.org/wiki/Internet_Browser)
(Doku zu den Web‑Applets und `ns:vm`), [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere)
(libstratosphere, das `ns:am`/`ns:web`‑Vorbild) und
[p‑sam/switch‑sys‑tweak](https://github.com/p-sam/switch-sys-tweak)
(der `ns:vm`‑Ansatz). Lizenz: **GPL‑2.0** (wie libstratosphere).

Ivy ist ein Fan‑Projekt und steht in keiner Verbindung zu Nintendo.
