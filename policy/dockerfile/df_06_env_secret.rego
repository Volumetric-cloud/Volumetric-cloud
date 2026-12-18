# DF-06: geen geheimen in ENV of ARG (naamheuristiek).
#
# Toets (catalog.csv): geen ENV- of ARG-naam die, hoofdletterongevoelig, PASSWORD, SECRET,
# TOKEN, API_KEY of WEBHOOK bevat. Alleen de naam telt, niet de waarde.
#
# Zo maakt Conftest ENV en ARG (conftest parse):
#   ENV A=1 B=2        Value ["A", "1", "=", "B", "2", "="]   groepjes van drie, de naam vooraan
#   ARG API_TOKEN      Value ["API_TOKEN"]
#   ARG VERSION=1.0    Value ["VERSION=1.0"]                  de naam staat vóór de "="
package dockerfile

import rego.v1

df06_secret_words := {"PASSWORD", "SECRET", "TOKEN", "API_KEY", "WEBHOOK"}

# Alle namen uit ENV en ARG, elk als [positie van de instructie, naam].
df06_names contains [i, name] if {
	some i, instruction in input
	instruction.Cmd == "env"
	some n, name in instruction.Value
	n % 3 == 0
}

df06_names contains [i, name] if {
	some i, instruction in input
	instruction.Cmd == "arg"
	some value in instruction.Value
	name := split(value, "=")[0]
}

# Een naam lijkt op een geheim als hij een van de woorden bevat, hoofdletters genegeerd.
# Het gevonden woord komt niet in het bericht: SECRET_TOKEN geeft zo één melding, niet twee.
df06_looks_secret(name) if {
	some word in df06_secret_words
	contains(upper(name), word)
}

deny contains msg if {
	some entry in df06_names
	i := entry[0]
	name := entry[1]
	df06_looks_secret(name)
	msg := sprintf("DF-06: de naam %q in %s lijkt op een geheim %s", [name, upper(input[i].Cmd), dockerfile_plek(i)])
}
