# DF-08: HEALTHCHECK aanwezig (niet NONE).
#
# Toets (catalog.csv): er is een HEALTHCHECK-instructie en die is niet HEALTHCHECK NONE.
# Docker gebruikt de laatste HEALTHCHECK; is die NONE, dan staat de controle uit.
package dockerfile

import rego.v1

df08_positions := [i | some i, instruction in input; instruction.Cmd == "healthcheck"]

deny contains msg if {
	count(df08_positions) == 0
	msg := sprintf("DF-08: geen HEALTHCHECK %s", [dockerfile_plek_bestand])
}

deny contains msg if {
	last_position := max(df08_positions)
	upper(input[last_position].Value[0]) == "NONE"
	msg := sprintf("DF-08: HEALTHCHECK staat op NONE %s", [dockerfile_plek(last_position)])
}
