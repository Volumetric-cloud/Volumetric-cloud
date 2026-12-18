package dockerfile

import rego.v1

df03_messages(dockerfile) := {msg |
	messages := deny with input as dockerfile
	some msg in messages
	startswith(msg, "DF-03")
}

df03_digest := "66fce109be4161cdbf60f5a59325b1a8e8ef985c95a96a0373814a9ef0f33820"

# Zoals fixture DF-03_conform.
test_df03_conform_digest if {
	count(df03_messages([{"Cmd": "from", "Value": [sprintf("python:3.12-slim@sha256:%s", [df03_digest])]}])) == 0
}

test_df03_conform_scratch_and_stage if {
	count(df03_messages([
		{"Cmd": "from", "Value": [sprintf("node:26-slim@sha256:%s", [df03_digest]), "as", "builder"]},
		{"Cmd": "from", "Value": ["builder"]},
		{"Cmd": "from", "Value": ["scratch"]},
	])) == 0
}

# Zoals fixture DF-03_fout_a: tag zonder digest.
test_df03_fout_tag_without_digest if {
	df03_messages([{"Cmd": "from", "Value": ["python:3.12-slim"]}]) == {`DF-03: basisimage "python:3.12-slim" is niet vastgezet met een digest [plek: FROM #1]`}
}

# Een verkorte digest is niet genoeg.
test_df03_fout_short_digest if {
	count(df03_messages([{"Cmd": "from", "Value": ["python:3.12-slim@sha256:66fce109"]}])) == 1
}
