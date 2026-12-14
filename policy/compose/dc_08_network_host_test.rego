package compose

import rego.v1

dc08_messages(compose_file) := {msg |
	messages := deny with input as compose_file
	some msg in messages
	startswith(msg, "DC-08")
}

# Zoals fixture DC-08_fout_a.
test_dc08_fout_host if {
	dc08_messages({"services": {"web": {"network_mode": "host"}}}) == {`DC-08: service "web" gebruikt network_mode: host [plek: services.web.network_mode]`}
}

# Zoals fixture DC-08_conform: een eigen netwerk.
test_dc08_conform_own_network if {
	count(dc08_messages({"services": {"web": {"networks": ["backend"]}}})) == 0
}

test_dc08_conform_bridge if {
	count(dc08_messages({"services": {"web": {"network_mode": "bridge"}}})) == 0
}
