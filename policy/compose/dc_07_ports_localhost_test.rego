package compose

import rego.v1

dc07_messages(compose_file) := {msg |
	messages := deny with input as compose_file
	some msg in messages
	startswith(msg, "DC-07")
}

test_dc07_conform_short_syntax if {
	count(dc07_messages({"services": {"web": {"ports": ["127.0.0.1:8080:8080"]}}})) == 0
}

# Zoals fixture DC-07_conform: lange schrijfwijze met host_ip.
test_dc07_conform_long_syntax if {
	count(dc07_messages({"services": {"web": {"ports": [{"target": 8080, "published": "8080", "host_ip": "127.0.0.1"}]}}})) == 0
}

test_dc07_conform_no_ports if {
	count(dc07_messages({"services": {"web": {"image": "nginx:1.27"}}})) == 0
}

# Zoals fixture DC-07_fout_a: poort zonder IP-adres.
test_dc07_fout_no_ip if {
	dc07_messages({"services": {"web": {"ports": ["8080:8080"]}}}) == {`DC-07: poort 8080:8080 van service "web" is niet gebonden aan 127.0.0.1 [plek: services.web.ports[0]]`}
}

test_dc07_fout_all_interfaces if {
	count(dc07_messages({"services": {"web": {"ports": ["0.0.0.0:8080:8080"]}}})) == 1
}

test_dc07_fout_number if {
	count(dc07_messages({"services": {"web": {"ports": [8080]}}})) == 1
}

test_dc07_fout_long_syntax_without_host_ip if {
	count(dc07_messages({"services": {"web": {"ports": [{"target": 8080, "published": "8080"}]}}})) == 1
}

# Twee poorten zonder IP-adres in één service geven twee meldingen met een eigen plek.
test_dc07_fout_two_ports_two_messages if {
	count(dc07_messages({"services": {"web": {"ports": ["8080:8080", "8443:8443"]}}})) == 2
}
