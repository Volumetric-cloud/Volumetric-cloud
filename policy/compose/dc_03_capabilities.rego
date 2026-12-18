# DC-03: cap_drop bevat ALL en cap_add bevat geen SYS_ADMIN.
#
# Toets (catalog.csv): elke service heeft cap_drop met ALL en geen cap_add met SYS_ADMIN
# (hoofdletterongevoelig).
package compose

import rego.v1

dc03_drops_all(service) if {
	some capability in object.get(service, "cap_drop", [])
	upper(capability) == "ALL"
}

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-03")
	not dc03_drops_all(service)
	msg := sprintf("DC-03: service %q heeft geen cap_drop met ALL %s", [name, compose_setting_plek(name, service, "cap_drop")])
}

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-03")
	some n, capability in object.get(service, "cap_add", [])
	upper(capability) == "SYS_ADMIN"
	msg := sprintf("DC-03: service %q voegt SYS_ADMIN toe met cap_add %s", [name, compose_plek(["services", name, sprintf("cap_add[%d]", [n])])])
}
