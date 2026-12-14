package dockerfile

import rego.v1

df08_messages(dockerfile) := {msg |
	messages := deny with input as dockerfile
	some msg in messages
	startswith(msg, "DF-08")
}

df08_from := {"Cmd": "from", "Value": ["python:3.12-slim"]}

# Zoals fixture DF-08_conform.
test_df08_conform_present if {
	count(df08_messages([df08_from, {"Cmd": "healthcheck", "Value": ["CMD", "curl -f http://127.0.0.1:8000/health"]}])) == 0
}

# Zoals fixture DF-08_fout_a: geen HEALTHCHECK.
test_df08_fout_missing if {
	df08_messages([df08_from]) == {`DF-08: geen HEALTHCHECK [plek: bestand]`}
}

test_df08_fout_none if {
	df08_messages([df08_from, {"Cmd": "healthcheck", "Value": ["NONE"]}]) == {`DF-08: HEALTHCHECK staat op NONE [plek: HEALTHCHECK #1]`}
}

# Alleen de laatste HEALTHCHECK telt.
test_df08_fout_last_is_none if {
	count(df08_messages([
		df08_from,
		{"Cmd": "healthcheck", "Value": ["CMD", "true"]},
		{"Cmd": "healthcheck", "Value": ["NONE"]},
	])) == 1
}
