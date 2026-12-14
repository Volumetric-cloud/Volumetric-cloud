# DC-11: security_opt bevat geen seccomp=unconfined of apparmor=unconfined.
#
# Toets (catalog.csv): geen security_opt seccomp of apparmor met de waarde unconfined,
# met ':' of '=' als scheidingsteken.
package compose

import rego.v1

dc11_forbidden := {
	"seccomp:unconfined", "seccomp=unconfined",
	"apparmor:unconfined", "apparmor=unconfined",
}

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-11")
	some n, option in object.get(service, "security_opt", [])
	lower(option) in dc11_forbidden
	msg := sprintf("DC-11: service %q zet een beveiligingsprofiel uit met %q %s", [name, option, compose_plek(["services", name, sprintf("security_opt[%d]", [n])])])
}
