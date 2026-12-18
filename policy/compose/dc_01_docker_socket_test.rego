package compose

import rego.v1

dc01_messages(compose_file) := {msg |
	messages := deny with input as compose_file
	some msg in messages
	startswith(msg, "DC-01")
}

# Zoals fixture DC-01_conform: een gewone bind mount.
test_dc01_conform_bind_mount if {
	count(dc01_messages({"services": {"web": {"volumes": ["./site:/usr/share/nginx/html:ro"]}}})) == 0
}

test_dc01_conform_named_volume if {
	count(dc01_messages({"services": {"db": {"volumes": ["data:/var/lib/postgresql/data"]}}})) == 0
}

test_dc01_conform_no_volumes if {
	count(dc01_messages({"services": {"web": {"image": "nginx:1.27"}}})) == 0
}

# Zoals fixture DC-01_fout_a: de socket in korte schrijfwijze.
test_dc01_fout_short_syntax if {
	dc01_messages({"services": {"web": {"volumes": ["/var/run/docker.sock:/var/run/docker.sock"]}}}) == {`DC-01: service "web" mount de Docker-socket [plek: services.web.volumes[0]]`}
}

test_dc01_fout_long_syntax if {
	count(dc01_messages({"services": {"web": {"volumes": [{"type": "bind", "source": "/var/run/docker.sock", "target": "/var/run/docker.sock"}]}}})) == 1
}
