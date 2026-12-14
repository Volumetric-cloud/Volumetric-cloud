package compose

import rego.v1

dc02_messages(compose_file) := {msg |
	messages := deny with input as compose_file
	some msg in messages
	startswith(msg, "DC-02")
}

# Zoals fixture DC-02_conform: privileged expliciet op false.
test_dc02_conform_false if {
	count(dc02_messages({"services": {"web": {"privileged": false}}})) == 0
}

test_dc02_conform_not_set if {
	count(dc02_messages({"services": {"web": {"image": "nginx:1.27"}}})) == 0
}

# Zoals fixture DC-02_fout_a.
test_dc02_fout_true if {
	dc02_messages({"services": {"web": {"privileged": true}}}) == {`DC-02: service "web" draait met privileged: true [plek: services.web.privileged]`}
}
