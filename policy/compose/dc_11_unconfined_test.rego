package compose

import rego.v1

dc11_messages(compose_file) := {msg |
	messages := deny with input as compose_file
	some msg in messages
	startswith(msg, "DC-11")
}

# Zoals fixture DC-11_conform: een expliciet AppArmor-profiel.
test_dc11_conform_explicit_profile if {
	count(dc11_messages({"services": {"web": {"security_opt": ["no-new-privileges:true", "apparmor:docker-default"]}}})) == 0
}

test_dc11_conform_seccomp_profile_file if {
	count(dc11_messages({"services": {"web": {"security_opt": ["seccomp=./profile.json"]}}})) == 0
}

# Zoals fixture DC-11_fout_a.
test_dc11_fout_seccomp_colon if {
	dc11_messages({"services": {"web": {"security_opt": ["no-new-privileges:true", "seccomp:unconfined"]}}}) == {`DC-11: service "web" zet een beveiligingsprofiel uit met "seccomp:unconfined" [plek: services.web.security_opt[1]]`}
}

# Zoals fixture DC-11_fout_b.
test_dc11_fout_apparmor_equals if {
	count(dc11_messages({"services": {"web": {"security_opt": ["apparmor=unconfined"]}}})) == 1
}

test_dc11_fout_uppercase if {
	count(dc11_messages({"services": {"web": {"security_opt": ["SECCOMP:UNCONFINED"]}}})) == 1
}
