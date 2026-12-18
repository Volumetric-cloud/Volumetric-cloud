# Waivers voor compose-regels (Bijlage B.1).
#
# Een waiver is een label op de service met het regel-ID in de naam en de reden als waarde:
#   labels:
#     policy.waive.DC-02: "Falco moet privileged draaien om systeemaanroepen te zien"
# of in lijstschrijfwijze:
#   labels:
#     - policy.waive.DC-02=Falco moet privileged draaien om systeemaanroepen te zien
#
# Een waiver zonder reden telt niet: de regel faalt dan gewoon. Elke waiver komt als
# waarschuwing (warn) in de uitvoer, zodat ik ze kan tellen. Een waarschuwing laat de poort niet
# falen en telt niet als melding voor de metrics. Dockerfile- en workflowregels kennen geen waivers.
package compose

import rego.v1

compose_waiver_prefix := "policy.waive."

# Het deel na de eerste "=", of "" als er geen "=" is.
compose_after_equals(item) := substring(item, indexof(item, "=") + 1, -1) if contains(item, "=")

compose_after_equals(item) := "" if not contains(item, "=")

# Alle waivers als [service, regel-ID, reden].
# Mapschrijfwijze:   labels: {policy.waive.DC-02: reden}
compose_waivers contains [name, rule_id, reason] if {
	some name, service in compose_services
	is_object(service.labels)
	some key, value in service.labels
	startswith(key, compose_waiver_prefix)
	rule_id := substring(key, count(compose_waiver_prefix), -1)
	reason := trim_space(sprintf("%v", [value]))
}

# Lijstschrijfwijze:  labels: ["policy.waive.DC-02=reden"]
compose_waivers contains [name, rule_id, reason] if {
	some name, service in compose_services
	is_array(service.labels)
	some item in service.labels
	startswith(item, compose_waiver_prefix)
	key := split(item, "=")[0]
	rule_id := substring(key, count(compose_waiver_prefix), -1)
	reason := trim_space(compose_after_equals(item))
}

# Heeft deze service een geldige waiver (met reden) voor deze regel?
compose_waived(name, rule_id) if {
	some waiver in compose_waivers
	waiver[0] == name
	waiver[1] == rule_id
	waiver[2] != ""
}

warn contains msg if {
	some waiver in compose_waivers
	[name, rule_id, reason] := waiver
	reason != ""
	msg := sprintf("%s: waiver voor service %q: %s %s", [rule_id, name, reason, compose_plek(["services", name, "labels"])])
}

warn contains msg if {
	some waiver in compose_waivers
	[name, rule_id, reason] := waiver
	reason == ""
	msg := sprintf("%s: waiver voor service %q zonder reden telt niet %s", [rule_id, name, compose_plek(["services", name, "labels"])])
}
