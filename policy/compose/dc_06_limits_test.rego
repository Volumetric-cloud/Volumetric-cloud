package compose

import rego.v1

dc06_messages(compose_file) := {msg |
	messages := deny with input as compose_file
	some msg in messages
	startswith(msg, "DC-06")
}

test_dc06_conform_deploy if {
	count(dc06_messages({"services": {"web": {"deploy": {"resources": {"limits": {"cpus": "0.50", "memory": "256M"}}}}}})) == 0
}

# Zoals fixture DC-06_conform: mem_limit en cpus.
test_dc06_conform_short_keys if {
	count(dc06_messages({"services": {"web": {"mem_limit": "256m", "cpus": 0.5}}})) == 0
}

# Zoals fixture DC-06_fout_a: alleen een cpu-limiet.
test_dc06_fout_no_memory if {
	dc06_messages({"services": {"web": {"deploy": {"resources": {"limits": {"cpus": "0.50"}}}}}}) == {`DC-06: service "web" heeft geen geheugenlimiet [plek: services.web]`}
}

# Zoals fixture DC-06_fout_b: alleen een geheugenlimiet.
test_dc06_fout_no_cpu if {
	dc06_messages({"services": {"web": {"deploy": {"resources": {"limits": {"memory": "256M"}}}}}}) == {`DC-06: service "web" heeft geen cpu-limiet [plek: services.web]`}
}

# Geen limieten: twee meldingen.
test_dc06_fout_none if {
	count(dc06_messages({"services": {"web": {"image": "nginx:1.27"}}})) == 2
}
