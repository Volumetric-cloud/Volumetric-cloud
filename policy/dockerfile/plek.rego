# Hulpregel voor alle Dockerfile-policies: de plek van een overtreding in het bericht.
#
# Conftest geeft bij een Dockerfile geen regelnummers mee. Daarom eindigt elk bericht met een
# vaste plek:
#   [plek: bestand]   iets ontbreekt in het hele bestand (regelnummer 0 in de checklist)
#   [plek: USER #2]   de tweede USER-instructie, commentaar telt niet mee
# In fase 4 zet een script deze plek om naar een regelnummer. De plek maakt ook elk bericht
# uniek, zodat twee gelijke overtredingen op verschillende plekken twee meldingen blijven.
package dockerfile

import rego.v1

dockerfile_plek_bestand := "[plek: bestand]"

# Alle soorten instructies in deze Dockerfile, bijvoorbeeld {"from", "user", "run"}.
dockerfile_soorten := {instruction.Cmd | some instruction in input}

# Per soort de posities in de Dockerfile, bijvoorbeeld {"user": [3, 7], "from": [0]}.
dockerfile_posities_per_soort := {kind: positions |
	some kind in dockerfile_soorten
	positions := [i | some i, instruction in input; instruction.Cmd == kind]
}

# De plek van instructie input[i]: de soort en de hoeveelste van die soort het is.
dockerfile_plek(i) := sprintf("[plek: %s #%d]", [upper(kind), n + 1]) if {
	kind := input[i].Cmd
	some n, position in dockerfile_posities_per_soort[kind]
	position == i
}
