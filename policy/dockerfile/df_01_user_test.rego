# Tests voor DF-01. Elke test geeft een kleine Dockerfile als input, in dezelfde vorm
# als Conftest hem maakt, en telt alleen de meldingen die met DF-01 beginnen.
package dockerfile

import rego.v1

df01_messages(dockerfile) := {msg |
	messages := deny with input as dockerfile
	some msg in messages
	startswith(msg, "DF-01")
}

df01_from := {"Cmd": "from", "Value": ["python:3.12-slim"]}

# Zoals fixture DF-01_conform: meerdere USER-regels, de laatste is een gewone gebruiker.
test_df01_conform_last_user_is_app if {
	count(df01_messages([
		df01_from,
		{"Cmd": "user", "Value": ["app"]},
		{"Cmd": "user", "Value": ["root"]},
		{"Cmd": "user", "Value": ["app"]},
	])) == 0
}

# Zoals fixture DF-01_fout_a: geen USER-instructie.
test_df01_fout_no_user if {
	df01_messages([df01_from]) == {"DF-01: geen USER-instructie, dus de container draait als root [plek: bestand]"}
}

# Zoals fixture DF-01_fout_b: de laatste USER is root.
test_df01_fout_last_user_root if {
	df01_messages([
		df01_from,
		{"Cmd": "user", "Value": ["app"]},
		{"Cmd": "user", "Value": ["root"]},
	]) == {`DF-01: de laatste USER is "root", dus de container draait als root [plek: USER #2]`}
}

# Grensgevallen uit de toets: uid 0 met een groep is root, een gewone gebruiker in groep root niet.
test_df01_fout_uid_zero_with_group if {
	count(df01_messages([df01_from, {"Cmd": "user", "Value": ["0:0"]}])) == 1
}

test_df01_conform_root_group_is_allowed if {
	count(df01_messages([df01_from, {"Cmd": "user", "Value": ["app:root"]}])) == 0
}

# Commentaar telt niet: "# USER root" is geen USER-instructie.
test_df01_ignores_comments if {
	count(df01_messages([
		df01_from,
		{"Cmd": "comment", "Value": ["USER root"]},
		{"Cmd": "user", "Value": ["app"]},
	])) == 0
}
