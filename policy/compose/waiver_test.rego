package compose

import rego.v1

# Een service die alle twaalf compose-regels overtreedt.
waiver_bad_service := {
	"image": "nginx",
	"privileged": true,
	"network_mode": "host",
	"volumes": ["/var/run/docker.sock:/var/run/docker.sock"],
	"security_opt": ["seccomp:unconfined"],
	"ports": ["8080:8080"],
	"environment": {"DB_PASSWORD": "changeme"},
}

waiver_all_rules := {sprintf("policy.waive.DC-%s", [n]): "test" |
	some n in ["01", "02", "03", "04", "05", "06", "07", "08", "09", "10", "11", "12"]
}

# Zonder waivers faalt elke regel (DC-06 twee keer: geheugen en cpu).
test_waiver_bad_service_fails_every_rule if {
	messages := deny with input as {"services": {"falco": waiver_bad_service}}
	count(messages) == 13
}

# Met een waiver voor elke regel faalt niets, en staat elke waiver in de waarschuwingen.
test_waiver_all_rules_waived if {
	service := object.union(waiver_bad_service, {"labels": waiver_all_rules})
	count(deny) == 0 with input as {"services": {"falco": service}}
	count(warn) == 12 with input as {"services": {"falco": service}}
}

# Een waiver geldt alleen voor zijn eigen regel en zijn eigen service.
test_waiver_only_own_rule if {
	compose_file := {"services": {
		"falco": {"privileged": true, "labels": {"policy.waive.DC-02": "Falco moet privileged draaien"}},
		"web": {"privileged": true},
	}}
	messages := deny with input as compose_file
	not `DC-02: service "falco" draait met privileged: true [plek: services.falco.privileged]` in messages
	`DC-02: service "web" draait met privileged: true [plek: services.web.privileged]` in messages
	`DC-03: service "falco" heeft geen cap_drop met ALL [plek: services.falco]` in messages
}

test_waiver_list_form if {
	compose_file := {"services": {"falco": {"privileged": true, "labels": ["policy.waive.DC-02=Falco moet privileged draaien"]}}}
	messages := deny with input as compose_file
	not `DC-02: service "falco" draait met privileged: true [plek: services.falco.privileged]` in messages
}

test_waiver_warning_names_reason if {
	compose_file := {"services": {"falco": {"labels": {"policy.waive.DC-02": "Falco moet privileged draaien"}}}}
	warn == {`DC-02: waiver voor service "falco": Falco moet privileged draaien [plek: services.falco.labels]`} with input as compose_file
}

# Zonder reden telt de waiver niet: de regel faalt en er komt een waarschuwing.
test_waiver_without_reason_does_not_count if {
	compose_file := {"services": {"falco": {"privileged": true, "labels": {"policy.waive.DC-02": ""}}}}
	messages := deny with input as compose_file
	`DC-02: service "falco" draait met privileged: true [plek: services.falco.privileged]` in messages
	warn == {`DC-02: waiver voor service "falco" zonder reden telt niet [plek: services.falco.labels]`} with input as compose_file
}

test_waiver_list_form_without_reason if {
	compose_file := {"services": {"falco": {"privileged": true, "labels": ["policy.waive.DC-02"]}}}
	messages := deny with input as compose_file
	`DC-02: service "falco" draait met privileged: true [plek: services.falco.privileged]` in messages
}

# Andere labels doen niets.
test_waiver_other_labels_ignored if {
	count(compose_waivers) == 0 with input as {"services": {"web": {"labels": {"com.example.team": "backend"}}}}
}
