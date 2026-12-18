# Security-policies (poort)

Deze map bevat 24 security-regels voor Dockerfiles, compose-bestanden en GitHub-workflows, geschreven in Rego en
uitgevoerd met [Conftest](https://www.conftest.dev). De workflow `.github/workflows/policy-gate.yml` draait ze bij elke
pull request en push naar `dev` en `main`:

1. **Policy-tests** (`conftest verify`): de tests van de regels zelf (`*_test.rego`).
2. **Policy-controle** (`conftest test`): alle bestanden met de naam `Dockerfile`, `Dockerfile.*`, `*.dockerfile`,
   `compose.yml`, `compose.yaml`, `docker-compose.y*ml`, `*.compose.y*ml` en `.github/workflows/*.y*ml`.

Is een van beide rood, dan is de check rood. De regels komen uit het individuele Experiment 2 van Mahmud (Policy-as-Code
met OPA) en zijn bevroren op tag `policies-v1`.

## Een melding lezen

Elke melding begint met het regel-ID en eindigt met de plek, bijvoorbeeld:

```
FAIL - compose.yml - compose - DC-07: poort 5432:5432 van service "postgres" is niet gebonden aan 127.0.0.1 [plek: services.postgres.ports[0]]
```

## Lokaal draaien

Installeer Conftest 0.71.1 en draai vanuit de root van de repo:

```
conftest verify --policy policy/compose
conftest test --policy policy/compose --namespace compose compose.yml
conftest test --policy policy/workflow --namespace workflow .github/workflows/*.yml
conftest test --parser dockerfile --policy policy/dockerfile --namespace dockerfile <pad>/Dockerfile
```

## Een uitzondering (waiver)

Kan een service een regel echt niet volgen, zet dan een label op die service met de reden als waarde. Dit kan alleen in
compose-bestanden:

```yaml
    labels:
      policy.waive.DC-09: "De officiële postgres-image start als root en wisselt zelf naar de gebruiker postgres."
```

Een waiver zonder reden telt niet. Elke waiver verschijnt als `WARN` in de uitvoer, zodat hij zichtbaar blijft in elke
review. Pas de regels zelf niet aan om een melding weg te krijgen; bespreek het eerst met het team.

## De regels

Kernregels zijn de belangrijkste; uitbreidingsregels zijn strenger. Beide laten de check rood worden.

| ID | Regel | Laag |
|---|---|---|
| DF-01 | De Dockerfile heeft een USER-instructie en de laatste is niet root | kern |
| DF-02 | Het basisimage heeft een tag die niet latest is (los van een eventuele digest) | kern |
| DF-03 | Het basisimage is vastgezet met een digest (@sha256:) | uitbreiding |
| DF-04 | COPY in plaats van ADD, behalve voor archieven | uitbreiding |
| DF-05 | Geen sudo in een RUN-instructie | uitbreiding |
| DF-06 | Geen geheimen in ENV of ARG (naamheuristiek) | kern |
| DF-07 | Geen download die direct naar de shell wordt doorgegeven | kern |
| DF-08 | HEALTHCHECK aanwezig (niet NONE) | uitbreiding |
| DC-01 | Geen mount van /var/run/docker.sock | kern |
| DC-02 | Geen privileged: true | kern |
| DC-03 | cap_drop bevat ALL en cap_add bevat geen SYS_ADMIN | kern |
| DC-04 | security_opt bevat no-new-privileges:true | kern |
| DC-05 | read_only: true | uitbreiding |
| DC-06 | Geheugen- en cpu-limiet ingesteld | uitbreiding |
| DC-07 | Gepubliceerde poorten zijn gebonden aan 127.0.0.1 | kern |
| DC-08 | Geen network_mode: host | kern |
| DC-09 | user is gezet en is niet root of 0 | kern |
| DC-10 | Het image van een service heeft een tag die niet latest is | kern |
| DC-11 | security_opt bevat geen seccomp=unconfined of apparmor=unconfined | kern |
| DC-12 | Geen geheimen in environment (naamheuristiek; een verwijzing als ${NAAM} telt niet) | kern |
| GW-01 | Elke action buiten de eigen repository (ook actions/*) is vastgezet op een volledige commit-SHA | kern |
| GW-02 | permissions staat expliciet op workflowniveau en is niet write-all | kern |
| GW-03 | Geen onvertrouwde github.event-waarden of head_ref rechtstreeks in een run-stap | kern |
| GW-04 | Geen pull_request_target samen met een checkout van de pull-request-code | kern |
