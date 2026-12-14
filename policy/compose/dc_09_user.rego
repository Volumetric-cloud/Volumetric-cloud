# DC-09: user is gezet en is niet root of 0.
#
# Toets (catalog.csv): elke service heeft user, en die is niet root of 0
# (ook niet root:<groep> of 0:<groep>).
package compose

import rego.v1

dc09_root_users := {"root", "0"}

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-09")
	not "user" in object.keys(service)
	msg := sprintf("DC-09: service %q heeft geen user %s", [name, compose_plek(["services", name])])
}

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-09")

	# user kan in YAML ook een getal zijn (user: 0), dus eerst naar tekst.
	user := sprintf("%v", [service.user])
	split(user, ":")[0] in dc09_root_users
	msg := sprintf("DC-09: service %q draait als user %q %s", [name, user, compose_plek(["services", name, "user"])])
}
