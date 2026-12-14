package compose

import rego.v1

dc04_messages(compose_file) := {msg |
	messages := deny with input as compose_file
	some msg in messages
	startswith(msg, "DC-04")
}

test_dc04_conform_colon if {
	count(dc04_messages({"services": {"web": {"security_opt": ["no-new-privileges:true"]}}})) == 0
}

# Zoals fixture DC-04_conform: '=' als scheidingsteken.
test_dc04_conform_equals if {
	count(dc04_messages({"services": {"web": {"security_opt": ["no-new-privileges=true"]}}})) == 0
}

# Zoals fixture DC-04_fout_a: geen security_opt.
test_dc04_fout_no_security_opt if {
	dc04_messages({"services": {"web": {"image": "nginx:1.27"}}}) == {`DC-04: service "web" heeft geen no-new-privileges:true in security_opt [plek: services.web]`}
}

test_dc04_fout_other_option_only if {
	dc04_messages({"services": {"web": {"security_opt": ["apparmor:docker-default"]}}}) == {`DC-04: service "web" heeft geen no-new-privileges:true in security_opt [plek: services.web.security_opt]`}
}

test_dc04_fout_false if {
	count(dc04_messages({"services": {"web": {"security_opt": ["no-new-privileges:false"]}}})) == 1
}
