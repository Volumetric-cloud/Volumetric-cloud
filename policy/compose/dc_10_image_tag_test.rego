package compose

import rego.v1

dc10_messages(compose_file) := {msg |
	messages := deny with input as compose_file
	some msg in messages
	startswith(msg, "DC-10")
}

# Zoals fixture DC-10_conform.
test_dc10_conform_tag if {
	count(dc10_messages({"services": {"web": {"image": "nginxinc/nginx-unprivileged:1.27-alpine"}}})) == 0
}

test_dc10_conform_tag_with_digest if {
	count(dc10_messages({"services": {"web": {"image": "nginx:1.27@sha256:abc"}}})) == 0
}

# Alleen build, geen image: telt niet mee.
test_dc10_conform_build_only if {
	count(dc10_messages({"services": {"api": {"build": "./api"}}})) == 0
}

# Zoals fixture DC-10_fout_a: geen tag.
test_dc10_fout_no_tag if {
	dc10_messages({"services": {"web": {"image": "nginx"}}}) == {`DC-10: image "nginx" van service "web" heeft geen tag [plek: services.web.image]`}
}

# Zoals fixture DC-10_fout_b: tag latest.
test_dc10_fout_latest if {
	dc10_messages({"services": {"web": {"image": "nginx:latest"}}}) == {`DC-10: image "nginx:latest" van service "web" gebruikt de tag latest [plek: services.web.image]`}
}

test_dc10_fout_digest_only if {
	count(dc10_messages({"services": {"web": {"image": "nginx@sha256:abc"}}})) == 1
}

test_dc10_fout_registry_port_without_tag if {
	count(dc10_messages({"services": {"web": {"image": "localhost:5000/nginx"}}})) == 1
}
