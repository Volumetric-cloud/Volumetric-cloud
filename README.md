# Volumetric Cloud

Volumetric Cloud is een systeem voor het opnemen, verwerken en visualiseren van volumetrische data met behulp van Orbbec Femto Bolt-camera's.

Het project bestaat uit:

- Kalibratiesoftware voor het bepalen van cameraposities en -oriëntaties.
- Een Windows C++ NUC-service voor het opnemen en streamen van cameradata.
- Een controller met backend en frontend voor live previews en triangulatie.
- Een platform met onderdelen voor het beheren van musea, gebruikers en opnames.
- Visualisatiemogelijkheden via Blender en Unity.

## Repositorystructuur

| Bestand of map | Beschrijving |
|---|---|
| `calibration/` | Python-kalibratiepipeline voor 1 tot 6 Femto Bolt-camera's. |
| `nuc/` | Windows x64 C++-service (FemtoBoltNuc) voor capture en streaming. |
| `controller/` | FastAPI-backend en Next.js-frontend voor camerabediening en triangulatie. |
| `platform/` | Backend en frontend met onderdelen voor musea, gebruikers en opnames. |
| `unity/` | Unity-project voor het valideren van 3D-data. |
| `NokiaVolCap/` | Volumetrische videoplayer op basis van Nokia VolStream. |
| `scripts/` | Installatiescripts voor Windows, macOS en Linux. |
| `.github/` | GitHub-workflows en issue-templates. |
| `.env.example` | Voorbeeldconfiguratie voor omgevingsvariabelen. |
| `compose.yml` | Docker Compose-configuratie voor aanvullende infrastructuur. |
| `start-dev.ps1` | PowerShell-script voor het starten van de controller. |

De map `calib_out/` wordt standaard gebruikt voor kalibratie- en captureresultaten.

## Installatie

### Benodigdheden

Afhankelijk van het gebruikte systeemonderdeel is de volgende software nodig:

- Git
- Python 3.13
- Node.js 20+
- CMake 3.24+
- Visual Studio 2022 Build Tools
- Orbbec SDK v2
- GStreamer 1.0 MSVC x64 (runtime en development files)
- Docker en Docker Compose voor aanvullende infrastructuur

Voor fysieke opnames zijn Orbbec Femto Bolt-camera's nodig.

### Repository clonen

```bash
git clone https://github.com/Volumetric-cloud/Volumetric-cloud.git
cd Volumetric-cloud
```

### Installatiescripts

De installatiescripts controleren de benodigde software en installeren Python- en Node.js-dependencies voor de kalibratie en controller.

**Windows**

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\setup-windows.ps1
```

**macOS**

```bash
./scripts/setup-macos.sh
```

**Linux**

```bash
./scripts/setup-linux.sh
```

Het installatiescript kan opnieuw worden uitgevoerd. Indien nodig wordt een Python virtual environment (`.venv`) aangemaakt in de hoofdmap van de repository.

Sommige externe dependencies moeten mogelijk handmatig worden geïnstalleerd. De NUC-service is specifiek ontwikkeld voor Windows x64.

## Quick start

### Gebruikelijke workflow

1. Bouw en start de NUC-service (FemtoBoltNuc).
2. Start de backend en frontend van de controller.
3. Valideer de resultaten in Blender of Unity.

### Controller automatisch starten

Voer vanuit de hoofdmap van de repository het volgende commando uit:

```powershell
.\start-dev.ps1
```

Hiermee worden de backend en frontend van de controller gestart. Het dashboard wordt automatisch geopend op http://localhost:3000.

### Controller-backend afzonderlijk starten

Voer vanuit de hoofdmap van de repository het volgende uit:

```powershell
cd controller/backend
..\..\.venv\Scripts\python.exe -m app.main
```

### Controller-frontend afzonderlijk starten

Voer vanuit de hoofdmap van de repository het volgende uit:

```powershell
cd controller/frontend
npm run dev
```

### Kalibratie uitvoeren

Voer vanuit de hoofdmap van de repository het volgende uit:

```powershell
.\.venv\Scripts\python.exe -m calibration.main --config calibration/calibration_config.json
```

### NUC-service bouwen en starten

Configureer het CMake-project:

```powershell
cmake -S nuc -B nuc/build-vs -G "Visual Studio 17 2022" -A x64 `
  -DNUC_REQUIRE_ORBBEC=ON `
  -DNUC_REQUIRE_GSTREAMER=ON `
  -DNUC_FETCH_DEPS=ON `
  -DOrbbecSDK_DIR="C:\Program Files\OrbbecSDK 2.7.6\lib" `
  -DGSTREAMER_ROOT_DIR="C:\gstreamer\1.0\msvc_x86_64"
```

Pas indien nodig de installatiepaden van Orbbec SDK en GStreamer aan.

Bouw de NUC-service:

```powershell
cmake --build nuc/build-vs --config Release --target FemtoBoltNuc
```

Start de NUC-service:

```powershell
nuc\build-vs\Release\FemtoBoltNuc.exe --config nuc\config\example.json
```

## Systeemonderdelen

### Kalibratie (Python)

- Startpunt: `calibration/main.py`.
- Standaard output: `calib_out/final_calibration.json`.
- Ondersteunt 1 tot 6 Femto Bolt-camera's.
- Ondersteunt een mockmodus voor het testen zonder fysieke camera's.

Zie de [kalibratiedocumentatie](calibration/README_calibration.md) voor beschikbare CLI-parameters en het configuratieformaat.

### Controller (backend en frontend)

**Backend**

- FastAPI-service voor cameradetectie, previewstreams en triangulatie.
- Leest standaard `calib_out/final_calibration.json`.
- Startpunt: `controller/backend/app/main.py`.

**Frontend**

- Next.js 16-dashboard voor livestreams en het selecteren van punten.
- Startpunt: `controller/frontend`.

Zie de [controllerdocumentatie](controller/README_controller.md) voor API-endpoints en omgevingsvariabelen.

### NUC-service (C++)

- Windows x64-service voor capture en streaming met Femto Bolt-camera's.
- REST- en WebSocket-endpoints voor previews, dieptedata en camerabediening.
- Maakt gebruik van Orbbec SDK v2 en GStreamer.

Zie de [NUC-documentatie](nuc/README_nuc.md) voor build- en runtimevereisten.

### Platform

Het platform bestaat uit een afzonderlijke backend en frontend met onderdelen voor:

- Musea.
- Gebruikers.
- Opnames.

De backend bevat API-endpoints, databasemodellen en services voor deze onderdelen. De frontend bevat onder andere pagina's en componenten voor musea, gebruikers en opnames.

Zie de [platform-frontenddocumentatie](platform/frontend/README.md) voor aanvullende informatie over de frontend.

### Blender en Unity

Blender en Unity worden gebruikt voor het visueel controleren van capture- en kalibratieresultaten, waaronder de uitlijning en schaal van gegenereerde 3D-data.

- Een Blender-scène wordt niet meegeleverd. Stel `BLENDER_UPDATE_COMMAND` in om een eigen Blender-scène te gebruiken.
- De map `unity/` bevat een Unity-project voor het valideren van capture- en kalibratieresultaten.

## Aanvullende infrastructuur

De repository bevat een Docker Compose-configuratie voor:

| Service | Doel |
|---|---|
| PostgreSQL | Database. |
| pgAdmin | Beheer van de PostgreSQL-database. |
| Falco | Monitoring van runtime-securitygebeurtenissen. |

### Configuratie

Maak een lokaal `.env`-bestand aan op basis van `.env.example`:

```powershell
Copy-Item .env.example .env
```

Vervang de voorbeeldwaarden door eigen wachtwoorden:

```dotenv
POSTGRES_PASSWORD=change-me
PGADMIN_PASSWORD=change-me
```

De voorbeeldwaarden zijn niet bedoeld voor daadwerkelijk gebruik. Deel het lokale `.env`-bestand niet via Git.

Controleer de Docker Compose-configuratie voordat de services worden gestart. Falco vereist verhoogde containerrechten en toegang tot onderdelen van het hostsysteem.

## Softwarekwaliteit en beveiliging

### Continuous Integration

De repository maakt gebruik van GitHub Actions. De CI-pipeline wordt uitgevoerd bij pushes en pull requests naar `main` en `dev`.

De pipeline voert de volgende controles uit:

1. Installeren van Python 3.13 en uv.
2. Controleren of het backend-lockbestand actueel is.
3. Installeren van backend-dependencies met hashcontrole.
4. Uitvoeren van beschikbare unittests.

De backend bevat unittests voor kalibratie, triangulatie, routehulpfuncties en volumetrische capture. Daarnaast is een test aanwezig die controleert of de CI-pipeline tests uitvoert.

De workflow is beschikbaar in [ci.yml](.github/workflows/ci.yml).

### Dependencybeheer

De directe Python-dependencies van de controller-backend worden vastgelegd in `requirements.in`. Het gegenereerde `requirements.txt` dient als lockbestand.

Het lockbestand bevat vastgezette dependencies en hashes om reproduceerbare dependency-installaties te ondersteunen.

Het lockbestand wordt gegenereerd met uv.

### Beveiliging

Binnen de repository worden verschillende maatregelen toegepast:

- Gevoelige configuratiewaarden worden via omgevingsvariabelen beheerd.
- De branches `main` en `dev` zijn beschermd.
- Wijzigingen worden gecontroleerd via pull requests en verplichte status checks.

## Ontwikkelafspraken

### Branchstrategie

| Branch | Doel |
|---|---|
| `main` | Stabiele versie van het project. |
| `dev` | Integratie van ontwikkelde functionaliteiten. |
| `feature/*` | Ontwikkeling van afzonderlijke functionaliteiten en verbeteringen. |

Ontwikkelwerkzaamheden worden uitgevoerd in afzonderlijke featurebranches. Wijzigingen worden via pull requests geïntegreerd.

Voor het mergen naar `main` en `dev` gelden de volgende voorwaarden:

- Minimaal één goedgekeurde review.
- Succesvolle uitvoering van verplichte status checks.
- De branch is bijgewerkt met de doelbranch.

### Projectbeheer

GitHub Issues en GitHub Projects worden gebruikt voor het beheren van ontwikkeltaken en het bewaken van de projectvoortgang.

Er zijn issue-templates beschikbaar voor user stories en documentatietaken.

## Documentatie

De [Volumetric Cloud Wiki](https://github.com/Volumetric-cloud/Volumetric-cloud/wiki) is ingericht als centrale locatie voor technische documentatie en projectoverdracht.

De Wiki bestaat uit de volgende onderdelen:

- Getting Started
- Architecture
- Development
- Quality and Operations
- Troubleshooting
- Handover

De inhoudelijke invulling van de Wiki is nog in ontwikkeling.

## Projectstatus

Volumetric Cloud is een onderwijsproject dat actief in ontwikkeling is.

De volgende onderdelen worden momenteel verder ontwikkeld en zijn nog niet geïntegreerd in de hoofdbranch:

- Volumetrische videoplayer op basis van Nokia VolStream.
- Security policy gate.

## Licentie

Voor de repository is momenteel geen overkoepelende licentie vastgelegd. Voor externe componenten kunnen afzonderlijke licentievoorwaarden gelden.