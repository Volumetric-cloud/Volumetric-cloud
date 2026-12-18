# DC-05: read_only: true.
#
# Toets (catalog.csv): elke service heeft read_only: true.
package compose

import rego.v1

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-05")
	not service.read_only == true
	msg := sprintf("DC-05: service %q heeft geen read_only: true %s", [name, compose_setting_plek(name, service, "read_only")])
}
