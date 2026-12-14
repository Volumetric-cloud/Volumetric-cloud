# Tests voor DF-02. Elke test geeft een kleine Dockerfile als input, in dezelfde vorm
# als Conftest hem maakt, en telt alleen de meldingen die met DF-02 beginnen.
package dockerfile

import rego.v1

df02_messages(dockerfile) := {msg |
	messages := deny with input as dockerfile
	some msg in messages
	startswith(msg, "DF-02")
}

# Zoals fixture DF-02_conform: tag plus digest.
test_df02_conform_tag_with_digest if {
	count(df02_messages([{"Cmd": "from", "Value": ["python:3.12-slim@sha256:abc"]}])) == 0
}

# Zoals fixture DF-02_fout_a: alleen een digest, geen tag.
test_df02_fout_digest_only if {
	df02_messages([{"Cmd": "from", "Value": ["python@sha256:abc"]}]) == {`DF-02: basisimage "python@sha256:abc" heeft geen tag [plek: FROM #1]`}
}

# Zoals fixture DF-02_fout_b: tag latest, ook met digest.
test_df02_fout_latest if {
	df02_messages([{"Cmd": "from", "Value": ["python:latest@sha256:abc"]}]) == {`DF-02: basisimage "python:latest@sha256:abc" gebruikt de tag latest [plek: FROM #1]`}
}

# De dubbele punt van een poort is geen tag.
test_df02_fout_registry_port_without_tag if {
	count(df02_messages([{"Cmd": "from", "Value": ["localhost:5000/python"]}])) == 1
}

test_df02_conform_registry_port_with_tag if {
	count(df02_messages([{"Cmd": "from", "Value": ["localhost:5000/python:3.12"]}])) == 0
}

test_df02_conform_scratch if {
	count(df02_messages([{"Cmd": "from", "Value": ["scratch"]}])) == 0
}

test_df02_conform_earlier_stage if {
	count(df02_messages([
		{"Cmd": "from", "Value": ["python:3.12-slim", "AS", "build"]},
		{"Cmd": "from", "Value": ["build"]},
	])) == 0
}

# Zoals in de echte awesome-compose-Dockerfiles: "as" in kleine letters.
test_df02_conform_earlier_stage_lowercase_as if {
	count(df02_messages([
		{"Cmd": "from", "Value": ["node:26-slim", "as", "builder"]},
		{"Cmd": "from", "Value": ["builder"]},
	])) == 0
}

# Een tweede stage zonder tag: de plek wijst naar de tweede FROM.
test_df02_fout_second_stage_without_tag if {
	df02_messages([
		{"Cmd": "from", "Value": ["python:3.12-slim", "AS", "build"]},
		{"Cmd": "from", "Value": ["python"]},
	]) == {`DF-02: basisimage "python" heeft geen tag [plek: FROM #2]`}
}
