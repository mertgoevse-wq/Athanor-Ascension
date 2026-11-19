# Google AI Pro & Media Generation Guide — Athanor Ascension: Labcraft

Dieses Dokument erklärt die Integration deines **Google AI Pro Abonnements** in Athanor Ascension: Labcraft zur Generierung von 3D-Assets, Charakteren, Texturen und cinematischen Cutscenes.

---

## 1. Übersicht & Architektur

Dein System verfügt über drei direkte Integrationspfade:

1. **Antigravity CLI (`agy`)**: Lokale Ausführung von Google AI Pro Modellen (`gemini-4-neon`, `gemini-4-argon`, `gemini-3.8-flash`, `claude-opus-5-5`, `claude-sonnet-5-5`) über deinen Google-Account.
2. **Claude Media Bridge / Google Services Hub**: Liefert OAuth-Token (`~/.config/claude-media-bridge/credentials.json`) für API-gestützte Aufrufe.
3. **Automatisierte Asset-Manifeste**: `tools/google_ai_pro/google_services_bridge.py` erzeugt schlüsselfertige Prompts für **Imagen 3** (High-Res Texturen, PBR-Referenzen, Orthographische Charakter-Sheets) und **Google Veo** (Cinematics, 4K 60fps Labor-Trailer, Reaktor-Spitzen).

---

## 2. Automatische Prompt- & Manifest-Generierung

Führe die Bridge aus, um das Asset-Manifest zu aktualisieren:

```bash
python tools/google_ai_pro/google_services_bridge.py
```

Das Manifest wird abgelegt unter: `assets/ai_prompts_manifest.json`.

---

## 3. Step-by-Step Anleitung: Manuelle Generierung & Asset-Einbindung

Falls du Assets manuell im Google AI Studio, ImageFX oder VideoFX generieren möchtest:

### Schritt 1: ImageFX / Imagen 3 aufrufen
1. Öffne im Browser [Google Labs ImageFX](https://aitestkitchen.withgoogle.com/tools/image-fx) oder das [Google AI Studio](https://aistudio.google.com/) mit deinem Google AI Pro Konto.
2. Kopiere die vorgefertigten Prompts aus `assets/ai_prompts_manifest.json`:
   - **Vitreous Carrier**: Orthographisches Glas- & Bronze-Packtier mit leuchtenden Chemikalien.
   - **Cryo-Nixie**: Endothermer Flüssigstickstoff-Begleiter für Reaktionskühlung.
   - **Pyrosol Salamander**: Basalt- & Schmelztiegel-Wesen für pyrolytische Synthesen.
   - **Master Alchemist**: PBR-Hauptcharakter mit Handschuhen, Spektroskopie-Brille und Atemschutzmaske.
3. Lade die generierten Bilder in voller Auflösung herunter (`.png` oder `.webp`).

### Schritt 2: VideoFX / Google Veo aufrufen (Cinematische Szenen)
1. Öffne Google VideoFX oder Google AI Studio (Veo-Bereich).
2. Nutze die `veo_cinematic_prompt` Vorlagen:
   - *Labor-Atmosphäre*: 4K Kameraflug an Schlenk-Lines und Fraktionierkolonnen vorbei.
   - *Reaktor-Runaway*: Thermisches Durchgehen bei 900 K, das von einer Cryo-Nixie schockgefrostet wird.
3. Exportiere das Video als `.mp4` (1080p oder 4K, 60fps).

### Schritt 3: In Unreal Engine 5.4 einbinden
1. **Texturen & Charakter-Konzepte**:
   - Kopiere die `.png` Dateien in das Projektverzeichnis:
     `assets/art/characters/` bzw. `assets/art/environment/`.
   - In UE5: Ziehe die Dateien per Drag & Drop in den Content Browser (`/Game/Textures/`).
   - Stelle die Texture Group auf `World` oder `Character` und sRGB ein.
2. **Cinematische Videos (Google Veo)**:
   - Kopiere die `.mp4` Dateien nach:
     `Content/Movies/` (z. B. `Content/Movies/Intro_Veo_4K.mp4`).
   - Erstelle im Content Browser eine `Media Player`-Asset mit angehängter `Media Texture`.
   - Binde die Media Texture an ein UI-Widget (`UMG`) oder ein In-Game-Monitor-Material an.

---

## 4. Nutzung über Antigravity CLI (`agy`)

Du kannst Aufgaben auch direkt über die installierte Antigravity CLI an Google AI Pro delegieren:

```bash
# Modelliste anzeigen
agy models

# Headless Abfrage mit Gemini 4 Neon
agy --model gemini-4-neon-high "Optimiere die thermodynamische Reaktionsgleichung für die Spagyrische Synthese"
```

Oder das Wrapper-Skript `cc-gemini`:
```bash
cc-gemini list
```
