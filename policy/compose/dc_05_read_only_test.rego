package compose

import rego.v1

dc05_messages(compose_file) := {msg |
	messages := deny with input as compose_file
	some msg in messages
	startswith(msg, "DC-05")
}

# Zoals fixture DC-05_conform.
test_dc05_conform_true if {
	count(dc05_messages({"services": {"web": {"read_only": true, "tmpfs": ["/tmp"]}}})) == 0
}

# Zoals fixture DC-05_fout_a: geen read_only; de plek is de service.
test_dc05_fout_missing if {
	dc05_messages({"services": {"web": {"image": "nginx:1.27"}}}) == {`DC-05: service "web" heeft geen read_only: true [plek: services.web]`}
}

# read_only staat er wel, maar op false; de plek is de sleutel.
test_dc05_fout_false if {
	dc05_messages({"services": {"web": {"read_only": false}}}) == {`DC-05: service "web" heeft geen read_only: true [plek: services.web.read_only]`}
}
