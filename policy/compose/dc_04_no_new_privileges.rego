# DC-04: security_opt bevat no-new-privileges:true.
#
# Toets (catalog.csv): elke service heeft in security_opt no-new-privileges:true of
# no-new-privileges=true.
package compose

import rego.v1

dc04_accepted := {"no-new-privileges:true", "no-new-privileges=true"}

dc04_has_no_new_privileges(service) if {
	some option in object.get(service, "security_opt", [])
	lower(option) in dc04_accepted
}

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-04")
	not dc04_has_no_new_privileges(service)
	msg := sprintf("DC-04: service %q heeft geen no-new-privileges:true in security_opt %s", [name, compose_setting_plek(name, service, "security_opt")])
}
