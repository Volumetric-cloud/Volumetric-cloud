# DF-03: het basisimage is vastgezet met een digest (@sha256:).
#
# Toets (catalog.csv): elke FROM eindigt op @sha256:<64 hex-tekens>. FROM scratch en
# FROM <eerdere stage> tellen niet mee.
package dockerfile

import rego.v1

# Namen van alle stages; hetzelfde als bij DF-02, maar hier apart zodat elke regel op zichzelf staat.
df03_stage_names := {lower(instruction.Value[2]) |
	some instruction in input
	instruction.Cmd == "from"
	count(instruction.Value) >= 3
	lower(instruction.Value[1]) == "as"
}

df03_pinned(image) if regex.match(`@sha256:[0-9a-f]{64}$`, image)

deny contains msg if {
	some i, instruction in input
	instruction.Cmd == "from"
	image := instruction.Value[0]
	lower(image) != "scratch"
	not lower(image) in df03_stage_names
	not df03_pinned(image)
	msg := sprintf("DF-03: basisimage %q is niet vastgezet met een digest %s", [image, dockerfile_plek(i)])
}
