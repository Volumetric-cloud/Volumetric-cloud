# DC-02: geen privileged: true.
#
# Toets (catalog.csv): geen service met privileged: true.
package compose

import rego.v1

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-02")
	service.privileged == true
	msg := sprintf("DC-02: service %q draait met privileged: true %s", [name, compose_plek(["services", name, "privileged"])])
}
