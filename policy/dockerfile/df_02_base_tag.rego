# DF-02: elke FROM heeft een tag die niet latest is. Alleen het tag-deel telt;
# een digest vervangt de tag niet. FROM scratch en FROM <eerdere stage> tellen niet mee.
package dockerfile

import rego.v1

# De tag van een image, of undefined als er geen tag is.
# "localhost:5000/python:3.12@sha256:..." geeft "3.12"; "localhost:5000/python" geeft niets.
df02_tag(image) := tag if {
	without_digest := split(image, "@")[0]
	path_parts := split(without_digest, "/")
	last_part := path_parts[count(path_parts) - 1]
	name_and_tag := split(last_part, ":")
	count(name_and_tag) == 2
	tag := name_and_tag[1]
}

# Namen van alle stages, bijvoorbeeld {"build"} bij FROM python:3.12-slim AS build.
df02_stage_names := {lower(instruction.Value[2]) |
	some instruction in input
	instruction.Cmd == "from"
	count(instruction.Value) >= 3
	lower(instruction.Value[1]) == "as"
}

deny contains msg if {
	some i, instruction in input
	instruction.Cmd == "from"
	image := instruction.Value[0]
	lower(image) != "scratch"
	not lower(image) in df02_stage_names
	not df02_tag(image)
	msg := sprintf("DF-02: basisimage %q heeft geen tag %s", [image, dockerfile_plek(i)])
}

deny contains msg if {
	some i, instruction in input
	instruction.Cmd == "from"
	image := instruction.Value[0]
	lower(image) != "scratch"
	not lower(image) in df02_stage_names
	df02_tag(image) == "latest"
	msg := sprintf("DF-02: basisimage %q gebruikt de tag latest %s", [image, dockerfile_plek(i)])
}
