# DC-08: geen network_mode: host.
#
# Toets (catalog.csv): geen service met network_mode: host.
package compose

import rego.v1

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-08")
	service.network_mode == "host"
	msg := sprintf("DC-08: service %q gebruikt network_mode: host %s", [name, compose_plek(["services", name, "network_mode"])])
}
