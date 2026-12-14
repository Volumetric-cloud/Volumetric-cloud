package compose

import rego.v1

dc12_messages(compose_file) := {msg |
	messages := deny with input as compose_file
	some msg in messages
	startswith(msg, "DC-12")
}

dc12_service(environment) := {"services": {"web": {"environment": environment}}}

# Zoals fixture DC-12_conform_a: lijstschrijfwijze met gewone namen.
test_dc12_conform_list_ordinary_names if {
	count(dc12_messages(dc12_service(["APP_PORT=8080", "LOG_LEVEL=info"]))) == 0
}

# Zoals fixture DC-12_conform_b: alleen een verwijzing.
test_dc12_conform_reference_braces if {
	count(dc12_messages(dc12_service({"DB_PASSWORD": "${DB_PASSWORD}"}))) == 0
}

test_dc12_conform_reference_dollar if {
	count(dc12_messages(dc12_service({"DB_PASSWORD": "$DB_PASSWORD"}))) == 0
}

test_dc12_conform_reference_required if {
	count(dc12_messages(dc12_service({"DB_PASSWORD": "${DB_PASSWORD:?zet DB_PASSWORD in .env}"}))) == 0
}

# Lege waarde: doorgeven vanuit de omgeving.
test_dc12_conform_empty_map_value if {
	count(dc12_messages(dc12_service({"DB_PASSWORD": null}))) == 0
}

test_dc12_conform_list_without_value if {
	count(dc12_messages(dc12_service(["DB_PASSWORD"]))) == 0
}

# Alleen de waarde lijkt op een geheim, de naam niet.
test_dc12_conform_secret_word_only_in_value if {
	count(dc12_messages(dc12_service({"APP_MODE": "password"}))) == 0
}

# Zoals fixture DC-12_fout_a: mapschrijfwijze met een waarde.
test_dc12_fout_map_value if {
	dc12_messages(dc12_service({"APP_PORT": "8080", "DB_PASSWORD": "changeme"})) == {`DC-12: variabele "DB_PASSWORD" van service "web" heeft een waarde in het bestand [plek: services.web.environment.DB_PASSWORD]`}
}

# Zoals fixture DC-12_fout_b: verwijzing met een standaardwaarde.
test_dc12_fout_reference_with_default if {
	count(dc12_messages(dc12_service({"DB_PASSWORD": "${DB_PASSWORD:-changeme}"}))) == 1
}

test_dc12_fout_reference_with_default_without_colon if {
	count(dc12_messages(dc12_service({"DB_PASSWORD": "${DB_PASSWORD-changeme}"}))) == 1
}

test_dc12_fout_list_value if {
	dc12_messages(dc12_service(["API_TOKEN=abc"])) == {`DC-12: variabele "API_TOKEN" van service "web" heeft een waarde in het bestand [plek: services.web.environment[0]]`}
}

test_dc12_fout_number_value if {
	count(dc12_messages(dc12_service({"API_TOKEN": 12345}))) == 1
}

test_dc12_fout_lowercase_name if {
	count(dc12_messages(dc12_service({"db_password": "changeme"}))) == 1
}
