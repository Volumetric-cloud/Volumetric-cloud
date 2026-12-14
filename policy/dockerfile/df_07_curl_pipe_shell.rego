# DF-07: geen download die direct naar de shell wordt doorgegeven.
#
# Toets (catalog.csv): geen RUN-instructie waarin de uitvoer van curl of wget via een pipe naar
# het programma sh of bash gaat (een pipe naar bijvoorbeeld sha256sum telt niet).
package dockerfile

import rego.v1

# Het patroon, van links naar rechts:
#   \b(curl|wget)\b         het woord curl of wget
#   [^|;&]*                 de rest van dat commando, tot de eerste pipe; stopt bij && of ;
#                           zodat een pipe van een later commando (echo ... | sh) niet telt
#   \|\s*                   de pipe
#   (sudo\s+(-\S+\s+)*)?    eventueel sudo, met opties als -E
#   (\S*/)?                 eventueel een pad, zoals /bin/
#   (ba)?sh\b               sh of bash als heel woord (sha256sum telt dus niet)
df07_pattern := `\b(curl|wget)\b[^|;&]*\|\s*(sudo\s+(-\S+\s+)*)?(\S*/)?(ba)?sh\b`

deny contains msg if {
	some i, instruction in input
	instruction.Cmd == "run"

	# concat werkt voor RUN curl ... | sh en voor de JSON-vorm RUN ["sh", "-c", "curl ... | sh"].
	command := concat(" ", instruction.Value)
	regex.match(df07_pattern, command)
	msg := sprintf("DF-07: RUN stuurt een download van curl of wget direct naar de shell %s", [dockerfile_plek(i)])
}
