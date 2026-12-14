# DF-01: de Dockerfile heeft een USER-instructie en de laatste is niet root.
#
# Toets (catalog.csv): er is minstens één USER-instructie en de laatste USER is niet
# root of 0, ook niet root:<groep> of 0:<groep>.
#
# Input: de lijst met instructies die Conftest maakt met --parser dockerfile.
# Elke instructie heeft onder meer Cmd (bijvoorbeeld "user") en Value (bijvoorbeeld ["app"]).
package dockerfile

import rego.v1

# Gebruikers waarmee een container als root draait.
df01_root_users := {"root", "0"}

# Posities van alle USER-instructies, van boven naar beneden.
df01_user_positions := [i | some i, instruction in input; instruction.Cmd == "user"]

# De gebruikersnaam zonder groep: "root:root" wordt "root".
df01_user_name(instruction) := split(instruction.Value[0], ":")[0]

deny contains msg if {
	count(df01_user_positions) == 0
	msg := sprintf("DF-01: geen USER-instructie, dus de container draait als root %s", [dockerfile_plek_bestand])
}

deny contains msg if {
	last_position := max(df01_user_positions)
	last_user := input[last_position]
	df01_user_name(last_user) in df01_root_users
	msg := sprintf("DF-01: de laatste USER is %q, dus de container draait als root %s", [last_user.Value[0], dockerfile_plek(last_position)])
}
