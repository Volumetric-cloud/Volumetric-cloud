package compose

import rego.v1

dc09_messages(compose_file) := {msg |
	messages := deny with input as compose_file
	some msg in messages
	startswith(msg, "DC-09")
}

# Zoals fixture DC-09_conform: uid en gid.
test_dc09_conform_uid_gid if {
	count(dc09_messages({"services": {"web": {"user": "101:101"}}})) == 0
}

test_dc09_conform_root_group_is_allowed if {
	count(dc09_messages({"services": {"web": {"user": "app:root"}}})) == 0
}

# Zoals fixture DC-09_fout_a: geen user.
test_dc09_fout_no_user if {
	dc09_messages({"services": {"web": {"image": "nginx:1.27"}}}) == {`DC-09: service "web" heeft geen user [plek: services.web]`}
}

# Zoals fixture DC-09_fout_b: user root.
test_dc09_fout_root if {
	dc09_messages({"services": {"web": {"user": "root"}}}) == {`DC-09: service "web" draait als user "root" [plek: services.web.user]`}
}

# Zoals fixture DC-09_fout_c: user 0, als tekst en als getal.
test_dc09_fout_zero_text if {
	count(dc09_messages({"services": {"web": {"user": "0"}}})) == 1
}

test_dc09_fout_zero_number if {
	count(dc09_messages({"services": {"web": {"user": 0}}})) == 1
}

test_dc09_fout_root_with_group if {
	count(dc09_messages({"services": {"web": {"user": "0:0"}}})) == 1
}
