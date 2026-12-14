package dockerfile

import rego.v1

test_plek_counts_only_the_same_instruction if {
	dockerfile_plek(3) == "[plek: USER #2]" with input as [
		{"Cmd": "from", "Value": ["python:3.12-slim"]},
		{"Cmd": "user", "Value": ["app"]},
		{"Cmd": "run", "Value": ["echo hallo"]},
		{"Cmd": "user", "Value": ["root"]},
	]
}

test_plek_skips_comments if {
	dockerfile_plek(2) == "[plek: USER #1]" with input as [
		{"Cmd": "from", "Value": ["python:3.12-slim"]},
		{"Cmd": "comment", "Value": ["USER root"]},
		{"Cmd": "user", "Value": ["app"]},
	]
}
