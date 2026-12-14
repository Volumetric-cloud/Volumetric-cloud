package compose

import rego.v1

dc03_messages(compose_file) := {msg |
	messages := deny with input as compose_file
	some msg in messages
	startswith(msg, "DC-03")
}

# Zoals fixture DC-03_conform: ALL weg en alleen NET_BIND_SERVICE terug.
test_dc03_conform_drop_all_add_net_bind if {
	count(dc03_messages({"services": {"web": {"cap_drop": ["ALL"], "cap_add": ["NET_BIND_SERVICE"]}}})) == 0
}

test_dc03_conform_lowercase_all if {
	count(dc03_messages({"services": {"web": {"cap_drop": ["all"]}}})) == 0
}

# Zoals fixture DC-03_fout_a: geen cap_drop; de plek is dan de service.
test_dc03_fout_no_cap_drop if {
	dc03_messages({"services": {"web": {"image": "nginx:1.27"}}}) == {`DC-03: service "web" heeft geen cap_drop met ALL [plek: services.web]`}
}

# cap_drop staat er wel, maar zonder ALL; de plek is dan de sleutel cap_drop.
test_dc03_fout_cap_drop_without_all if {
	dc03_messages({"services": {"web": {"cap_drop": ["NET_RAW"]}}}) == {`DC-03: service "web" heeft geen cap_drop met ALL [plek: services.web.cap_drop]`}
}

# Zoals fixture DC-03_fout_b.
test_dc03_fout_cap_add_sys_admin if {
	dc03_messages({"services": {"web": {"cap_drop": ["ALL"], "cap_add": ["SYS_ADMIN"]}}}) == {`DC-03: service "web" voegt SYS_ADMIN toe met cap_add [plek: services.web.cap_add[0]]`}
}

test_dc03_fout_cap_add_lowercase if {
	count(dc03_messages({"services": {"web": {"cap_drop": ["ALL"], "cap_add": ["sys_admin"]}}})) == 1
}
