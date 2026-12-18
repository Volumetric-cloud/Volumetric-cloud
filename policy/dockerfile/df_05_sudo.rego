# DF-05: geen sudo in een RUN-instructie.
#
# Toets (catalog.csv): geen RUN-instructie die het commando sudo aanroept.
#
# sudo telt alleen als commando: aan het begin, of na &&, ||, ;, | of (.
# Zo telt "apt-get install sudo" (een pakket dat sudo heet) niet mee.
package dockerfile

import rego.v1

df05_pattern := `(^|&&|[;|(])\s*sudo(\s|$)`

deny contains msg if {
	some i, instruction in input
	instruction.Cmd == "run"

	# Elke waarde apart, zodat ook de JSON-vorm ["sudo", "..."] en ["sh", "-c", "sudo ..."] werkt.
	some part in instruction.Value
	regex.match(df05_pattern, part)
	msg := sprintf("DF-05: RUN roept sudo aan %s", [dockerfile_plek(i)])
}
